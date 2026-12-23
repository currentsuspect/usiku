// Blows, shots, and what they do to people.
#include "sim/folk.hpp"
const ArmInfo& info(Arm a) {
    static const ArmInfo all[kArms] = {
        {"Fists", 0, 0, 0, 0, 0, 0, 0},
        {"Pistol", 12, 1, .19f, 27, .012f, 90, 1.25f},
        {"Shotgun", 6, 8, .82f, 12, .062f, 38, 1.9f},
    };
    return all[size_t(a)];
}
const Blow& blow(Act a) {
    static const Blow jab{.10f, .30f, 1.25f, 9, 1.0f, .045f, 0}, cross{.13f, .38f, 1.30f, 13, 1.7f, .06f, 0},
        hook{.19f, .56f, 1.25f, 21, 3.2f, .10f, 1}, kick{.24f, .66f, 1.55f, 20, 4.8f, .09f, 1},
        charge{.16f, .62f, 1.40f, 18, 5.6f, .11f, 2};
    switch (a) {
    case Act::Cross:
        return cross;
    case Act::Hook:
        return hook;
    case Act::Kick:
        return kick;
    case Act::Charge:
        return charge;
    default:
        return jab;
    }
}
int Folk::meant(const Body& b, V3 look, float within, float wide) const {
    int best = -1;
    float score = 1e9f;
    look.y = 0;
    look = norm(look);
    for (const Body& o : all) {
        if (o.side == b.side || !o.standing())
            continue;
        V3 d = o.pos - b.pos;
        d.y = 0;
        const float l = len(d), turn = std::acos(std::clamp(dot(d * (1 / std::max(.01f, l)), look), -1.f, 1.f));
        if (l > within || turn > wide)
            continue;
        if (const float s = l * (1 + turn * 2.2f); s < score) {
            score = s;
            best = index(o);
        }
    }
    return best;
}
void Folk::begin(Body& b, Act a) {
    b.act = a;
    b.t = 0;
    b.struck = false;
    if (!b.striking())
        return;
    const float quick = b.side == 0 ? 1.f : .9f;
    news.push_back({News::Swing, b.chest(), {}, a >= Act::Hook ? 1.f : .6f, index(b), b.on});
    // The hand goes to whoever was meant, and the feet carry it there
    const V3 want = len(b.wish.move) > .1f && !b.wish.guard ? b.wish.move : b.wish.guard ? b.wish.look : b.forward();
    b.mark = meant(b, want, a == Act::Charge ? 4.f : 3.1f, 1.35f);
    V3 dir = b.forward();
    float step = a == Act::Charge ? 6.4f : .9f;
    if (b.mark >= 0) {
        V3 d = all[size_t(b.mark)].pos - b.pos;
        d.y = 0;
        const float l = len(d);
        dir = norm(d);
        b.face = std::atan2(-dir.x, -dir.z);
        step = std::clamp((l - .92f) / blow(a).hits, a == Act::Charge ? 4.5f : .4f, 7.f) * quick;
    }
    b.vel = {dir.x * step, b.vel.y, dir.z * step};
}
void Folk::land(Body& b) {
    const Blow& k = blow(b.act);
    int hit = -1;
    float nearest = 1e9f;
    for (const Body& o : all) {
        if (o.side == b.side || !o.standing())
            continue;
        V3 d = o.pos - b.pos;
        if (std::fabs(d.y) > 1.1f)
            continue;
        d.y = 0;
        const float l = len(d);
        if (l > k.reach + .25f || dot(d * (1 / std::max(.01f, l)), b.forward()) < .55f || l > nearest)
            continue;
        nearest = l;
        hit = index(o);
    }
    if (hit < 0)
        return;
    Body& o = all[size_t(hit)];
    const V3 dir = norm(V3{o.pos.x - b.pos.x, 0, o.pos.z - b.pos.z});
    if (o.act == Act::Dodge && o.t > .03f && o.t < .32f)
        return; // that was close
    const V3 at = o.pos + V3{0, b.act == Act::Kick ? 1.02f : b.act == Act::Charge ? 1.2f : 1.52f, 0} - dir * .22f;
    if (o.guard > .5f && dot(o.forward(), dir) < -.25f) {
        if (o.guardAge < .22f) { // met at the right moment: the one who swung pays for it
            news.push_back({News::Parried, at, dir, 1, hit, o.on});
            b.act = Act::Stagger;
            b.t = 0;
            b.vel = dir * -2.2f;
            b.held = o.held = .10f;
            return;
        }
        news.push_back({News::Blocked, at, dir, .6f, hit, o.on});
        o.health = std::max(1.f, o.health - k.damage * b.strength * .12f);
        o.vel += dir * (k.push * .45f);
        o.recoil = .6f;
        b.held = o.held = k.holds * .6f;
        if (b.act != Act::Kick)
            return;
        o.guard = 0; // but a boot goes through a guard
        o.act = Act::Stagger;
        o.t = .25f;
        return;
    }
    const bool finish = o.act == Act::Stagger || o.health < o.full * .3f;
    const int force = b.act == Act::Kick && finish ? 2 : k.force;
    news.push_back({News::Hit, at, dir, clamp01(k.damage / 24), hit, o.on});
    b.held = k.holds;
    hurt(o, index(b), k.damage * b.strength, dir, k.push, force);
    o.held = k.holds;
}
void Folk::hurt(Body& o, int by, float damage, V3 dir, float push, int force) {
    if (o.out || o.away)
        return;
    o.health -= damage;
    o.hurt = 1;
    o.sinceHurt = 0;
    o.thrown = dir;
    o.steady = 0;
    if (o.side != 0) {
        o.mind.awake = true;
        o.mind.aimed = std::min(o.mind.aimed, .2f);
        o.mind.wait = std::max(o.mind.wait, .35f);
    }
    if (o.health <= 0) {
        o.health = 0;
        o.out = true;
        force = 2;
        push = std::max(push, 3.4f);
    }
    if (!o.standing() && !o.out)
        return;
    const V3 v = dir * push;
    o.vel = {o.vel.x * .3f + v.x, o.vel.y, o.vel.z * .3f + v.z};
    if (force >= 2) {
        const bool already = o.act == Act::Fall || o.act == Act::Lie;
        if (!already) {
            o.act = Act::Fall;
            o.t = 0;
            o.vel.y = std::max(o.vel.y, 1.9f);
            o.grounded = false;
        }
        o.carrying = false;
    } else if (force == 1 || (o.act != Act::Stagger && o.act != Act::Fall)) {
        if (o.side == 0 && force == 0 && o.striking() && !o.struck)
            return; // the player's own swing is not stolen by a light tap
        o.act = force ? Act::Stagger : Act::Flinch;
        o.t = 0;
    }
    lastBy = by;
}
void Folk::deeds(Body& b, float dt) {
    b.t += dt;
    b.recoil = std::max(0.f, b.recoil - dt * 5);
    const ArmInfo& gun = info(b.arm);
    const size_t arm = size_t(b.arm);
    // A gun settles while the feet are still, and jumps when it fires or its owner is hit
    const float still = b.aim > .9f ? clamp01(1 - len(V3{b.vel.x, 0, b.vel.z}) / 2.4f) : 0;
    b.steady = b.aim < .5f ? 0 : clamp01(b.steady + dt * (still > .4f ? 1.5f * still : -1.6f));
    auto done = [&](Act next = Act::Free) {
        b.act = next;
        b.t = 0;
    };
    switch (b.act) {
    case Act::Jab:
    case Act::Cross:
    case Act::Hook:
    case Act::Kick:
    case Act::Charge: {
        const Blow& k = blow(b.act);
        const float slow = b.side == 0 ? 1 : 2.6f; // theirs can be seen coming
        const float at = b.side == 0 ? b.t : b.t < k.hits * slow ? b.t / slow : b.t - k.hits * (slow - 1);
        if (!b.struck && at >= k.hits) {
            b.struck = true;
            b.vel = b.vel * .35f;
            land(b);
            if (b.act == Act::Stagger)
                return;
        }
        if (b.struck && b.side == 0 && at > k.hits + .07f) { // the next one of three, or a boot, flows out of this one
            if (b.kickFor > 0 && b.act != Act::Kick) {
                b.kickFor = 0;
                begin(b, Act::Kick);
                return;
            }
            if (b.strikeFor > 0 && b.act <= Act::Cross) {
                b.strikeFor = 0;
                begin(b, b.act == Act::Jab ? Act::Cross : Act::Hook);
                return;
            }
        }
        if (at >= k.ends)
            done();
        return;
    }
    case Act::Dodge:
        if (b.t > .40f)
            done();
        return;
    case Act::Flinch:
        if (b.t > .24f)
            done();
        return;
    case Act::Stagger:
        if (b.t > (b.side == 0 ? .42f : .95f))
            done();
        return;
    case Act::Fall:
        if (b.t > .5f && b.grounded) {
            news.push_back({News::Down, b.pos, b.thrown, 1, index(b), b.on});
            done(Act::Lie);
        }
        return;
    case Act::Lie:
        if (!b.out && b.t > (b.side == 0 ? .45f : 1.1f))
            done(Act::Rise);
        return;
    case Act::Rise:
        if (b.t > (b.side == 0 ? .55f : .8f))
            done();
        return;
    case Act::Lift:
        if (b.t > .62f)
            done();
        return;
    case Act::Reload:
        if (b.t > gun.reload || b.arm == Arm::Fists) {
            const int n = std::min(gun.holds - b.rounds[arm], b.spare[arm]);
            b.rounds[arm] += std::max(0, n);
            b.spare[arm] -= b.side == 0 ? std::max(0, n) : 0;
            done();
        }
        break;
    case Act::Free:
        break;
    }
    if (b.out || b.carrying)
        return;
    if (b.act == Act::Free && b.jumpFor > 0 && b.wish.guard && b.arm == Arm::Fists && b.grounded) { // out of the way
        b.jumpFor = 0;
        const V3 d = len(b.wish.move) > .1f ? norm(b.wish.move) : -b.forward();
        b.vel = {d.x * 6.6f, 0, d.z * 6.6f};
        news.push_back({News::Jump, b.pos, {}, .6f, index(b), b.on});
        done(Act::Dodge);
        return;
    }
    if (b.act == Act::Free && b.kickFor > 0 && b.grounded) {
        b.kickFor = 0;
        begin(b, Act::Kick);
        return;
    }
    if (b.arm == Arm::Fists) {
        if (b.act == Act::Free && b.strikeFor > 0 && b.grounded) {
            b.strikeFor = 0;
            begin(b, b.pace > 4.9f && !b.wish.guard ? Act::Charge : Act::Jab);
        }
        return;
    }
    if (b.act == Act::Free && b.reloadFor > 0 && b.rounds[arm] < gun.holds && b.spare[arm] > 0) {
        b.reloadFor = 0;
        news.push_back({News::Reload, b.chest(), {}, 1, index(b), b.on});
        done(Act::Reload);
        return;
    }
    if (b.strikeFor <= 0 || b.act != Act::Free)
        return;
    if (b.aim < .85f) { // fired from the hip: the arm has to come up first
        b.aim = std::min(1.f, b.aim + dt * 14);
        b.face = std::atan2(-b.wish.look.x, -b.wish.look.z);
        b.strikeFor = std::max(b.strikeFor, .02f);
        return;
    }
    if (clock - b.fired < gun.every)
        return;
    b.strikeFor = 0;
    b.fired = clock;
    if (b.rounds[arm] > 0) {
        --b.rounds[arm];
        fire(b);
    } else {
        news.push_back({News::Dry, b.muzzle(), {}, 1, index(b), b.on});
        b.reloadFor = b.spare[arm] > 0 ? .5f : 0;
    }
}
float Folk::sight(V3 a, V3 b, float thick) const {
    const V3 d = b - a;
    const float l = len(d);
    if (l < .01f)
        return 1;
    float first = 1;
    auto box = [&](V3 o, V3 x, V3 z, float hw, float hd, float bottom, float top) { // the slabs of a box, one by one
        float in = 0, out = first;
        const V3 r = a - o;
        const float from[3] = {dot(r, x), dot(r, z), a.y}, way[3] = {dot(d, x), dot(d, z), d.y},
                    lo[3] = {-hw - thick, -hd - thick, bottom}, hi[3] = {hw + thick, hd + thick, top + thick};
        for (int i = 0; i < 3; ++i) {
            if (std::fabs(way[i]) < 1e-6f) {
                if (from[i] < lo[i] || from[i] > hi[i])
                    return;
                continue;
            }
            float p = (lo[i] - from[i]) / way[i], q = (hi[i] - from[i]) / way[i];
            if (p > q)
                std::swap(p, q);
            in = std::max(in, p);
            out = std::min(out, q);
        }
        if (in < out && in > 0)
            first = in;
    };
    std::vector<Solid> solids;
    w.solids((a + b) * .5f, l * .5f + 1, solids);
    for (const Solid& s : solids)
        box(s.o, s.round ? V3{1, 0, 0} : s.x, s.round ? V3{0, 0, 1} : s.z, s.round ? s.w * .85f : s.w,
            s.round ? s.w * .85f : s.d, s.o.y - 2, s.top);
    for (const Block& k : blocks)
        box(k.o, k.x, k.z, k.w, k.d, k.o.y - .5f, k.o.y + k.top);
    const int n = int(l / 2.5f) + 1;
    for (int i = 1; i <= n; ++i) {
        const float f = float(i) / float(n);
        if (f >= first)
            break;
        const V3 p = a + d * f;
        if (p.y < w.height(p.x, p.z) + thick) {
            first = f;
            break;
        }
    }
    return first;
}
void Folk::fire(Body& b) {
    const ArmInfo& gun = info(b.arm);
    const V3 from = b.muzzle();
    const float loose =
        gun.spread + (b.side == 0 ? (1 - b.steady) * .030f + b.recoil * .02f
                                  : mix(.085f, .040f, b.skill) + .012f * all[0].pace); // a moving target is hard
    std::vector<float> took(all.size(), 0.f);
    std::vector<uint8_t> head(all.size(), 0);
    const V3 look = norm(b.wish.look), x = norm(cross(look, {0, 1, 0})), y = cross(x, look);
    for (int n = 0; n < gun.pellets; ++n) {
        const float a = random() * 6.2831853f, r = loose * std::sqrt(random());
        const V3 dir = norm(look + x * (std::cos(a) * r) + y * (std::sin(a) * r));
        const V3 end = from + dir * gun.reach;
        float t = sight(from, end);
        int hit = -1;
        bool high = false;
        for (const Body& o : all) {
            if (o.side == b.side || o.out || o.away)
                continue;
            // The nearest the line comes to an upright body
            const V3 d = o.pos - from;
            const float along = (d.x * dir.x + d.z * dir.z) / std::max(1e-4f, dir.x * dir.x + dir.z * dir.z);
            const V3 p = from + dir * along - o.pos;
            const float miss = std::hypot(p.x, p.z), tall = o.standing() ? 1.80f : .45f;
            if (along <= 0 || along > t * gun.reach)
                continue;
            if (miss < (p.y > 1.5f ? .17f : .30f) && p.y > 0 && p.y < tall) {
                if (o.act == Act::Dodge && o.t < .3f)
                    continue;
                t = along / gun.reach;
                hit = index(o);
                high = p.y > 1.5f;
            } else if (o.side == 0 && miss < 1.3f)
                news.push_back({News::Zip, from + dir * along, dir, 1, index(b), b.on});
        }
        const V3 at = from + dir * (t * gun.reach);
        news.push_back({News::Shot, from, at, n == 0 ? 1.f : 0.f, index(b), b.on});
        if (hit >= 0) {
            const float far = t * gun.reach, fade = b.arm == Arm::Shotgun ? smooth(24, 5, far) : 1;
            took[size_t(hit)] += gun.damage * fade * (high ? 2.2f : 1);
            head[size_t(hit)] |= high;
            news.push_back({News::Hit, at, dir, .8f, hit, all[size_t(hit)].on});
        } else if (t < 1)
            news.push_back({News::Struck, at, dir, .7f, index(b), b.on});
    }
    for (size_t i = 0; i < all.size(); ++i)
        if (took[i] > 0) {
            const V3 dir = norm(V3{look.x, 0, look.z});
            const bool big = took[i] > 45;
            hurt(all[i], index(b), took[i] * (b.side == 0 ? 1 : .30f), dir, big ? 4.4f : 1.2f,
                 big && b.side == 0 ? 2
                 : head[i]          ? 1
                                    : 0);
        }
    b.recoil = 1;
    b.steady *= b.arm == Arm::Shotgun ? 0 : .45f;
    for (Body& o : all) // nobody sleeps through that
        if (o.side != 0 && !o.out && len(o.pos - b.pos) < 60 && !o.mind.awake && o.mind.notice <= 0)
            o.mind.notice = .15f + .5f * random();
}
