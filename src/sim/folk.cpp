#include "sim/folk.hpp"
float Folk::random() {
    seed = seed * 1664525u + 1013904223u;
    return float(seed >> 8) / 16777216.f;
}
void Folk::add(V3 at, float face, Arm arm, float health, float skill, int look) {
    if (all.size() >= kMost)
        return;
    Body b;
    b.pos = {at.x, w.height(at.x, at.z), at.z};
    b.face = face;
    b.side = 1;
    b.arm = arm;
    b.health = b.full = health;
    b.skill = skill;
    b.strength = .55f;
    b.rounds[size_t(arm)] = info(arm).holds;
    b.spare[size_t(arm)] = 999;
    b.look = look;
    b.wish.look = b.forward();
    b.mind.circle = random() < .5f ? -1.f : 1.f;
    b.mind.wait = random();
    b.stride = random();
    all.push_back(b);
}
int Folk::awake() const {
    int n = 0;
    for (const Body& b : all)
        n += b.side != 0 && !b.out && b.mind.awake;
    return n;
}
int Folk::standing() const {
    int n = 0;
    for (const Body& b : all)
        n += b.side != 0 && !b.out;
    return n;
}
void Folk::step(float dt) {
    clock += dt;
    for (Body& b : all)
        if (b.side != 0 && !b.out)
            think(b, dt);
    for (Body& b : all) {
        if (b.away)
            continue;
        // A press outlives its moment a little, so a hand that is slightly early still gets what it asked for
        auto press = [&](bool& now, float& left) {
            left = now ? .24f : left - dt;
            now = false;
        };
        press(b.wish.jump, b.jumpFor);
        press(b.wish.strike, b.strikeFor);
        press(b.wish.kick, b.kickFor);
        press(b.wish.reload, b.reloadFor);
        b.hurt = std::max(0.f, b.hurt - dt * 3);
        b.sinceHurt += dt;
        if (b.held > 0) {
            b.held -= dt;
            continue;
        }
        deeds(b, dt);
        move(b, dt);
    }
    for (size_t i = 0; i < all.size(); ++i) // nobody stands inside anybody
        for (size_t k = i + 1; k < all.size(); ++k) {
            Body &a = all[i], &b = all[k];
            if (!a.standing() || !b.standing())
                continue;
            V3 d = b.pos - a.pos;
            if (std::fabs(d.y) > 1.5f)
                continue;
            d.y = 0;
            const float l = len(d);
            if (l < .62f && l > 1e-4f) {
                const V3 n = d * ((.62f - l) * .5f / l);
                a.pos = a.pos - n;
                b.pos += n;
            }
        }
}
namespace {
float turnTo(float from, float to, float most) {
    const float d = std::remainder(to - from, 6.2831853f);
    return from + std::clamp(d, -most, most);
}
float yawOf(V3 d) {
    return std::atan2(-d.x, -d.z);
}
} // namespace
void Folk::move(Body& b, float dt) {
    const Ground g = w.ground(b.pos.x, b.pos.z);
    b.on = g.surface;
    b.wade = b.pos.y < g.height + .05f + g.water ? g.water : 0;
    const bool free = b.act == Act::Free || b.act == Act::Reload, ready = b.wish.guard && !b.carrying && free;
    const float up = ready ? 1.f : 0.f;
    b.guard = toward(b.guard, b.arm == Arm::Fists ? up : 0, dt * 9);
    b.aim = toward(b.aim, b.arm == Arm::Fists ? 0 : up, dt * 6.5f);
    b.guardAge = ready ? b.guardAge + dt : 0;
    V3 flat{b.vel.x, 0, b.vel.z};
    if (free && !b.out) {
        float top = ready                     ? 2.1f
                    : b.wish.run              ? 6.2f
                    : b.side == 0 && !awake() ? 2.0f
                                              : 3.4f; // nobody strolls into a fight
        if (b.carrying)
            top = b.wish.run ? 3.7f : 1.7f;
        if (b.side != 0)
            top *= ready ? .8f : .82f;
        top *= 1 - .55f * clamp01(b.wade);
        V3 want = b.wish.move * top;
        // Uphill is work, and a cliff is not a path
        if (const float l = len(want); l > .1f) {
            const V3 n = want * (1 / l);
            const float rise = (w.height(b.pos.x + n.x * .8f, b.pos.z + n.z * .8f) - g.height) / .8f;
            want = want * std::clamp(1.12f - rise * .75f, .0f, 1.f);
        }
        const float going = len(flat);
        if (!ready && b.grounded && going > 1.5f && dot(want, flat) > 0) { // bring the way round first, then the pace
            const float side = std::remainder(yawOf(want) - yawOf(flat), 6.2831853f),
                        by = std::clamp(side, -13 / going * dt, 13 / going * dt), c = std::cos(by), n = std::sin(by);
            flat = {flat.x * c + flat.z * n, 0, flat.z * c - flat.x * n};
        }
        const V3 dv = want - flat;
        const bool faster = dot(want, want) > dot(flat, flat);
        const float most = (!b.grounded ? 3.5f
                            : faster    ? mix(16.f, 7.f, smooth(1.5f, 5.5f, going))
                                        : mix(15.f, 10.5f, smooth(2.2f, 5.0f, going))) * // weight takes room to stop
                           dt,
                    l = len(dv);
        flat = l > most ? flat + dv * (most / l) : want;
        const float v = len(flat);
        if (ready || (b.arm != Arm::Fists && b.recoil > .05f))
            b.face = turnTo(b.face, yawOf(b.wish.look), 11 * dt);
        else if (len(b.wish.move) > .1f) { // faces where it goes: a run cannot point one way and travel another
            const float k = smooth(1.2f, 3.5f, v);
            const V3 to = b.wish.move * (1 - k) + flat * (k / std::max(.1f, v));
            b.face = turnTo(b.face, yawOf(len(to) > .1f ? to : b.wish.move), 9 * dt);
        }
    } else if (b.grounded) {
        const float slip = b.act == Act::Fall    ? 5.f
                           : b.act == Act::Dodge ? 3.f
                           : b.striking()        ? 6.f
                                                 : 9.f,
                    l = len(flat);
        flat = l > slip * dt ? flat * (1 - slip * dt / l) : V3{};
        flat = flat * (1 - dt * (b.act == Act::Lie ? 9 : 1.5f));
    }
    if (free && b.jumpFor > 0 && b.grounded && !b.carrying && !ready) {
        b.jumpFor = 0;
        b.vel.y = 4.3f;
        b.grounded = false;
        news.push_back({News::Jump, b.pos, {}, 1, index(b), b.on});
    }
    const V3 gain = (flat - V3{b.vel.x, 0, b.vel.z}) * (1 / std::max(1e-4f, dt));
    b.push = mix(b.push, V3{dot(gain, b.right()), 0, -dot(gain, b.forward())}, 1 - std::exp(-dt * 9));
    b.vel = {flat.x, b.vel.y - 12.5f * dt, flat.z};
    b.pos += b.vel * dt;
    meet(b);
    // The highest thing underfoot: the ground, a roof, a bonnet
    float floor = w.height(b.pos.x, b.pos.z);
    for (const Block& k : blocks) {
        const V3 d = b.pos - k.o;
        const float top = k.o.y + k.top;
        if (std::fabs(dot(d, k.x)) < k.w && std::fabs(dot(d, k.z)) < k.d && b.pos.y > top - .35f)
            floor = std::max(floor, top);
    }
    const bool was = b.grounded;
    b.air = b.grounded ? 0 : b.air + dt;
    if (b.pos.y <= floor || (was && b.vel.y <= 0 && b.pos.y < floor + .35f)) {
        const float drop = -b.vel.y;
        b.pos.y = b.pos.y < floor ? std::min(floor, b.pos.y + std::max(.05f, (floor - b.pos.y) * 20 * dt)) : floor;
        b.vel.y = 0;
        b.grounded = true;
        if (!was) {
            news.push_back({News::Land, b.pos, {}, clamp01(drop / 7), index(b), b.on});
            if (drop > 9 && b.standing())
                hurt(b, -1, (drop - 9) * 9, V3{0, 0, 0}, 0, drop > 11 ? 2 : 1);
        }
    } else
        b.grounded = false;
    // Steps are counted by the ground that goes past, so feet never slide
    flat = {b.vel.x, 0, b.vel.z}; // what is left of it, after whatever was in the way
    const float v = len(flat);
    b.pace += (v - b.pace) * (1 - std::exp(-dt * 14));
    if (b.grounded && b.standing() && v > .15f && b.act != Act::Dodge) {
        const float before = b.stride, along = dot(flat, b.forward()) < -.3f * v ? -1.f : 1.f;
        b.stride += along * v / (.95f + .36f * b.pace) * dt;
        if (std::floor(before * 2) != std::floor(b.stride * 2))
            news.push_back({b.wade > .12f ? News::Wade : News::Step, b.pos, {}, clamp01(.3f + v / 7), index(b), b.on});
        b.stride -= std::floor(b.stride);
    }
}
void Folk::meet(Body& b) {
    constexpr float R = .30f;
    auto box = [&](V3 o, V3 x, V3 z, float hw, float hd) { // returns the way out, or nothing
        const V3 d = b.pos - o;
        const float a = dot(d, x), c = dot(d, z), px = hw + R - std::fabs(a), pz = hd + R - std::fabs(c);
        if (px <= 0 || pz <= 0)
            return V3{};
        return px < pz ? x * (a < 0 ? -px : px) : z * (c < 0 ? -pz : pz);
    };
    auto out = [&](V3 n) {
        const float l = len(n);
        if (l < 1e-5f)
            return;
        b.pos += n;
        n = n * (1 / l);
        if (const float into = dot(b.vel, n); into < 0)
            b.vel = b.vel - n * into;
    };
    w.solids(b.pos, 1.5f, near);
    for (const Solid& s : near) {
        if (b.pos.y > s.top - .05f)
            continue;
        if (s.round) {
            V3 d = b.pos - s.o;
            d.y = 0;
            if (const float l = len(d); l < s.w + R && l > 1e-4f)
                out(d * ((s.w + R - l) / l));
        } else
            out(box(s.o, s.x, s.z, s.w, s.d));
    }
    for (const Block& k : blocks) {
        if (b.pos.y > k.o.y + k.top - .35f || b.pos.y < k.o.y - 1.5f)
            continue;
        const V3 n = box(k.o, k.x, k.z, k.w, k.d);
        const float l = len(n);
        if (l < 1e-5f)
            continue;
        const float speed = dot(k.vel - b.vel, n * (1 / l));
        out(n);
        if (speed > 3.2f && b.act != Act::Fall && b.act != Act::Lie) { // run into by a tonne of car
            hurt(b, -1, (speed - 2) * (speed - 2) * 1.1f, norm(k.vel), speed * .8f, 2);
            b.vel.y = std::min(4.5f, speed * .35f);
            b.grounded = false;
        }
    }
    // Knee deep is fun, chest deep is a wall
    if (const Ground g = w.ground(b.pos.x, b.pos.z); g.water > 1.15f) {
        const float e = 1.5f;
        const V3 shallow{w.ground(b.pos.x - e, b.pos.z).water - w.ground(b.pos.x + e, b.pos.z).water, 0,
                         w.ground(b.pos.x, b.pos.z - e).water - w.ground(b.pos.x, b.pos.z + e).water};
        if (len(shallow) > .01f)
            out(norm(shallow) * std::min(.05f, (g.water - 1.15f) * .5f));
    }
}
