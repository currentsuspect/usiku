#include "world/landmarks.hpp"
#include "world/world.hpp"
// What stands where. Buildings line the streets and face them; everything else follows the land it is in.
// Placement keeps a coarse grid of what is taken, so nothing stands inside anything else or on a road.
struct Scatter {
    World& w;
    uint32_t s = 77123;
    std::vector<uint8_t> taken;
    int n;
    static constexpr float kC = 4;
    explicit Scatter(World& world) : w(world), n(int(2 * World::kReach / kC)) {
        taken.assign(size_t(n) * size_t(n), 0);
    }
    float r() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s & 0xffffff) / 16777216.f;
    }
    bool cells(V3 o, V3 x, V3 z, float hw, float hd, bool mark) {
        for (float a = -hw; a <= hw + .01f; a += std::max(1.f, std::min(3.f, hw)))
            for (float b = -hd; b <= hd + .01f; b += std::max(1.f, std::min(3.f, hd))) {
                const V3 p = o + x * a + z * b;
                const int i = int((p.x + World::kReach) / kC), j = int((p.z + World::kReach) / kC);
                if (i < 0 || j < 0 || i >= n || j >= n)
                    return false;
                uint8_t& t = taken[size_t(j) * size_t(n) + size_t(i)];
                if (mark)
                    t = 1;
                else if (t)
                    return false;
            }
        return true;
    }
    bool put(ThingKind k, V3 o, float face, float hw, float hd, float h, float gap,
             bool solid = true) { // gap: least distance from any tarmac edge
        const V3 z{std::sin(face), 0, std::cos(face)}, x{z.z, 0, -z.x};
        for (float a : {-1.f, 0.f, 1.f})
            for (float b : {-1.f, 0.f, 1.f}) {
                const V3 p = o + x * (hw * a) + z * (hd * b);
                if (w.clear(p.x, p.z) < gap)
                    return false;
            }
        if (solid && !cells(o, x, z, hw, hd, false))
            return false;
        float lo = 1e9f, hi = -1e9f;
        if (hw > 2)
            for (float a : {-1.f, 1.f})
                for (float b : {-1.f, 1.f}) {
                    const V3 p = o + x * (hw * a) + z * (hd * b);
                    const float g = w.height(p.x, p.z);
                    lo = std::min(lo, g);
                    hi = std::max(hi, g);
                }
        else
            lo = hi = w.height(o.x, o.z);
        if (hi - lo > 5.5f || lo < .6f)
            return false;
        float lv = 0;
        if ((o.x > 850 || o.x < -2850) && w.river(o.x, o.z, lv) < 9 + hw)
            return false;
        o.y = hw > 2 ? hi - .05f : lo;
        if (solid)
            cells(o, x, z, hw, hd, true);
        Thing t;
        t.o = o;
        t.face = face;
        t.w = hw;
        t.d = hd;
        t.h = h;
        t.kind = k;
        t.seed = s;
        w.tiles[size_t(w.tileOf(o.z) * w.tilesAcross() + w.tileOf(o.x))].push_back(t);
        return true;
    }
    void street(const Road& R, float side) { // a row of fronts along one side
        const bool avenue = R.kind == RoadKind::Avenue;
        float at = 6;
        const float L = float(R.p.size()) * World::kStep;
        while (at < L - 6) {
            const RoadPoint& p = R.at(int(at / World::kStep));
            const V3 b = w.biome(p.p.x, p.p.z), out = norm(V3{p.right.x, 0, p.right.z}) * side;
            const float mid = std::hypot(p.p.x, p.p.z), face = std::atan2(-out.x, -out.z);
            const bool old = p.p.x > 3000;
            ThingKind k;
            float hw, hd, h;
            const float q = r();
            if (old) {
                k = q < .05f ? ThingKind::Mosque : ThingKind::Stone;
                hw = 4 + 2.5f * r();
                hd = 5 + 2 * r();
                h = 6.5f + 6 * r();
            } else if (b.x < .4f) {
                at += 20;
                continue;
            } else if (mid < 330 && q < (avenue ? .62f : .34f)) {
                k = ThingKind::Tower;
                hw = 9 + 5 * r();
                hd = 9 + 4 * r();
                h = 34 + 62 * r() * r() + 22 * smooth(300, 60, mid);
            } else if (mid < 560 && q < .10f) {
                k = ThingKind::Hotel;
                hw = 12;
                hd = 9;
                h = 26 + 16 * r();
            } else if (q > .965f && avenue) {
                k = ThingKind::Fuel;
                hw = 11;
                hd = 8;
                h = 5.6f;
            } else if (p.p.z > 420 && p.p.x < 100 && q > .55f) {
                k = q > .8f ? ThingKind::Warehouse : ThingKind::Duka;
                hw = q > .8f ? 12 : 4.2f;
                hd = q > .8f ? 10 : 4;
                h = q > .8f ? 8 : 3.6f;
            } else if (q > .72f && mid > 420) {
                k = ThingKind::Duka;
                hw = 3.6f + r();
                hd = 3.6f;
                h = 3.5f;
            } else {
                k = ThingKind::Block;
                hw = 5.5f + 5 * r();
                hd = 6 + 3 * r();
                h = 9 + 3.2f * std::floor(r() * (mid < 600 ? 6 : 4));
            }
            const float setback = old ? 1.9f : k == ThingKind::Duka ? 2.6f : k == ThingKind::Fuel ? 4 : 4.2f;
            const V3 o = p.p + out * (R.half + setback + hd) + norm(V3{p.dir.x, 0, p.dir.z}) * hw;
            const bool ok = put(k, o, face, hw, hd, h, setback - .7f);
            at += ok ? 2 * hw + (old ? .3f : .6f + 1.6f * r()) : 3;
        }
    }
    /// The landmarks come first and get the best ground: as near as possible to where they belong, facing the road.
    void marks() {
        for (size_t n = 0; n < landmarks().size(); ++n) {
            const Landmark& m = landmarks()[n];
            if (m.mark == Mark::Garage) // see garage()
                continue;
            const Spot road = w.nearest(m.x, m.z, 400);
            auto named = [&](V3 p) {
                w.tiles[size_t(w.tileOf(p.z) * w.tilesAcross() + w.tileOf(p.x))].back().seed = unsigned(n);
            };
            if (m.mark == Mark::Gate) { // stands across the road itself, where the road is straightest
                const Road& R = w.roads[size_t(road.road)];
                int best = road.i;
                for (int i = std::max(20, road.i - 60); i < std::min(int(R.p.size()) - 20, road.i + 60); ++i)
                    if (std::fabs(R.at(i).curve) < std::fabs(R.at(best).curve))
                        best = i;
                const RoadPoint& p = R.at(best);
                Thing t;
                t.o = p.p;
                t.face = std::atan2(p.dir.x, p.dir.z);
                t.w = R.half + 3.2f;
                t.d = m.d;
                t.h = m.h;
                t.kind = ThingKind::Landmark;
                const V3 z{std::sin(t.face), 0, std::cos(t.face)}, x{z.z, 0, -z.x};
                for (float s : {-1.f, 1.f})
                    cells(t.o + x * (s * t.w), x, z, 2.4f, 2.4f, true);
                w.tiles[size_t(w.tileOf(t.o.z) * w.tilesAcross() + w.tileOf(t.o.x))].push_back(t);
                named(t.o);
                continue;
            }
            bool stands = false;
            for (float far = 0; far < 260 && !stands; far += 5)
                for (int a = 0; a < 20 && !stands; ++a) {
                    const V3 o{m.x + far * std::cos(.314159f * float(a)), 0, m.z + far * std::sin(.314159f * float(a))};
                    const Spot by = w.nearest(o.x, o.z, 90);
                    if (by.road < 0)
                        continue;
                    const V3 d = w.at(by).p - o;
                    stands = put(ThingKind::Landmark, o, std::atan2(d.x, d.z), m.w, m.d, m.h, m.away);
                    if (stands)
                        named(o);
                }
        }
    }
    /// Mama Wanjiru's garage goes in when everything else stands, and takes the place of whatever was there: one throw
    /// of the dice more or less here would move every house and tree in the country.
    void garage() {
        for (size_t n = 0; n < landmarks().size(); ++n) {
            const Landmark& m = landmarks()[n];
            if (m.mark != Mark::Garage)
                continue;
            const uint32_t dice = s;
            taken.assign(taken.size(), 0);
            for (float far = 0; far < 60 && !w.bay.on; far += 5)
                for (int a = 0; a < 20 && !w.bay.on; ++a) {
                    const V3 o{m.x + far * std::cos(.314159f * float(a)), 0, m.z + far * std::sin(.314159f * float(a))};
                    const Spot by = w.nearest(o.x, o.z, 90);
                    if (by.road < 0)
                        continue;
                    const V3 d = w.at(by).p - o;
                    if (!put(ThingKind::Landmark, o, std::atan2(d.x, d.z), m.w, m.d, m.h, m.away))
                        continue;
                    Thing& t = w.tiles[size_t(w.tileOf(o.z) * w.tilesAcross() + w.tileOf(o.x))].back();
                    t.seed = unsigned(n);
                    const V3 z{std::sin(t.face), 0, std::cos(t.face)};
                    w.bay = {t.o, {z.z, 0, -z.x}, z, true};
                }
            s = dice;
            if (!w.bay.on)
                continue;
            const Bay& b = w.bay;
            for (auto& tile : w.tiles)
                std::erase_if(tile, [&](const Thing& t) {
                    if (t.kind == ThingKind::Landmark || len(t.o - b.o) > 60)
                        return false;
                    // How far its footprint reaches along the garage's own sides; the street in front stays open too
                    const V3 z{std::sin(t.face), 0, std::cos(t.face)}, x{z.z, 0, -z.x};
                    const float r = std::fabs(dot(x, b.x)) * t.w + std::fabs(dot(z, b.x)) * t.d,
                                d = std::fabs(dot(x, b.z)) * t.w + std::fabs(dot(z, b.z)) * t.d;
                    const float a = b.ahead(t.o);
                    return std::fabs(b.right(t.o)) < m.w + r && a > -m.d - d && a < m.d + 4 + d;
                });
        }
    }
    void run() {
        marks();
        for (auto& R : w.roads)
            if (R.kind == RoadKind::Avenue) {
                street(R, 1);
                street(R, -1);
            }
        for (auto& R : w.roads)
            if (R.kind == RoadKind::Street) {
                street(R, 1);
                street(R, -1);
            }
        // Villages on the open roads: a run of shops, a fuel stop, houses behind
        for (auto& R : w.roads) {
            if (R.kind != RoadKind::Rural && R.kind != RoadKind::Highway)
                continue;
            const int m = int(R.p.size());
            for (int c = 170 + int(120 * r()); c < m - 90; c += 480 + int(420 * r())) {
                const RoadPoint& q = R.at(c);
                const V3 b = w.biome(q.p.x, q.p.z);
                if (b.x > .2f || std::fabs(q.curve) > 1 / 120.f || q.p.y > 330)
                    continue;
                const int half = 34 + int(40 * r());
                for (int i = c - half; i <= c + half; ++i)
                    if (i >= 0 && i < m)
                        R.town[size_t(i)] = std::max(R.town[size_t(i)],
                                                     smooth(float(half), float(half) * .72f, float(std::abs(i - c))));
                for (float sd : {-1.f, 1.f})
                    for (int i = c - half + 4; i < c + half - 4;) {
                        const RoadPoint& p = R.at(i);
                        const V3 out = norm(V3{p.right.x, 0, p.right.z}) * sd;
                        const float face = std::atan2(-out.x, -out.z), hw = 3 + 1.6f * r();
                        const bool fuel = r() < .04f;
                        const float fw = fuel ? 10 : hw, fd = fuel ? 7 : 3.4f;
                        put(fuel ? ThingKind::Fuel : ThingKind::Duka, p.p + out * (R.half + 5.2f + fd), face, fw, fd,
                            fuel ? 5.6f : 3.4f, 4.2f);
                        if (r() < .55f)
                            put(b.y > .5f ? ThingKind::Hut : ThingKind::House, p.p + out * (R.half + 24 + 16 * r()),
                                face + .5f * (r() - .5f), 4 + r(), 4, 3.6f, 12);
                        i += int(fw + .8f + (r() < .25f ? 4 : 0)) + 1;
                    }
            }
        }
        // Lamps and poles, and steel where the land falls away or the road turns hard
        for (auto& R : w.roads) {
            const int m = int(R.p.size());
            const bool town = R.kind == RoadKind::Avenue || R.kind == RoadKind::Street;
            const int every = town ? 17 : 24;
            for (int i = 8; i < m - 4; i += every) {
                const RoadPoint& p = R.at(i);
                const V3 rt = norm(V3{p.right.x, 0, p.right.z});
                const float sd = town ? ((i / every) & 1 ? 1.f : -1.f) : 1.f, face = std::atan2(-rt.x * sd, -rt.z * sd);
                if (R.kind == RoadKind::Track)
                    continue;
                const bool lit = town || R.town[size_t(i)] > .3f;
                if (!lit && w.biome(p.p.x, p.p.z).y > .5f)
                    continue;
                const bool stands =
                    put(lit ? ThingKind::Lamp : ThingKind::Pole, p.p + rt * (sd * (R.half + (town ? 1.1f : 3.6f))),
                        face, .2f, .2f, 7.5f, town ? .6f : 2.6f, false);
                if (stands && !lit)
                    R.poles.push_back(i);
            }
            if (town || R.kind == RoadKind::Track)
                continue;
            for (int i = 0; i < m; ++i) {
                const RoadPoint& p = R.at(i);
                const V3 rt = norm(V3{p.right.x, 0, p.right.z});
                if (R.town[size_t(i)] > .05f)
                    continue;
                for (int e : {0, 1}) {
                    const float sd = e ? 1.f : -1.f;
                    float fall = 0; // how far down it goes, over as much ground as a car out of hand would cover
                    for (float out : {9.f, 24.f, 42.f}) {
                        const V3 a = p.p + rt * (sd * (R.half + out));
                        fall = std::max(fall, p.p.y - w.land(a.x, a.z));
                    }
                    const bool wide = p.curve * sd < -1 / 160.f; // the outside of a bend, where people run out of road
                    if (R.bridge[size_t(i)] || fall > (wide ? 1.8f : 3.6f))
                        R.rail[size_t(i)] |= uint8_t(1 << e);
                }
            }
            for (int bit : {1, 2}) {
                auto old = R.rail;
                for (int i = 0; i < m; ++i) {
                    bool any = false;
                    for (int k = -5; k <= 5; ++k)
                        any |= (old[size_t(std::clamp(i + k, 0, m - 1))] & bit) != 0;
                    if (any)
                        R.rail[size_t(i)] |= uint8_t(bit);
                }
            }
        }
        for (auto& j : w.junctions)
            for (auto& [k, i] : j.on) {
                Road& R = w.roads[size_t(k)];
                for (int q = -12; q <= 12; ++q)
                    if (i + q >= 0 && i + q < int(R.p.size()))
                        R.rail[size_t(i + q)] = 0;
            }
        for (auto& R : w.roads)
            if (R.kind == RoadKind::Avenue || R.kind == RoadKind::Highway)
                for (int i = 120; i < int(R.p.size()) - 40; i += R.kind == RoadKind::Avenue ? 150 : 420) {
                    const RoadPoint& p = R.at(i);
                    const V3 rt = norm(V3{p.right.x, 0, p.right.z});
                    put(ThingKind::Billboard, p.p + rt * (-(R.half + 7.f)), std::atan2(-p.dir.x, -p.dir.z), 4.5f, .5f,
                        9, 1.5f);
                }
        // The wild: trees by land, denser near the roads where they are seen
        for (int j = 0; j < int(2 * World::kReach / 19); ++j)
            for (int i = 0; i < int(2 * World::kReach / 19); ++i) {
                const float x = -World::kReach + 19 * (float(i) + r()), z = -World::kReach + 19 * (float(j) + r()),
                            c = w.clear(x, z), y = w.land(x, z), q = r();
                if (y < 1 || c < 3)
                    continue;
                const V3 b = w.biome(x, z);
                const float near = c < 39 ? 1.f : .34f, groves = vnoise(x / 160 + 60, z / 160);
                if (b.x > .5f) {
                    if (q < .10f)
                        put(q < .05f ? ThingKind::Palm : ThingKind::Acacia, {x, 0, z}, r() * 6.28f, .6f, .6f,
                            6 + 3 * r(), 1.2f);
                    continue;
                }
                const float f = r() * 6.2832f;
                if (b.y > .5f) {
                    const float salt = std::hypot((x + 4700) * .85f, z - 1500);
                    if (salt < 1000)
                        continue;
                    if (q < .035f * near)
                        put(ThingKind::Baobab, {x, 0, z}, f, 1.7f, 1.7f, 11 + 6 * r(), 5);
                    else if (q < .12f * near)
                        put(ThingKind::Cactus, {x, 0, z}, f, .5f, .5f, 4 + 3 * r(), 3);
                    else if (q < .22f * near)
                        put(ThingKind::Rock, {x, 0, z}, f, 1 + 2.4f * r() * r(), 1, 1, 4);
                    else if (q < .34f * near)
                        put(ThingKind::Bush, {x, 0, z}, f, .7f, .7f, 1, 2.6f, false);
                } else if (x > 3200 && y < 40) {
                    if (q < .42f * near)
                        put(ThingKind::Palm, {x, 0, z}, f, .4f, .4f, 8 + 5 * r(), 2.5f);
                    else if (q < .55f * near)
                        put(ThingKind::Bush, {x, 0, z}, f, .7f, .7f, 1, 2.6f, false);
                } else if (y > 330) {
                    if (q < .10f * near)
                        put(ThingKind::Rock, {x, 0, z}, f, 1 + 3 * r() * r(), 1, 1, 4);
                } else if (b.z > .5f) {
                    const bool wood = w.forest(x, z) > .4f; // the forest is planted by itself: see woods()
                    if (q < .10f * near * (1 + 3 * smooth(.55f, .7f, groves))) {
                        const float h = 7 + 6 * r();
                        if (!wood)
                            put(ThingKind::Acacia, {x, 0, z}, f, .6f, .6f, h, 3.4f);
                    } else if (q > .985f && c > 14 && !wood)
                        put(ThingKind::House, {x, 0, z}, f, 4.2f, 4, 3.6f, 12);
                    else if (q > .955f && !wood)
                        put(ThingKind::Banana, {x, 0, z}, f, .5f, .5f, 3.4f, 3);
                } else {
                    if (q < .16f * near * (.4f + 2.2f * smooth(.45f, .7f, groves)))
                        put(ThingKind::Acacia, {x, 0, z}, f, .6f, .6f, 5 + 5 * r(), 3.4f);
                    else if (q > .96f)
                        put(ThingKind::Rock, {x, 0, z}, f, .8f + 2 * r() * r(), 1, 1, 4);
                    else if (q > .80f)
                        put(ThingKind::Bush, {x, 0, z}, f, .7f, .7f, 1, 2.6f, false);
                    else if (q > .792f && c > 14)
                        put(ThingKind::Hut, {x, 0, z}, f, 3, 3, 3.4f, 12);
                }
            }
        for (int i = 0; i < 46; ++i) {
            const float z = 300 + 1900 * r(), x = 4560 + 420 * r();
            if (w.land(x, z) > -1.2f)
                continue;
            Thing t;
            t.o = {x, 0, z};
            t.face = r() * 6.28f;
            t.w = 1.6f;
            t.d = 5;
            t.h = 9;
            t.kind = ThingKind::Dhow;
            t.seed = s;
            w.tiles[size_t(w.tileOf(z) * w.tilesAcross() + w.tileOf(x))].push_back(t);
        }
        yards();
        woods();
        garage();
    }
    /// The mountain forest. Thick where it is seen from a road, thinner where only its outline shows, and the ground
    /// between the trunks is never bare.
    void woods() {
        constexpr float kEach = 8.5f;
        const int from = int((-3300 + World::kReach) / kEach), to = int((3400 + World::kReach) / kEach);
        for (int j = 0; j < int((World::kReach - 1300) / kEach); ++j)
            for (int i = from; i < to; ++i) {
                const float x = -World::kReach + kEach * (float(i) + r()),
                            z = -World::kReach + kEach * (float(j) + r()), q = r();
                if (w.forest(x, z) < .35f + .4f * r())
                    continue;
                const float c = w.clear(x, z), much = c < 34 ? 1.f : c < 80 ? .5f : .22f;
                if (c < 2.6f || w.land(x, z) > 330)
                    continue;
                const float f = r() * 6.2832f;
                if (q < .36f * much)
                    put(ThingKind::Cedar, {x, 0, z}, f, .42f + .45f * r() * r(), .5f, 14 + 13 * r(), 5.6f);
                else if (q < .72f * much && c < 45)
                    put(ThingKind::Fern, {x, 0, z}, f, .7f, .7f, .8f + .9f * r(), 3.4f, false);
                else if (q > .975f && c < 60)
                    put(ThingKind::Rock, {x, 0, z}, f, .7f + 1.3f * r(), 1, 1, 6);
            }
    }
    /// The middle of every block: what people do and keep behind the shops. Tin fences make alleys of it, with gaps
    /// wide enough for a car, so there is always a way through.
    void yards() {
        constexpr float kStep = 11.5f;
        const int reach = int(5000 / kStep);
        auto inTown = [&](float x, float z) { return w.biome(x, z).x > .5f || std::hypot(x - 3900, z - 920) < 420; };
        auto square = [&](float x, float z) { // the way the nearest street runs
            const Spot s = w.nearest(x, z, 110);
            const V3 d = s.road < 0 ? V3{0, 0, 1} : w.at(s).dir;
            return std::atan2(d.x, d.z);
        };
        for (int j = -reach; j <= reach; j += 11) // a place to play in some of the bigger ones
            for (int i = -reach; i <= reach; i += 11) {
                const float x = kStep * float(i) + 30 * (r() - .5f), z = kStep * float(j) + 30 * (r() - .5f);
                if (inTown(x, z) && w.clear(x, z) > 26 && r() < .55f)
                    put(ThingKind::Pitch, {x, 0, z}, square(x, z), 8, 12, .1f, 15);
            }
        for (int j = -reach; j <= reach; ++j)
            for (int i = -reach; i <= reach; ++i) {
                const float x = kStep * (float(i) + .7f * r()), z = kStep * (float(j) + .7f * r());
                if (!inTown(x, z) || w.clear(x, z) < 13)
                    continue;
                const float q = r(), face = square(x, z) + (r() < .5f ? 0.f : 1.5708f) + .10f * (r() - .5f);
                const bool old = x > 3000, sheds = x < -250 && z > 200;
                const V3 at{x, 0, z};
                if (q < (sheds ? .30f : old ? .05f : .10f))
                    put(ThingKind::Shed, at, face, 1.8f + 1.4f * r(), 1.6f + r(), 2.3f + .5f * r(), 11);
                else if (q < .42f && !old)
                    put(ThingKind::Container, at, face, 3.05f, 1.25f, 2.6f, 11);
                else if (q < .54f)
                    put(ThingKind::Laundry, at, face, 3.2f, .4f, 2.2f, 11);
                else if (q < .60f)
                    put(ThingKind::Tank, at, face, 1.1f, 1.1f, 6.2f, 11);
                else if (q < .72f)
                    put(ThingKind::Mango, at, face, 1.6f, 1.6f, 5 + 2.5f * r(), 12);
                else if (q < (old ? .76f : .90f)) { // a run of tin fence, panel by panel
                    const V3 along{std::cos(face), 0, -std::sin(face)};
                    for (int k = 0, n = 2 + int(3 * r()); k < n; ++k)
                        if (!put(ThingKind::Fence, at + along * (4.0f * float(k)), face, 2, .07f, 2.1f, 11))
                            break;
                }
            }
    }
};
void World::scatter() {
    tiles.assign(size_t(tilesAcross()) * size_t(tilesAcross()), {});
    Scatter(*this).run();
    tileRoads.assign(tiles.size(), {});
    for (size_t k = 0; k < roads.size(); ++k) {
        const int m = int(roads[k].p.size());
        for (int i = 0; i < m; i += 24) {
            const V3 p = roads[k].at(std::min(i + 12, m - 1)).p;
            tileRoads[size_t(tileOf(p.z) * tilesAcross() + tileOf(p.x))].push_back({int(k), i});
        }
    }
}
