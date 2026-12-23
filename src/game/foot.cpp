#include "game/foot.hpp"
namespace {
float yawOf(V3 d) {
    return std::atan2(-d.x, -d.z);
}
float ease(float from, float to, float k) {
    return from + std::remainder(to - from, 6.2831853f) * k;
}
} // namespace
V3 Foot::beside(const Car& car, float s) const {
    // Behind the edge of the door, so it can swing past you
    const V3 p = car.pos + car.right() * (s * (car.s.wide + .42f)) - car.fwd() * (car.s.door.y + .10f);
    return {p.x, w.height(p.x, p.z), p.z};
}
V3 Foot::handle(const Car& car) const {
    const float a = angle(leaf), l = car.s.door.y - car.s.door.x - .10f;
    return car.pos + car.right() * (side * (car.s.wide + .02f + l * std::sin(a))) -
           car.fwd() * (car.s.door.x + l * std::cos(a)) + car.up() * .27f;
}
void Foot::tell(News::What what, const Car& car, float size) {
    folk.news.push_back({what, handle(car), {}, size, 0, folk.me().on});
}
/// The door itself. It is pulled or pushed open, stays while somebody is in the way, and then falls shut by its weight.
void Foot::hinge(const Car& car, float dt) {
    if (door == Door::Leaving || door == Door::Entering || (door == Door::Opening && reach > .20f)) {
        if (leaf <= 0)
            tell(News::Latch, car, 1);
        leaf = std::min(1.f, leaf + dt / .42f);
        hang = 0;
    } else if (leaf > 0) {
        hang += dt;
        if (hang > .14f)
            leaf -= dt * (.6f + (hang - .14f) * 13);
        if (leaf <= 0) {
            leaf = 0;
            tell(News::Shut, car, 1);
        }
    }
}
bool Foot::room(V3 at) const {
    std::vector<Solid> near;
    w.solids(at, 2, near);
    for (const Solid& s : near) {
        const V3 d = at - s.o;
        if (at.y > s.top)
            continue;
        const float gap =
            s.round ? std::hypot(d.x, d.z) - s.w : std::max(std::fabs(dot(d, s.x)) - s.w, std::fabs(dot(d, s.z)) - s.d);
        if (gap < .33f)
            return false;
    }
    return w.ground(at.x, at.z).water < 1.2f;
}
float Foot::gap(const Car& car) const {
    const V3 d = folk.me().pos - car.pos;
    return std::max(std::fabs(dot(d, car.right())) - car.s.wide, std::fabs(dot(d, car.fwd())) - car.s.longHalf);
}
bool Foot::leave(const Car& car) {
    if (door != Door::In || car.speed() > 3.5f)
        return false;
    side = 1; // the driver sits on the right here
    if (!room(beside(car, 1)))
        side = -1;
    if (!room(beside(car, side)))
        return false;
    door = Door::Leaving;
    swing = 0;
    Body& b = folk.me();
    b.away = true;
    b.out = false;
    b.act = Act::Free;
    b.vel = {};
    b.guard = b.aim = b.pace = 0;
    b.face = yawOf(car.right() * side);
    yaw = yawOf(car.fwd());
    pitch = -.08f;
    from = seat(car);
    b.pos = from;
    return true;
}
bool Foot::enter(const Car& car) {
    if (door != Door::Out || gap(car) > 3.2f || !folk.me().standing() || car.speed() > 3.5f)
        return false;
    side = dot(folk.me().pos - car.pos, car.right()) > 0 ? 1.f : -1.f;
    door = Door::Walking;
    walked = 0;
    return true;
}
void Foot::stand(V3 at, float face) {
    Body& b = folk.me();
    const float health = b.health;
    b.pos = {at.x, w.height(at.x, at.z), at.z};
    b.vel = {};
    b.face = yaw = face;
    b.health = health;
    b.act = Act::Free;
    b.out = b.away = false;
    b.grounded = true;
    door = Door::Out;
    swing = 1;
    b.gripping = 0;
    aim = facing();
}
void Foot::reset() {
    folk.clear();
    folk.blocks.clear();
    props.clear();
    Body& b = folk.me();
    b.away = true;
    b.out = b.carrying = false;
    b.act = Act::Free;
    b.health = b.full;
    b.gripping = 0;
    door = Door::In;
    swing = leaf = reach = 0;
    target = -1;
}
void Foot::look(const FootKeys& k, float dt) {
    Body& b = folk.me();
    const bool asked = std::fabs(k.turn) + std::fabs(k.dx) > 1e-4f;
    idle = asked ? 0 : idle + dt;
    flick = std::max(0.f, flick - dt);
    const bool ready = b.wish.guard;
    // Holding guard keeps to one person until they fall or you look at another
    if (!ready)
        target = -1;
    else {
        if (target >= 0 && (size_t(target) >= folk.all.size() || !folk.all[size_t(target)].standing()))
            target = -1;
        const bool gun = b.arm != Arm::Fists;
        if (target < 0)
            target = folk.meant(b, facing(), gun ? 42.f : 9.f, gun ? .75f : 1.6f);
        else if (std::fabs(k.turn) > .5f && flick <= 0) { // the next one, that way round
            const V3 mine = folk.all[size_t(target)].pos - b.pos;
            float best = 1.7f;
            for (size_t i = 1; i < folk.all.size(); ++i) {
                const V3 d = folk.all[i].pos - b.pos;
                const float a = std::remainder(yawOf(mine) - yawOf(d), 6.2831853f) * k.turn;
                if (int(i) != target && folk.all[i].standing() && a > .02f && a < best && len(d) < 42) {
                    best = a;
                    target = int(i);
                }
            }
            flick = .35f;
        }
    }
    if (target >= 0) {
        const Body& o = folk.all[size_t(target)];
        // The sight creeps up to the head as it settles
        V3 to = o.pos + V3{0, mix(1.22f, 1.66f, smooth(.72f, 1, b.steady)), 0} - (b.pos + V3{0, 1.42f, 0});
        to = norm(to);
        aim = norm(mix(aim, to, 1 - std::exp(-dt * 13)));
        yaw = ease(yaw, yawOf(to), 1 - std::exp(-dt * (b.arm == Arm::Fists ? 2.6f : 7)));
        pitch += (std::clamp(to.y * .7f, -.5f, .4f) - .06f - pitch) * (1 - std::exp(-dt * 5));
        return;
    }
    yaw -= k.turn * dt * (ready ? 1.5f : 2.5f) + k.dx;
    pitch = std::clamp(pitch + k.tilt * dt * 1.3f - k.dy, -.75f, .6f);
    const V3 flat{b.vel.x, 0, b.vel.z};
    if (!ready && idle > .7f &&
        b.pace > .8f) { // left alone, the eye drifts round behind you, never when you walk at it
        const float off = std::remainder(yawOf(flat) - yaw, 6.2831853f);
        if (std::fabs(off) < 2.5f)
            yaw += std::sin(off) * std::min(1.f, b.pace / 4) * 1.5f * dt;
        pitch += (-.08f - pitch) * (1 - std::exp(-dt * .8f));
    }
    if (ready)
        aim = norm(mix(aim, gaze(), 1 - std::exp(-dt * 16)));
    else if (const int near = b.arm == Arm::Fists ? -1 : folk.meant(b, facing(), 30, .7f); near >= 0)
        aim = norm(folk.all[size_t(near)].chest() - (b.pos + V3{0, 1.42f, 0}));
    else
        aim = facing();
}
void Foot::step(FootKeys& k, const Car& car, const Traffic& traffic, float dt, const std::vector<Car*>& others,
                const std::vector<Mover>* parked) {
    Body& b = folk.me();
    const bool asked = k.ahead || k.back || k.left || k.right || k.guard || k.jump || k.strike || k.kick || k.reload ||
                       k.arm > 0 || door != Door::Out || b.carrying || b.struck || b.act != Act::Free;
    if (b.habit != Habit::None && (asked || b.settled < 1)) // whatever you were doing, you stop
        if ((b.settled -= dt / .45f) <= 0)
            b.habit = Habit::None, b.settled = 0;
    // Everything on wheels near anyone on foot
    folk.blocks.clear();
    auto put = [&](V3 p, V3 f, V3 v, float half, float longHalf, float high, float down) {
        if (len(p - b.pos) > 60)
            return;
        f = norm(V3{f.x, 0, f.z});
        folk.blocks.push_back({p - V3{0, down, 0}, {-f.z, 0, f.x}, f, v, half, longHalf, high});
    };
    if (door == Door::In || door == Door::Out || door == Door::Walking || door == Door::Opening)
        put(car.pos, car.fwd(), car.vel, car.s.wide, car.s.longHalf, 1.22f, .48f);
    for (const Car* c : others)
        if (c != &car)
            put(c->pos, c->fwd(), c->vel, c->s.wide, c->s.longHalf, 1.22f, .48f);
    for (const std::vector<Mover>* some : {&traffic.all, parked})
        if (some)
            for (const Mover& m : *some)
                put(m.pos, m.fwd, m.vel, m.half, m.longHalf,
                    m.ride == Ride::Lorry    ? 2.4f
                    : m.ride == Ride::Matatu ? 2.1f
                                             : 1.35f,
                    0);
    hinge(car, dt);
    b.gripping = std::max(0.f, b.gripping - dt * 5);
    switch (door) {
    case Door::In:
        b.away = true;
        b.pos = leaf > 0 ? seat(car) : car.pos - car.up() * .45f;
        b.wish = {};
        yaw = yawOf(car.fwd());
        break;
    case Door::Leaving:
        if (leaf < .6f) // the door first
            break;
        swing += dt / .70f;
        b.pos = mix(from, beside(car, side), smooth(.15f, 1, swing));
        if (swing >= 1) {
            stand(b.pos, b.face);
            yaw = yawOf(car.fwd());
        }
        break;
    case Door::Entering:
        if (swing > .22f && swing - dt / .72f <= .22f)
            tell(News::Seat, car, 1);
        swing -= dt / .72f;
        b.pos = mix(seat(car), from, smooth(0, .9f, swing));
        b.face = ease(b.face, yawOf(car.fwd()), 1 - std::exp(-dt * 8));
        if (swing <= 0) {
            door = Door::In;
            b.act = Act::Free;
        }
        break;
    case Door::Walking: {
        const V3 to = beside(car, side), d{to.x - b.pos.x, 0, to.z - b.pos.z};
        walked += dt;
        b.wish = {};
        b.wish.move = norm(d);
        if (len(d) < .30f || walked > 1.6f) {
            door = Door::Opening;
            reach = 0;
            b.wish = {};
        }
        break;
    }
    case Door::Opening: { // a hand on the handle, then the door comes to you
        reach += dt;
        b.wish = {};
        b.vel = {};
        b.face = ease(b.face, yawOf(car.right() * -side + car.fwd() * .35f), 1 - std::exp(-dt * 12));
        b.grip = handle(car);
        b.gripping = smooth(0, .18f, reach);
        if (leaf > .8f) {
            door = Door::Entering;
            swing = 1;
            from = b.pos;
            b.away = true;
            b.pace = 0;
        }
        break;
    }
    case Door::Out: {
        V3 go = facing() * (float(k.ahead) - float(k.back));
        const V3 f = facing();
        go += V3{-f.z, 0, f.x} * (float(k.right) - float(k.left));
        b.wish.move = len(go) > .1f ? norm(go) : V3{};
        // Held or tapped once: a keyboard cannot always tell three held keys from two, and a thumb gets tired
        if (k.run && !shift)
            running = !running || b.pace < 2.5f;
        shift = k.run;
        rested = len(go) > .1f ? 0 : rested + dt;
        if (rested > .25f || k.guard || b.act != Act::Free)
            running = false;
        b.wish.run = k.run || running;
        // On the run, left and right bring you round: eye and all, so ahead stays ahead
        if (b.wish.run && k.ahead && !k.guard)
            yaw -= (float(k.right) - float(k.left)) * 1.5f * dt;
        b.wish.guard = k.guard && !b.carrying;
        look(k, dt);
        b.wish.look = aim;
        b.wish.jump |= k.jump;
        b.wish.strike |= k.strike;
        b.wish.kick |= k.kick;
        b.wish.reload |= k.reload;
        if (k.arm > 0 && k.arm <= kArms && b.act == Act::Free) {
            const Arm a = Arm(k.arm - 1);
            if (a == Arm::Fists || b.rounds[size_t(a)] + b.spare[size_t(a)] > 0) {
                b.arm = a;
                b.aim = b.guard = 0;
            }
        }
        break;
    }
    }
    k.jump = k.strike = k.kick = k.reload = false;
    k.arm = 0;
    k.dx = k.dy = 0;
    if (b.sinceHurt > 6 && !b.out) // you get your breath back, though not all of it
        b.health = std::max(b.health, std::min(b.full * .7f, b.health + dt * 7));
    std::vector<uint8_t> was(folk.all.size());
    for (size_t i = 0; i < folk.all.size(); ++i)
        was[i] = folk.all[i].out;
    folk.step(dt);
    for (size_t i = 1; i < was.size(); ++i)
        if (folk.all[i].out && !was[i]) { // what was in the pockets
            const Body& o = folk.all[i];
            props.push_back({Prop::Cash, o.pos + o.right() * .5f, o.face, 0, 80 + int(i * 37 % 5) * 40});
            if (o.arm != Arm::Fists)
                props.push_back({Prop::Ammo, o.pos - o.right() * .5f, o.face, 0, o.arm == Arm::Pistol ? 10 : 5, o.arm});
        }
    for (size_t i = 0; i < props.size();) {
        Prop& p = props[i];
        p.age += dt;
        const V3 d = p.pos - b.pos;
        if (p.kind == Prop::Crate || p.age < .7f || b.away || b.out || std::hypot(d.x, d.z) > 1.0f) {
            ++i;
            continue;
        }
        if (p.kind == Prop::Cash)
            cash += p.worth;
        else
            b.spare[size_t(p.arm)] += p.worth;
        taken = true;
        props.erase(props.begin() + long(i));
    }
}
