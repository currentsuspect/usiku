#include "sim/loose.hpp"
namespace {
constexpr size_t kMost = 420;
struct Made {
    V3 half;
    float mass, bounce;
};
constexpr Made kMade[] = {
    {{.24f, .42f, .24f}, 9, .32f},   // bin
    {{.30f, .17f, .22f}, 6, .18f},   // crate
    {{.23f, .40f, .23f}, 3, .38f},   // chair
    {{.17f, .34f, .17f}, 2.2f, .3f}, // cone
    {{.27f, .16f, .27f}, 7, .10f},   // basket
    {{.11f, .21f, .18f}, 4, .34f},   // can
    {{.31f, .10f, .31f}, 9, .55f},   // tyre
    {{.24f, .20f, .20f}, 2, .10f},   // box
    {{.06f, .06f, .06f}, .25f, .4f}, // fruit
    {{.30f, .015f, .05f}, 1, .2f},   // plank
};
static_assert(std::size(kMade) == size_t(Loose::Kind::Count));
V3 flat(V3 v) {
    return norm(V3{v.x, 0, v.z});
}
/// How far the lowest point is under the middle, the way it lies now.
float under(const Loose::Item& t, V3 half) {
    return std::fabs(t.q.rot({1, 0, 0}).y) * half.x + std::fabs(t.q.rot({0, 1, 0}).y) * half.y +
           std::fabs(t.q.rot({0, 0, 1}).y) * half.z;
}
} // namespace
V3 Loose::half(Kind k) {
    return kMade[size_t(k)].half;
}
float Loose::mass(Kind k) {
    return kMade[size_t(k)].mass;
}
float Loose::random() {
    seed = seed * 1664525u + 1013904223u;
    return float(seed >> 8) / 16777216.f;
}
void Loose::clear() {
    items.clear();
    parked.clear();
    parkedIn.clear();
    out.clear();
    news.clear();
}
void Loose::put(const World& world, Kind k, V3 at, float turn, int tile, float lift) {
    if (items.size() >= kMost)
        return;
    world.solids(at, .5f, walls);
    if (!walls.empty())
        return;
    Item t;
    t.kind = k;
    t.q = Quat::yaw(turn);
    t.pos = {at.x, world.height(at.x, at.z) + half(k).y + lift, at.z};
    t.look = seed >> 8;
    t.tile = tile;
    items.push_back(t);
}
void Loose::furnish(const World& world, int tile) {
    const int across = world.tilesAcross();
    seed = 7177u + unsigned(tile) * 2654435761u; // the same street every time you come back
    for (auto& [n, from] : world.roadsIn(tile % across, tile / across)) {
        const Road& road = world.roads[size_t(n)];
        for (int i = from; i < from + 24 && i < int(road.p.size()) - 4; i += 5) {
            const float shops = road.isStreet() ? 1.f : road.town[size_t(i)];
            for (float side : {-1.f, 1.f}) {
                const float roll = random(), kind = random(), turn = random() * 6.28f;
                if (shops < .5f || i < 6)
                    continue;
                bool corner = false; // nothing where people cross
                for (auto& [at, j] : world.junctionsOn(n))
                    corner |= std::abs(at - i) * World::kStep < world.junctions[size_t(j)].r + 9;
                if (corner)
                    continue;
                const RoadPoint& p = road.at(i);
                const V3 across3 = flat(p.right) * side, along = flat(p.dir);
                const float edge = road.half + (road.isStreet() ? 0.f : 1.f), face = std::atan2(-across3.x, -across3.z);
                auto at = [&](float away, float on) { return p.p + across3 * (edge + away) + along * on; };
                if (!closed && road.isStreet() && roll > .74f && (i % 17) > 2 && (i % 17) < 13) { // left at the kerb
                    Mover m;
                    m.ride = kind < .55f ? Ride::Saloon : kind < .80f ? Ride::TukTuk : Ride::Matatu;
                    m.look = int(random() * 4);
                    m.half = m.ride == Ride::TukTuk ? .65f : m.ride == Ride::Matatu ? 1.f : .86f;
                    m.longHalf = m.ride == Ride::TukTuk ? 1.35f : m.ride == Ride::Matatu ? 2.6f : 2.1f;
                    m.mass = m.ride == Ride::TukTuk ? 420.f : m.ride == Ride::Matatu ? 2300.f : 1150.f;
                    m.pos = at(.80f, 0);
                    m.pos.y = world.height(m.pos.x, m.pos.z);
                    m.fwd = along * -side; // they drive on the left here, and park that way too
                    m.brake = 0;
                    world.solids(m.pos, 2.4f, walls);
                    bool room = true;
                    for (const Solid& s : walls)
                        room &= !s.round && std::fabs(dot(m.pos - s.o, s.x)) > s.w + 1.2f + m.longHalf * .1f;
                    if (walls.empty() || room) {
                        parked.push_back(m);
                        parkedIn.push_back(tile);
                    }
                } else if (roll < .11f) { // a stall put out in front of a shop
                    for (int k = 0; k < 3; ++k) {
                        const float on = float(k) * .72f - .7f;
                        put(world, Kind::Crate, at(2.5f, on), face, tile);
                        put(world, Kind::Basket, at(2.5f, on), turn, tile, 2 * half(Kind::Crate).y);
                    }
                    put(world, Kind::Basket, at(1.8f, .2f), turn, tile);
                } else if (roll < .19f) { // somewhere to sit and talk
                    for (int k = 0; k < 3; ++k) {
                        const float a = turn + float(k) * 2.1f;
                        put(world, Kind::Chair, at(2.4f, 0) + V3{std::cos(a) * .75f, 0, std::sin(a) * .75f},
                            std::atan2(std::cos(a), std::sin(a)), tile);
                    }
                    put(world, Kind::Crate, at(2.4f, 0), turn, tile);
                } else if (roll < .27f) { // rubbish day
                    put(world, Kind::Bin, at(1.7f, 0), turn, tile);
                    if (kind < .6f)
                        put(world, Kind::Bin, at(1.7f, .62f), turn + 1, tile);
                    put(world, Kind::Box, at(1.8f, -.7f), turn, tile);
                    if (kind > .4f)
                        put(world, Kind::Box, at(1.8f, -.7f), turn + .5f, tile, 2 * half(Kind::Box).y);
                } else if (roll < .32f) { // a puncture, mended while you wait
                    for (int k = 0; k < 4; ++k)
                        put(world, Kind::Tyre, at(2.6f, 0), turn + float(k), tile, float(k) * .2f);
                    put(world, Kind::Tyre, at(2.6f, .8f), turn, tile);
                    put(world, Kind::Can, at(2.1f, -.6f), turn, tile);
                    put(world, Kind::Can, at(2.2f, -.95f), turn + .4f, tile);
                } else if (roll < .35f) { // somebody means to dig here
                    for (int k = 0; k < 4; ++k)
                        put(world, Kind::Cone, at(.35f, float(k) * 1.5f - 2.2f), turn, tile);
                } else if (roll < .42f)
                    for (int k = 0; k < 2 + int(kind * 3); ++k)
                        put(world, kind < .5f ? Kind::Can : Kind::Box, at(2.9f, float(k) * .55f), turn + float(k),
                            tile);
            }
        }
    }
}
/// `share`: how squarely it was caught, 0 a brush .. 1 full on.
void Loose::hit(Item& t, V3 from, V3 vel, float carMass, float share) {
    const float m = mass(t.kind), v = len(vel);
    const V3 away = flat(t.pos - from), go = norm(flat(vel) * 1.6f + away);
    const float speed = v * (.75f + .45f * random()) * carMass / (carMass + m);
    t.vel = go * (speed * (.55f + .45f * share)) + V3{0, std::min(6.5f, speed * (.16f + .24f * random())), 0};
    const V3 roll = cross({0, 1, 0}, go);
    t.om = roll * (std::min(18.f, speed / std::max(.12f, half(t.kind).y) * .35f)) +
           V3{random() - .5f, random() - .5f, random() - .5f} * std::min(9.f, speed);
    t.awake = true;
    t.still = 0;
    news.push_back({t.pos, t.kind, std::min(1.f, speed / 16), true});
}
/// A basket spills and a crate comes apart, if they are hit hard enough.
void Loose::burst(size_t i) {
    const Item was = items[i];
    const Kind into = was.kind == Kind::Basket ? Kind::Fruit : Kind::Plank;
    const int n = was.kind == Kind::Basket ? 7 : 5;
    for (int k = 0; k < n && items.size() < kMost + 60; ++k) {
        Item t = was;
        t.kind = into;
        t.look = was.look;
        t.pos += V3{random() - .5f, random() * .5f, random() - .5f} * .4f;
        t.vel = was.vel * (.6f + .5f * random()) + V3{random() - .5f, random() * .7f, random() - .5f} * 4.5f;
        t.om = V3{random() - .5f, random() - .5f, random() - .5f} * 22;
        items.push_back(t);
    }
    if (was.kind == Kind::Crate)
        items.erase(items.begin() + long(i));
}
void Loose::fly(const World& world, Item& t, float dt) {
    const V3 h = half(t.kind);
    t.vel.y -= 9.8f * dt;
    t.vel = t.vel * (1 - .12f * dt);
    t.pos += t.vel * dt;
    t.q.spin(t.om, dt);
    const float floor = world.height(t.pos.x, t.pos.z), low = under(t, h);
    if (t.pos.y - low < floor) {
        t.pos.y = floor + low;
        const float fall = -t.vel.y;
        if (fall > 1.6f && t.kind != Kind::Fruit)
            news.push_back({t.pos, t.kind, std::min(.7f, fall / 9)});
        t.vel.y = fall > .7f ? fall * kMade[size_t(t.kind)].bounce : 0;
        const bool rolls = t.kind == Kind::Fruit || (t.kind == Kind::Tyre && std::fabs(t.q.rot({0, 1, 0}).y) < .5f);
        const V3 along{t.vel.x, 0, t.vel.z};
        const float v = len(along), drag = (rolls ? 1.1f : 5.5f) * dt;
        const V3 next = along * std::max(0.f, 1 - drag / std::max(.05f, v));
        t.vel.x = next.x;
        t.vel.z = next.z;
        // It turns over the way it slides, and ends lying on one of its sides
        const V3 tumble = cross({0, 1, 0}, next) * (1 / std::max(.08f, low));
        t.om = mix(t.om, tumble, 1 - std::exp(-dt * (rolls ? 14 : 5)));
        if (v < 1.6f && !rolls) {
            V3 best{0, 1, 0};
            float most = 0;
            for (const V3 a : {V3{1, 0, 0}, V3{0, 1, 0}, V3{0, 0, 1}}) {
                const V3 w = t.q.rot(a);
                if (std::fabs(w.y) > most)
                    most = std::fabs(w.y), best = w * (w.y < 0 ? -1.f : 1.f);
            }
            t.om = t.om * std::exp(-dt * 9) + cross(best, {0, 1, 0}) * (60 * dt);
        }
    }
    world.solids(t.pos, .3f, walls);
    for (const Solid& s : walls) {
        if (t.pos.y > s.top)
            continue;
        const V3 d = t.pos - s.o;
        if (s.round) {
            const float l = std::hypot(d.x, d.z);
            if (l < s.w + h.x && l > .01f) {
                const V3 n{d.x / l, 0, d.z / l};
                t.pos += n * (s.w + h.x - l);
                t.vel += n * std::max(0.f, -1.4f * dot(t.vel, n));
            }
            continue;
        }
        const float x = dot(d, s.x), z = dot(d, s.z), in = s.w + h.x - std::fabs(x), deep = s.d + h.x - std::fabs(z);
        if (in <= 0 || deep <= 0)
            continue;
        const V3 n = in < deep ? s.x * (x < 0 ? -1.f : 1.f) : s.z * (z < 0 ? -1.f : 1.f);
        t.pos += n * std::min(in, deep);
        t.vel += n * std::max(0.f, -1.4f * dot(t.vel, n));
    }
    t.still = len(t.vel) + len(t.om) * .1f < .22f ? t.still + dt : 0;
    if (t.still > .5f) {
        t.awake = false;
        t.vel = t.om = {};
    }
}
/// A parked car: heavy, with its handbrake on.
void Loose::shove(const World&, Mover& m, Car& c) {
    const V3 gap = c.pos - m.pos;
    if (std::fabs(gap.x) + std::fabs(gap.z) > 9 || std::fabs(gap.y) > 3)
        return;
    const V3 side = norm(cross(m.fwd, m.up));
    const float co = std::fabs(dot(c.fwd(), m.fwd)), si = std::sqrt(std::max(0.f, 1 - co * co)), x = dot(gap, side),
                z = dot(gap, m.fwd), px = m.half + .92f * co + 2.1f * si - std::fabs(x),
                pz = m.longHalf + 2.1f * co + .92f * si - std::fabs(z);
    if (px <= 0 || pz <= 0)
        return;
    const bool flank = px < pz * .8f;
    const V3 n = flank ? side * (x < 0 ? -1.f : 1.f) : m.fwd * (z < 0 ? -1.f : 1.f);
    c.pos += n * (std::min(px, pz) * .5f);
    const float vn = dot(c.vel - m.vel, n);
    if (vn >= 0)
        return;
    const float j = -1.15f * vn / (1 / c.s.mass + 1 / m.mass), hard = std::min(1.f, -vn / 11);
    c.vel += n * (j / c.s.mass);
    m.vel += n * (-j / m.mass);
    m.yawV += std::clamp((flank ? -z * (x < 0 ? 1.f : -1.f) : x) * j / m.mass * .35f, -3.f, 3.f);
    c.crash = std::max(c.crash, hard);
    c.crashAt = c.pos - n * .95f;
    if (hard > .04f)
        c.struck(hard, Stuff::Panel, c.crashAt);
    if (hard > .25f)
        m.calm = 7; // and its alarm goes off
}
Stuff Loose::stuff(Kind k) {
    switch (k) {
    case Kind::Crate:
        return Stuff::Crate;
    case Kind::Plank:
        return Stuff::Wood;
    case Kind::Tyre:
    case Kind::Cone:
        return Stuff::Rubber;
    case Kind::Basket:
    case Kind::Box:
    case Kind::Fruit:
        return Stuff::Soft;
    default:
        return Stuff::Plastic;
    }
}
void Loose::step(const World& world, std::vector<Car*>& cars, const V3* walker, V3 walking, float dt) {
    const V3 mid = walker ? *walker : cars[0]->pos;
    wait -= dt;
    if (wait <= 0) { // one square at a time, so that no picture has to wait for it
        wait = .03f;
        const int across = world.tilesAcross();
        auto gap = [&](int tile) { // metres from the nearest edge of a square
            const float x = (float(tile % across) + .5f) * World::kTile - World::kReach,
                        z = (float(tile / across) + .5f) * World::kTile - World::kReach;
            return std::hypot(std::max(0.f, std::fabs(mid.x - x) - World::kTile / 2),
                              std::max(0.f, std::fabs(mid.z - z) - World::kTile / 2));
        };
        for (size_t k = 0; k < out.size(); ++k)
            if (gap(out[k]) > kNear + 60) {
                const int gone = out[k];
                std::erase_if(items, [&](const Item& t) { return t.tile == gone; });
                for (size_t i = parked.size(); i-- > 0;)
                    if (parkedIn[i] == gone) {
                        parked.erase(parked.begin() + long(i));
                        parkedIn.erase(parkedIn.begin() + long(i));
                    }
                out.erase(out.begin() + long(k));
                break;
            }
        int best = -1;
        float near = kNear;
        for (int tz = world.tileOf(mid.z - kNear); tz <= world.tileOf(mid.z + kNear); ++tz)
            for (int tx = world.tileOf(mid.x - kNear); tx <= world.tileOf(mid.x + kNear); ++tx) {
                const int tile = tz * across + tx;
                if (std::find(out.begin(), out.end(), tile) == out.end() && gap(tile) < near)
                    near = gap(tile), best = tile;
            }
        if (best >= 0) {
            out.push_back(best);
            furnish(world, best);
        }
    }
    for (Car* c : cars) {
        const float v = c->speed();
        if (v < .4f || len(c->pos - mid) > kNear + 40)
            continue;
        const V3 f = c->fwd(), r = c->right();
        for (size_t i = 0; i < items.size(); ++i) {
            Item& t = items[i];
            const V3 d = t.pos - c->pos;
            if (std::fabs(d.x) + std::fabs(d.z) > 4.6f || std::fabs(d.y) > 1.3f)
                continue;
            const V3 h = half(t.kind);
            const float x = dot(d, r), z = dot(d, f), wide = std::max(h.x, h.z);
            if (std::fabs(x) > .92f + wide || std::fabs(z) > 2.12f + wide)
                continue;
            if (dot(t.vel - c->vel, d) > 0 && t.awake) // already on its way out
                continue;
            const float m = mass(t.kind);
            hit(t, c->pos, c->vel + cross(c->om, d), c->s.mass, 1 - std::fabs(x) / (.92f + wide));
            t.pos += flat(d) * .05f;
            c->vel = c->vel * (1 - .9f * m / (c->s.mass + m));
            if (v > 7 && (t.kind == Kind::Basket || (t.kind == Kind::Crate && v > 11))) {
                const bool spilled = t.kind == Kind::Basket;
                burst(i);
                if (spilled) // an empty one flies on
                    items[i].kind = Kind::Box;
                else
                    --i;
            }
        }
        for (Mover& m : parked)
            shove(world, m, *c);
    }
    if (walker) // feet and shins
        for (Item& t : items) {
            const V3 d = t.pos - *walker, h = half(t.kind);
            const float l = std::hypot(d.x, d.z), touch = .26f + std::max(h.x, h.z), v = len(walking);
            if (l > touch || std::fabs(d.y) > 1 || l < .01f)
                continue;
            const V3 n{d.x / l, 0, d.z / l};
            t.pos += n * (touch - l);
            if (v > .5f && dot(walking, n) > 0) {
                const float light = std::min(1.f, 5 / mass(t.kind));
                t.vel = n * (v * light) + V3{0, v > 4 ? 1.4f * light : 0, 0};
                t.om = cross({0, 1, 0}, n) * (v > 3 ? v * light * 1.6f : 0);
                if (!t.awake)
                    news.push_back({t.pos, t.kind, std::min(.5f, v * light / 14)});
                t.awake = true;
                t.still = 0;
            }
        }
    for (Item& t : items)
        if (t.awake)
            fly(world, t, dt);
    for (Mover& m : parked) {
        m.calm = std::max(0.f, m.calm - dt);
        m.horn = m.calm > 0 && std::fmod(m.calm, .8f) > .4f ? .1f : 0;
        m.brake = m.horn > 0 ? 1.f : 0.f;
        const float v = len(m.vel);
        if (v < .02f && std::fabs(m.yawV) < .02f)
            continue;
        m.vel = m.vel * std::max(0.f, 1 - 6.5f * dt / std::max(.05f, v)); // locked wheels, sliding
        m.yawV *= std::exp(-dt * 3.2f);
        m.pos += m.vel * dt;
        const float a = m.yawV * dt;
        const V3 side = norm(cross(m.fwd, {0, 1, 0}));
        m.fwd = norm(m.fwd * std::cos(a) + side * std::sin(a));
        world.solids(m.pos, m.half, walls);
        for (const Solid& s : walls) { // stopped by whatever it was pushed into
            const V3 d = m.pos - s.o;
            const float x = dot(d, s.x), z = dot(d, s.z), in = s.w + (s.round ? 0 : m.half) - std::fabs(x),
                        deep = s.d + (s.round ? 0 : m.half) - std::fabs(z);
            if (in <= 0 || deep <= 0 || s.round)
                continue;
            const V3 n = in < deep ? s.x * (x < 0 ? -1.f : 1.f) : s.z * (z < 0 ? -1.f : 1.f);
            m.pos += n * std::min(in, deep);
            m.vel += n * std::max(0.f, -1.1f * dot(m.vel, n));
        }
        const float y = world.height(m.pos.x, m.pos.z);
        m.pos.y += (y - m.pos.y) * std::min(1.f, dt * 14);
    }
}
