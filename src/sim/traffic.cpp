#include "sim/traffic.hpp"
namespace {
constexpr float kStep = World::kStep, kPlan = 70, kForget = 440;
float laneOf(const Road& r, Ride ride) { // metres from the middle to where this kind of vehicle drives
    if (ride == Ride::Boda || ride == Ride::TukTuk)
        return r.half - (ride == Ride::Boda ? .9f : 1.5f);
    return r.kind == RoadKind::Avenue ? 4.9f : r.half * .5f;
}
bool runsNorthSouth(V3 d) {
    return std::fabs(d.z) > std::fabs(d.x);
}
} // namespace
float Traffic::random() {
    seed = seed * 1664525u + 1013904223u;
    return float((seed >> 8) & 0xffff) / 65535.f;
}
bool Traffic::green(int junction, bool northSouth) const {
    const float t = std::fmod(clock + float(junction) * 5.3f, 26.f);
    return northSouth ? t < 10 : t >= 13 && t < 23; // three seconds of red for everyone in between
}
/// Adds road to the end of the line, choosing a way at each junction. False when the road ends.
bool Traffic::plan(const World& world, Mover& m) {
    while (float(m.line.size()) * kStep < m.along + kPlan) {
        const Road& r = world.roads[size_t(m.road)];
        const int n = int(r.p.size());
        const float lane = laneOf(r, m.ride);
        auto place = [&](const Road& road, int i, int dir, float side) {
            const RoadPoint& q = road.at(i);
            return q.p - q.right * (float(dir) * side); // left of the middle, as they travel
        };
        int jAt = 0;
        const int j = world.junctionAhead(m.road, m.i, m.dir, jAt);
        const int room = j < 0 ? 1 << 20 : int(world.junctions[size_t(j)].r / kStep) + 2;
        const int stop = j < 0 ? (m.dir > 0 ? n - 2 : 1) : jAt - m.dir * room;
        while (float(m.line.size()) * kStep < m.along + kPlan && (stop - m.i) * m.dir > 0) {
            m.line.push_back({place(r, m.i, m.dir, lane)});
            m.i += m.dir;
        }
        if ((stop - m.i) * m.dir > 0)
            continue;
        if (j < 0)
            return false;
        struct Way {
            int road, i, dir;
            float weight;
        } ways[12];
        int count = 0;
        float total = 0;
        const V3 in = r.at(m.i).dir * float(m.dir);
        for (auto& [k, i] : world.junctions[size_t(j)].on)
            for (int d : {-1, 1}) {
                const Road& to = world.roads[size_t(k)];
                const int start = i + d * room, left = d > 0 ? int(to.p.size()) - 1 - start : start;
                if ((k == m.road && d != m.dir) || (left < 12 && !to.loop) || to.kind == RoadKind::Track || count == 12)
                    continue;
                const float straight = dot(to.at(start).dir * float(d), in);
                if (straight < -.75f)
                    continue;
                const float weight = straight > .8f ? 3.f : 1.f;
                ways[count++] = {k, start, d, weight};
                total += weight;
            }
        if (!count)
            return false;
        float pick = random() * total;
        int w = 0;
        while (w + 1 < count && pick > ways[w].weight)
            pick -= ways[w++].weight;
        const Way& way = ways[w];
        const Road& to = world.roads[size_t(way.road)];
        const V3 a = m.line.empty() ? place(r, m.i, m.dir, lane) : m.line.back().p,
                 b = place(to, way.i, way.dir, laneOf(to, m.ride)), da = in, db = to.at(way.i).dir * float(way.dir);
        const float gap = len(b - a), pull = gap * .42f, off = dot(db, cross(da, {0, 1, 0}));
        const int steps = std::max(2, int(gap / kStep + .5f));
        for (int k = 1; k <= steps; ++k) { // a smooth curve that leaves and arrives in the right direction
            const float t = float(k) / float(steps), u = 1 - t;
            const V3 p = a * (u * u * u) + (a + da * pull) * (3 * u * u * t) + (b - db * pull) * (3 * u * t * t) +
                         b * (t * t * t);
            m.line.push_back({p, k == 1 ? j : -1, k == steps ? j : -1, off > .5f ? 1 : off < -.5f ? -1 : 0});
        }
        m.road = way.road;
        m.i = way.i + way.dir;
        m.dir = way.dir;
    }
    return true;
}
void Traffic::spawn(const World& world, V3 player, V3 ahead) {
    const float turn = random() * 6.2832f, away = 170 + 200 * random();
    const V3 at = player + V3{std::cos(turn) * away, 0, std::sin(turn) * away};
    const Spot s = world.nearest(at.x, at.z, 60);
    if (s.road < 0 || world.roads[size_t(s.road)].kind == RoadKind::Track)
        return;
    const Road& r = world.roads[size_t(s.road)];
    const V3 where = r.at(s.i).p, to = where - player;
    const float far = len(to);
    if (far < 150 || (far < 260 && dot(norm(to), ahead) > .5f))
        return; // never appear in front of the player's eyes
    int jAt = 0;
    for (int d : {-1, 1})
        if (const int j = world.junctionAhead(s.road, s.i, d, jAt); j >= 0 && std::abs(jAt - s.i) < 14)
            return;
    for (const Mover& o : all)
        if (len(o.pos - where) < 16)
            return;
    Mover m;
    const bool city = world.biome(where.x, where.z).x > .5f;
    const float k = random();
    m.ride = city ? (k < .30f   ? Ride::Matatu
                     : k < .52f ? Ride::Boda
                     : k < .60f ? Ride::Lorry
                     : k < .74f ? Ride::TukTuk
                                : Ride::Saloon)
                  : (k < .34f   ? Ride::Matatu
                     : k < .50f ? Ride::Boda
                     : k < .74f ? Ride::Lorry
                                : Ride::Saloon);
    m.look = int(random() * 8);
    switch (m.ride) {
    case Ride::Matatu:
        m.half = .9f, m.longHalf = 2.4f, m.mass = 1900, m.cruise = 17;
        break;
    case Ride::Boda:
        m.half = .35f, m.longHalf = 1, m.mass = 220, m.cruise = 13;
        break;
    case Ride::Lorry:
        m.half = 1.15f, m.longHalf = 3.6f, m.mass = 7000, m.cruise = 13;
        break;
    case Ride::TukTuk:
        m.half = .65f, m.longHalf = 1.35f, m.mass = 420, m.cruise = 10;
        break;
    case Ride::Saloon:
        m.half = .86f, m.longHalf = 2.15f, m.mass = 1250, m.cruise = 17;
        break;
    }
    m.cruise += 3 * random();
    if (r.kind == RoadKind::Highway && m.ride != Ride::TukTuk)
        m.cruise *= 1.25f;
    m.road = s.road;
    m.i = s.i;
    m.dir = random() < .5f ? 1 : -1;
    m.v = m.cruise * .7f;
    if (!plan(world, m) && m.line.size() < 10)
        return;
    m.pos = m.line[0].p;
    m.fwd = norm(m.line[1].p - m.line[0].p);
    all.push_back(m);
}
/// How fast this one wants to go right now, given everything ahead of it.
float Traffic::wanted(const World& world, Mover& m, size_t self, const std::vector<Car*>& cars) {
    float want = m.cruise;
    const int here = int(m.along / kStep), last = int(m.line.size()) - 1;
    auto brakeFor = [&](float distance, float speed) { // comfortable speed now, to be at `speed` after `distance`
        want = std::min(want, std::sqrt(speed * speed + 2 * 2.6f * std::max(0.f, distance)));
    };
    for (int k = here; k < std::min(last - 3, here + 26); k += 3) {
        const V3 a = norm(m.line[size_t(k + 1)].p - m.line[size_t(k)].p),
                 b = norm(m.line[size_t(k + 3)].p - m.line[size_t(k + 2)].p);
        const float bend = std::fabs(cross(a, b).y) / (2 * kStep);
        if (bend > .008f)
            brakeFor(float(k - here) * kStep, std::sqrt(3.2f / bend));
    }
    if (last - here < 20)
        brakeFor(float(last - here - 2) * kStep, 0);
    const Road& r = world.roads[size_t(m.road)];
    if (r.town[size_t(std::clamp(m.i, 0, int(r.town.size()) - 1))] > .3f)
        want = std::min(want, 10.f);
    // Junctions: a light, or first come first served
    for (int k = here; k <= std::min(last, here + 28); ++k) {
        const int j = m.line[size_t(k)].gate;
        if (j < 0)
            continue;
        const float gap = float(k) * kStep - m.along - m.longHalf - 1;
        const V3 d = norm(m.line[size_t(std::max(0, k - 1))].p - m.line[size_t(std::max(0, k - 3))].p);
        const bool ns = runsNorthSouth(d);
        const int axis = ns ? 1 : 0;
        if (gap < -2)
            break;
        Hold& h = holds[size_t(j)];
        const bool free = h.until < clock || h.axis == axis, light = !world.junctions[size_t(j)].lights || green(j, ns);
        if ((free && light && gap < 14) || m.waited > 22) {
            h.axis = axis;
            h.until = clock + 2.2f;
        } else if (!free || !light)
            brakeFor(gap, 0);
        break;
    }
    // Whoever is in front
    const V3 side = norm(cross(m.fwd, {0, 1, 0}));
    auto follow = [&](V3 pos, V3 vel, float half, float longHalf, bool player) {
        const V3 d = pos - m.pos;
        const float ahead = dot(d, m.fwd);
        if (ahead < 0 || ahead > 46 || std::fabs(d.y) > 4)
            return;
        float miss = std::fabs(dot(d, side)); // from the line it will really drive, not a straight one
        if (const int q = here + int(ahead / kStep); q + 1 <= last) {
            const V3 at = m.line[size_t(q)].p, dir = norm(m.line[size_t(q + 1)].p - at);
            miss = std::fabs(dot(pos - at, norm(cross(dir, {0, 1, 0}))));
        }
        const float gap = ahead - longHalf - m.longHalf, theirs = dot(vel, m.fwd);
        if (miss > m.half + half + .35f || (theirs < -2 && !player))
            return;
        brakeFor(gap - 2.2f - m.v * .5f, std::max(0.f, theirs));
        if (player && m.calm <= 0 && ((theirs < -12 && gap < 40) || (m.v - theirs > 6 && gap < 12 + m.v))) {
            m.horn = m.ride == Ride::Boda ? .28f : .6f;
            m.calm = 9;
        }
    };
    for (size_t k = 0; k < all.size(); ++k)
        if (k != self)
            follow(all[k].pos, all[k].vel, all[k].half, all[k].longHalf, false);
    for (const Car* c : cars)
        follow(c->pos, c->vel, .92f, 2.1f, c == cars[0]);
    if (afoot)
        follow(*afoot, {}, .45f, .5f, true);
    return want;
}
void Traffic::move(Mover& m, float dt) {
    m.offV += (-m.off * 5 - m.offV * 2.6f) * dt; // a knock throws them off line; they gather it up again
    m.off += m.offV * dt;
    m.yawV += (-m.yaw * 12 - m.yawV * 3) * dt;
    m.yaw += m.yawV * dt;
    m.along += m.v * dt;
    m.turn += m.v / .33f * dt;
    const int i = std::min(int(m.along / kStep), int(m.line.size()) - 3);
    const float f = std::min(1.f, m.along / kStep - float(i));
    const V3 a = m.line[size_t(i)].p, b = m.line[size_t(i + 1)].p, c = m.line[size_t(i + 2)].p;
    const V3 d = norm(mix(norm(b - a), norm(c - b), f)), right = norm(cross(d, {0, 1, 0})), was = m.pos;
    m.pos = mix(a, b, f) + right * m.off;
    m.up = norm(cross(right, d));
    m.fwd = norm(d * std::cos(m.yaw) + right * -std::sin(m.yaw));
    m.vel = len(m.pos - was) < 3 ? (m.pos - was) * (1 / dt) : V3{};
    if (i > 40) { // forget the road already driven
        m.line.erase(m.line.begin(), m.line.begin() + 30);
        m.along -= 30 * kStep;
    }
}
/// Two wheels lie into a bend as far as the bend asks; four lean out of it on their springs, tall ones the most. Every
/// nose goes down for the brakes, and comes up past level once it has stopped.
void Traffic::sit(Mover& m, V3 was, float pull, float dt) {
    const float yaw = cross(was, m.fwd).y / dt, // + turning left
        aside = std::clamp(m.v * yaw, -6.f, 6.f);
    const bool boda = m.ride == Ride::Boda;
    const float soft = m.ride == Ride::Lorry    ? .014f
                       : m.ride == Ride::Saloon ? .010f
                                                : .017f,
                lean = boda ? -std::atan(aside / 9.8f) : aside * soft, dip = -pull * (boda ? .012f : soft * .55f),
                stiff = boda                    ? 60.f
                        : m.ride == Ride::Lorry ? 26.f
                                                : 48.f,
                damp = boda ? 14.f : 5.5f;
    m.leanV += ((lean - m.lean) * stiff - m.leanV * damp) * dt;
    m.lean += m.leanV * dt;
    m.dipV += ((dip - m.dip) * stiff - m.dipV * damp) * dt;
    m.dip += m.dipV * dt;
    // They say which way they are going from thirty metres before it until they are round. Half the bodas do not bother
    m.blink = 0;
    const size_t here = size_t(m.along / kStep);
    for (size_t k = here; k < std::min(m.line.size(), here + 15) && !m.blink && !(boda && (m.look & 1)); ++k)
        m.blink = m.line[k].turn;
}
/// Contact with a real car, as two boxes seen from above.
void Traffic::meet(Mover& m, Car& c) {
    const V3 gap = c.pos - m.pos;
    if (std::fabs(gap.x) + std::fabs(gap.z) > 9 || std::fabs(gap.y) > 3)
        return;
    const V3 side = norm(cross(m.fwd, m.up));
    const float co = std::fabs(dot(c.fwd(), m.fwd)), si = std::sqrt(std::max(0.f, 1 - co * co));
    const float x = dot(gap, side), z = dot(gap, m.fwd);
    const float px = m.half + .92f * co + 2.1f * si - std::fabs(x),
                pz = m.longHalf + 2.1f * co + .92f * si - std::fabs(z);
    if (px <= 0 || pz <= 0)
        return;
    const bool flank = px < pz * .8f;
    const V3 n = flank ? side * (x < 0 ? -1.f : 1.f) : m.fwd * (z < 0 ? -1.f : 1.f);
    c.pos += n * (std::min(px, pz) * .35f);
    const float vn = dot(c.vel - m.vel, n);
    if (vn >= 0)
        return;
    const float j = -1.18f * vn / (1 / c.s.mass + 1 / m.mass);
    c.vel += n * (j / c.s.mass);
    const V3 kick = n * (-j / m.mass);
    const float arm = std::clamp(flank ? -z : x, -2.f, 2.f);
    c.om += c.up() * std::clamp(j * arm / c.s.iy * (flank ? .25f : -.25f) * (x < 0 ? -1.f : 1.f), -2.2f, 2.2f);
    m.offV += dot(kick, side);
    m.v = std::clamp(m.v + dot(kick, m.fwd), 0.f, 45.f);
    m.yawV += std::clamp(arm * j / m.mass * .5f, -4.f, 4.f);
    const float hard = std::min(1.f, -vn / 11);
    c.crash = std::max(c.crash, hard);
    c.crashAt = c.pos - n * .95f;
    if (hard > .04f)
        c.struck(-vn, Stuff::Panel, c.crashAt);
    if (m.calm < 6) {
        m.horn = .7f;
        m.calm = 9;
    }
}
void Traffic::step(const World& world, std::vector<Car*>& cars, float dt, const V3* walker) {
    afoot = walker;
    holds.resize(world.junctions.size());
    clock += dt;
    hit = std::max(0.f, hit - dt * 5);
    const Car& player = *cars[0];
    spawnWait -= dt;
    const V3 middle = walker ? *walker : player.pos, land = world.biome(middle.x, middle.z);
    const size_t most = size_t(density * (land.x > .4f ? 30 : land.y > .5f ? 6 : 13));
    if (spawnWait <= 0 && all.size() < most) {
        spawnWait = .05f;
        spawn(world, middle, player.fwd());
    }
    for (size_t i = 0; i < all.size(); ++i) {
        Mover& m = all[i];
        const bool more = plan(world, m);
        if (len(m.pos - middle) > kForget || (!more && m.along > float(m.line.size() - 6) * kStep) || m.waited > 40) {
            all[i] = all.back();
            all.pop_back();
            --i;
            continue;
        }
        const float want = wanted(world, m, i, cars);
        const float a = std::clamp((want - m.v) * 1.8f, -8.f, m.ride == Ride::Lorry ? 1.1f : 2.2f);
        m.brake = a < -.8f || m.v < .3f ? 1 : std::max(0.f, m.brake - dt * 4);
        const V3 faced = m.fwd;
        const float went = m.v;
        m.v = std::max(0.f, m.v + a * dt);
        m.waited = m.v < .5f ? m.waited + dt : 0;
        m.horn = std::max(0.f, m.horn - dt);
        m.calm -= dt;
        move(m, dt);
        sit(m, faced, (m.v - went) / dt, dt);
        for (Car* c : cars)
            meet(m, *c);
    }
    hit = std::max(hit, player.crash);
    hitAt = player.crashAt;
}
V3 Traffic::air(const Car& car, float dt) const {
    V3 push;
    for (const Mover& m : all) {
        const V3 d = m.pos - car.pos;
        const float ahead = dot(d, car.fwd()), by = dot(m.vel - car.vel, car.fwd()), aside = dot(d, car.right()),
                    gap = std::fabs(aside) - m.half - car.s.wide;
        if (ahead > 0 || ahead - by * dt <= 0 || gap > 4 || gap < 0)
            continue;
        const float big = m.ride == Ride::Lorry    ? 1.f
                          : m.ride == Ride::Matatu ? .55f
                          : m.ride == Ride::Saloon ? .25f
                                                   : 0;
        push += car.right() * ((aside > 0 ? -1.3f : 1.3f) * big * smooth(16, 55, -by) * (1 - gap / 4));
    }
    return push;
}
