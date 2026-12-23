// What goes on in the heads of those against you. They take turns, they can be seen coming, and they get scared.
#include "sim/folk.hpp"
void Folk::think(Body& b, float dt) {
    Mind& m = b.mind;
    Body& you = all[0];
    b.wish.move = {};
    b.wish.run = b.wish.guard = false;
    V3 to = you.pos - b.pos;
    const float rise = to.y;
    to.y = 0;
    const float far = std::max(.01f, len(to));
    const V3 at = to * (1 / far), side{-at.z, 0, at.x};
    if (!m.awake) {
        // They see you when you walk up, sooner from the front
        const float sees = dot(at, b.forward()) > .2f ? 11.f : 4.5f;
        if (m.notice > 0) {
            m.notice -= dt;
            m.awake = m.notice <= 0;
        } else if (!you.away && !you.out && far < sees && std::fabs(rise) < 4)
            m.notice = .35f;
        if (m.awake)
            for (Body& o : all)
                if (o.side != 0 && !o.out && !o.mind.awake && o.mind.notice <= 0 && len(o.pos - b.pos) < 26)
                    o.mind.notice = .2f + .6f * random();
        if (m.notice > 0)
            b.wish.look = at;
        return;
    }
    if (you.out || far > 75) { // it is over
        m.awake = false;
        m.turn = false;
        return;
    }
    m.wait -= dt;
    if (!b.standing() || b.act == Act::Stagger || b.act == Act::Flinch) {
        m.turn = false;
        m.aimed = 0;
        return;
    }
    V3 aim = you.chest() - b.muzzle();
    if (you.away)
        aim.y += .1f;
    b.wish.look = norm(aim);
    m.around += dt;
    if (m.around > 2.6f) { // change your mind about which way to circle
        m.around = random();
        if (random() < .5f)
            m.circle = -m.circle;
    }
    V3 go;
    if (b.arm != Arm::Fists) {
        const bool close = b.arm == Arm::Shotgun;
        const float best = close ? 7.f : 12.f;
        const bool clear = sight(b.muzzle(), you.chest()) > .97f;
        int aiming = 0; // they do not all fire at once either
        for (const Body& o : all)
            aiming += &o != &b && o.side != 0 && o.arm != Arm::Fists && o.mind.aimed > 0 && o.standing();
        if (b.rounds[size_t(b.arm)] == 0) {
            b.wish.reload = b.act == Act::Free;
            go = side * m.circle - at * .4f;
        } else if (clear && far < (close ? 15.f : 32.f) && m.wait <= 0 && aiming < (you.health < 40 ? 1 : 2)) {
            b.wish.guard = true; // the arm comes up, and there is time to do something about it
            m.aimed += dt;
            if (m.aimed > mix(1.15f, .65f, b.skill)) {
                b.wish.strike = true;
                if (m.burst <= 0)
                    m.burst = close ? 1 : 1 + int(random() * 3);
                if (--m.burst > 0)
                    m.aimed -= .34f;
                else {
                    m.aimed = 0;
                    m.wait = mix(2.8f, 1.5f, b.skill) * (.7f + .6f * random());
                }
            }
        } else {
            m.aimed = 0;
            go = side * m.circle;
            if (far > best + 3 || !clear)
                go += at * 1.3f;
            else if (far < best - 4)
                go = go - at * 1.1f;
        }
    } else {
        int busy = 0;
        for (const Body& o : all)
            busy += &o != &b && o.side != 0 && o.mind.turn && o.standing();
        // Two at a time, and one when you are nearly done: a fight, not a stampede
        const int most = you.health < 35 ? 1 : 2;
        if (!m.turn && m.wait <= 0 && busy < most && you.standing())
            m.turn = true;
        if (m.turn && !you.standing())
            m.turn = false, m.wait = .8f;
        if (m.turn) {
            if (far > 1.45f) {
                go = at;
                b.wish.run = far > 4;
            } else if (b.act == Act::Free) {
                const float k = random();
                if (k < .25f * b.skill + .08f)
                    b.wish.kick = true;
                else
                    b.wish.strike = true;
                if (m.burst <= 0)
                    m.burst = 1 + int(random() * (1 + 2 * b.skill));
                if (--m.burst <= 0) {
                    m.turn = false;
                    m.wait = mix(1.9f, .8f, b.skill) * (.7f + .6f * random());
                }
            }
        } else {
            const float ring = 3.1f;
            go = side * (m.circle * .75f) + at * std::clamp((far - ring) * .8f, -1.f, 1.f);
            b.wish.guard = far < 4.5f;
            b.wish.run = far > 8;
            // The good ones see it coming
            if (you.striking() && far < 2.4f && !you.struck && m.change <= 0) {
                m.change = 1.2f;
                m.aimed = random() < b.skill * .7f ? .5f : 0;
            }
            m.change -= dt;
            m.aimed -= dt;
            b.wish.guard = b.wish.guard && (m.aimed > 0 || far > 2.4f);
        }
    }
    // Round whatever is in the way
    if (len(go) > .1f) {
        const float wants = std::min(1.f, len(go)) * 1.5f;
        m.stuck = b.pace < wants * .35f ? m.stuck + dt : std::max(0.f, m.stuck - dt * 2);
        if (m.stuck > .5f) {
            m.circle = -m.circle;
            m.stuck = -.9f;
        }
        if (m.stuck < 0)
            go = side * (m.circle * 1.4f) + at * .35f;
        b.wish.move = len(go) > 1 ? norm(go) : go;
    }
}
