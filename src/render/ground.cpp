#include "render/facades.hpp"
#include "render/tilemesh.hpp"
// Land, roads, kerbs, rails, grass, wires and water for one tile.
namespace {
constexpr float kKerb = .15f, kWalk = 6.2f; // the pavement starts and ends this far past the tarmac
const V3 kSteel{.40f, .38f, .38f}, kWood{.085f, .060f, .045f};
float corner(int t) {
    return float(t) * World::kTile - World::kReach;
}
V3 flat(V3 v) {
    return norm(V3{v.x, 0, v.z});
}
struct Dice {
    uint32_t s;
    explicit Dice(unsigned seed) : s(seed * 2654435761u | 1) {}
    float operator()() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s & 0xffffff) / 16777216.f;
    }
};
/// One stretch of one road, 48 m or less.
struct Stretch {
    Site& site;
    const Road& road;
    int index, from, to; // samples
    bool street() const { return road.isStreet(); }
    V3 on(int i, float x, float lift) const { // a point beside sample i, standing on whatever is there
        const RoadPoint& q = road.at(i);
        const V3 r = flat(q.right);
        V3 p{q.p.x + r.x * x, 0, q.p.z + r.z * x};
        p.y = site.world.height(p.x, p.z) + lift;
        return p;
    }
    /// 1 on open road, 0 where another road meets this one: that is where painted lines stop.
    float paint(int i) const {
        float k = 1;
        for (auto& [at, j] : site.world.junctionsOn(index))
            k = std::min(k, smooth(site.world.junctions[size_t(j)].r + 1, site.world.junctions[size_t(j)].r + 4,
                                   float(std::abs(at - i)) * World::kStep));
        return k;
    }
};
void tarmac(const Stretch& s) {
    const Site& site = s.site;
    const float h = s.road.half + (s.street() ? kKerb : 1.2f), lift = site.full() ? .03f : .16f;
    const int step = site.full() ? 1 : 4, across = site.full() ? 6 : 2;
    const float type = s.road.kind == RoadKind::Track ? 0.f : s.road.kind == RoadKind::Avenue ? 2.f : 1.f;
    Shape& out = site.out.main;
    Builder b{out};
    const unsigned v = unsigned(out.v.size());
    unsigned rows = 0;
    for (int i = s.from;; i = std::min(i + step, s.to)) {
        const RoadPoint& q = s.road.at(i);
        const float mark = s.paint(i);
        for (int k = 0; k <= across; ++k) {
            const float x = mix(-h, h, float(k) / float(across));
            b.corner(s.on(i, x, lift), norm(cross(q.right, q.dir)), {s.road.half / 16, mark, type}, kind::Tarmac, x,
                     float(i - s.from) * World::kStep + float(s.from % 9) * 2);
        }
        ++rows;
        if (i == s.to)
            break;
    }
    for (unsigned r = 0; r + 1 < rows; ++r)
        for (unsigned k = 0; k < unsigned(across); ++k) {
            const unsigned a = v + r * unsigned(across + 1) + k, c = a + unsigned(across + 1);
            b.quad(a, a + 1, c + 1, c);
        }
}
/// Kerbs and pavements in town, a grassy verge everywhere else.
void sides(const Stretch& s) {
    Site& site = s.site;
    Builder b{site.out.main};
    const float h = s.road.half;
    const int step = site.full() ? 1 : 4;
    for (float sd : {-1.f, 1.f})
        for (int i = s.from; i < s.to; i += step) {
            const int j = std::min(i + step, s.to);
            auto strip = [&](float x0, float x1, float y0, float y1, V3 c, float k, bool tiles) {
                V3 a = s.on(i, sd * x0, y0), d = s.on(j, sd * x0, y0), e = s.on(j, sd * x1, y1),
                   f = s.on(i, sd * x1, y1);
                const V3 up{0, 1, 0};
                auto put = [&](V3 p) { return b.corner(p, up, c, k, tiles ? p.x / 4 : 0, tiles ? p.z / 4 : 0); };
                const unsigned v = put(a);
                put(d);
                put(e);
                put(f);
                if (sd > 0)
                    b.quad(v, v + 3, v + 2, v + 1);
                else
                    b.quad(v, v + 1, v + 2, v + 3);
            };
            if (s.street()) {
                if (!site.full())
                    continue; // from afar the paving under the town is enough
                strip(h + kKerb - .02f, h + .30f, 0, 0, V3{.30f, .28f, .26f} * ((i / 2) & 1 ? .55f : 1.f), kind::Plain,
                      false);
                strip(h + .30f, h + .52f, 0, 0, {.24f, .225f, .21f}, kind::Plain, false);
                strip(h + .52f, h + kWalk, 0, 0, {1, 1, 1}, kind::wall(face::Pavers), true);
            } else if (site.full()) {
                const V3 p = s.on(i, sd * (h + 3), 0);
                const V3 c = landColour(site.world, p.x, p.z, p.y);
                strip(h + 1.1f, h + 3.2f, -.02f, 0, c, kind::Land, false);
                strip(h + 3.2f, h + 6.4f, 0, 0, c, kind::Land, false);
                strip(h + 6.4f, h + 9.5f, 0, -.45f, c, kind::Land, false); // tucked under the land beyond
            }
        }
}
void crossings(const Stretch& s) { // zebra stripes in front of the big junctions
    if (!s.street() || !s.site.full())
        return;
    for (auto& [at, j] : s.site.world.junctionsOn(s.index)) {
        const Junction& J = s.site.world.junctions[size_t(j)];
        if (!J.lights)
            continue;
        for (int d : {-1, 1}) {
            const int i = at + d * (int(J.r / World::kStep) + 1);
            if (i < s.from || i >= s.to || i + 1 >= int(s.road.p.size()))
                continue;
            { // the light for whoever is coming, on their left, with its arm over the lane
                const V3 facing = flat(s.road.at(at).dir) * float(d), foot = s.on(i, float(d) * (s.road.half + .8f), 0);
                const V3 over = s.on(i, float(d) * s.road.half * .4f, 0) + V3{0, 5.4f, 0}, top = foot + V3{0, 5.6f, 0};
                Builder b{s.site.out.main};
                const V3 grey{.05f, .05f, .055f};
                b.tube(foot, top, .09f, .07f, grey, 6);
                b.tube(top, over + V3{0, .35f, 0}, .05f, .04f, grey, 5);
                const Frame f{over, norm(cross(V3{0, 1, 0}, facing)), {0, 1, 0}, facing};
                b.block(f, {-.20f, -.55f, -.16f}, {.20f, .55f, .10f}, {.02f, .02f, .022f});
                s.site.out.signals.push_back(
                    {over + facing * .14f, facing, j, std::fabs(facing.z) > std::fabs(facing.x)});
            }
            const int n = int(s.road.half * 2 / 1.1f);
            for (int k = 0; k < n; ++k) {
                const float x = -s.road.half + .5f + 1.1f * float(k);
                Builder{s.site.out.main}.face(s.on(i, x, .045f), s.on(i, x + .55f, .045f), s.on(i + 1, x + .55f, .045f),
                                              s.on(i + 1, x, .045f), {.42f, .40f, .37f});
            }
        }
    }
}
/// Two-wave steel with posts behind it, and arrow boards where the road turns hard.
void rails(const Stretch& s) {
    Site& site = s.site;
    Builder b{site.out.main};
    const int step = site.full() ? 1 : 4;
    const float gap = s.road.railGap();
    for (int i = s.from; i < s.to; i += step)
        for (int side : {1, 2}) {
            const int j = std::min(i + step, s.to);
            if (!(s.road.rail[size_t(i)] & side) ||
                !(s.road.rail[size_t(std::min(j, int(s.road.p.size()) - 1))] & side))
                continue;
            const float sd = side == 1 ? -1.f : 1.f;
            const V3 a = s.on(i, sd * gap, 0), c = s.on(j, sd * gap, 0), in = flat(s.road.at(i).right) * -sd;
            const float y[] = {.42f, .50f, .58f, .64f, .72f, .80f}, o[] = {0, .055f, .055f, 0, .055f, 0};
            const int bands = site.full() ? 6 : 2;
            const unsigned v = unsigned(b.s.v.size());
            for (V3 e : {a, c})
                for (int k = 0; k < bands; ++k) {
                    const int q = bands == 6 ? k : k * 5;
                    b.corner(e + in * o[q] + V3{0, y[q], 0}, norm(in + V3{0, q == 1 || q == 4 ? -.2f : .5f, 0}),
                             kSteel * (o[q] > 0 ? 1.f : .6f), kind::Gloss);
                }
            for (unsigned k = 0; k + 1 < unsigned(bands); ++k) {
                const unsigned w = v + k, z = v + k + unsigned(bands);
                b.quad(w, z, z + 1, w + 1);
                b.quad(w, w + 1, z + 1, z);
            }
            if (!site.full())
                continue;
            if (i % 2 == 0)
                b.tube(a - in * .07f - V3{0, .3f, 0}, a - in * .07f + V3{0, .78f, 0}, .05f, .05f, {.16f, .14f, .13f},
                       4);
            const RoadPoint& q = s.road.at(i);
            if (i % 6 == 0 && std::fabs(q.curve) > 1 / 110.f && q.curve * sd < 0) {
                const V3 p = s.on(i, sd * (gap + .9f), 0), toCar = flat(q.dir * -1.f + in * .35f);
                const Frame f{p, norm(cross(V3{0, 1, 0}, toCar)), {0, 1, 0}, toCar};
                b.block(f, {-.42f, .95f, -.03f}, {.42f, 1.75f, 0}, {.62f, .42f, .03f});
                const float g = side == 1 ? 1.f : -1.f;
                for (float x : {-.22f, .10f}) {
                    b.face(f(x * g - .02f, 1.05f, .012f), f(x * g + .13f, 1.05f, .012f),
                           f(x * g + .13f + .14f * g, 1.35f, .012f), f(x * g - .02f + .14f * g, 1.35f, .012f),
                           {.02f, .02f, .02f});
                    b.face(f(x * g - .02f + .14f * g, 1.35f, .012f), f(x * g + .13f + .14f * g, 1.35f, .012f),
                           f(x * g + .13f, 1.65f, .012f), f(x * g - .02f, 1.65f, .012f), {.02f, .02f, .02f});
                }
                b.tube(p - V3{0, .3f, 0}, p + V3{0, .95f, 0}, .04f, .04f, {.3f, .28f, .26f}, 5);
            }
        }
}
/// A line hanging between two points.
void wire(Builder& b, V3 a, V3 c, float sag, V3 col, int parts, float thick = .016f) {
    V3 was = a;
    const V3 up{0, thick, 0}, side = flat(cross(c - a, {0, 1, 0}));
    for (int k = 1; k <= parts; ++k) {
        const float g = float(k) / float(parts);
        V3 e = mix(a, c, g);
        e.y -= sag * 4 * g * (1 - g);
        const unsigned v = b.corner(was - up, side, col, kind::Plain);
        b.corner(e - up, side, col, kind::Plain);
        b.corner(e + up, side, col, kind::Plain);
        b.corner(was + up, side, col, kind::Plain);
        b.quad(v, v + 1, v + 2, v + 3);
        b.quad(v, v + 3, v + 2, v + 1);
        was = e;
    }
}
void smallThings(const Stretch& s, Dice& r) {
    Site& site = s.site;
    Builder b{site.out.close};
    for (size_t k = 0; k + 1 < s.road.poles.size(); ++k) {
        const int i = s.road.poles[k], j = s.road.poles[k + 1];
        if (i < s.from || i >= s.to || j - i > 30)
            continue;
        const V3 a = s.on(i, s.road.half + 3.6f, 6.9f), c = s.on(j, s.road.half + 3.6f, 6.9f),
                 side = flat(s.road.at(i).dir);
        for (float w : {-.7f, .7f})
            wire(b, a + side * w, c + side * w, 1.1f, {.012f, .010f, .012f}, 6);
    }
    if (s.street()) {
        for (int i = s.from + 5; i < s.to;
             i += 12) { // cables and strings of bulbs over the street, thick as in any old quarter
            if (s.paint(i) < 1 || r() < .35f)
                continue;
            const float x = s.road.half + 5.4f, y = 6.2f + 2.2f * r();
            const int j = i + int(6 * (r() - .5f));
            const V3 a = s.on(i, -x, y), c = s.on(std::clamp(j, s.from, s.to), x, y + r());
            wire(b, a, c, .9f, {.012f, .010f, .012f}, 6);
            wire(b, a + V3{0, .3f, 0}, c + V3{0, .5f, 0}, .7f, {.012f, .010f, .012f}, 5);
            if (r() < .6f) {
                const V3 colours[] = {{2.2f, 1.2f, .45f}, {2, .35f, .25f}, {.3f, 1.6f, 1.5f}, {1.9f, .5f, 1.6f}};
                const int tone = int(r() * 3.99f), n = 14;
                for (int k = 1; k < n; ++k) {
                    const float g = float(k) / n;
                    V3 p = mix(a, c, g);
                    p.y -= .9f * 4 * g * (1 - g) + .10f;
                    b.ball(p, {.07f, .09f, .07f}, colours[(tone + (k % 3 == 0)) % 4], 4, 2, kind::Lit);
                }
            } else if (r() < .7f) { // paper flags
                const V3 colours[] = {{.55f, .07f, .05f}, {.65f, .44f, .07f}, {.05f, .32f, .33f}, {.60f, .55f, .45f}};
                for (int k = 1; k < 18; ++k) {
                    const float g = float(k) / 18;
                    V3 p = mix(a, c, g);
                    p.y -= .9f * 4 * g * (1 - g);
                    const V3 d = norm(c - a) * .16f;
                    b.triangle(p - d, p + d, p - V3{0, .42f, 0}, colours[k % 4], .10f);
                }
            }
        }
        return;
    }
    // Blades along the verge: they are what makes speed visible
    for (int i = s.from; i < s.to; ++i) {
        const RoadPoint& q = s.road.at(i);
        if (site.world.ground(q.p.x + flat(q.right).x * (s.road.half + 6), q.p.z + flat(q.right).z * (s.road.half + 6))
                .surface == Surface::Salt)
            continue; // nothing grows on salt
        const V3 land = site.world.biome(q.p.x, q.p.z);
        const int count =
            int(24 * (1 - s.road.town[size_t(i % int(s.road.town.size()))] * .8f) * (land.y > .5f ? .14f : 1));
        for (int k = 0; k < count; ++k) {
            const float sd = r() < .5f ? -1.f : 1.f, x = sd * (s.road.half + 2 + 8 * r() * r());
            V3 o = s.on(i, x, -.03f) + flat(q.dir) * (r() * 2);
            const float H = .22f + .42f * r(), a0 = r() * 6.28f;
            const V3 col = r() < .3f + .6f * land.y ? V3{.26f, .19f, .07f} : V3{.105f, .125f, .036f};
            for (int e = 0; e < 4; ++e) {
                const float a = a0 + 1.6f * float(e);
                const V3 d{std::cos(a), 0, std::sin(a)}, w{-d.z * .035f, 0, d.x * .035f};
                const V3 foot = o + d * .05f, tip = o + d * (.12f + .22f * H) + V3{0, H * (.75f + .5f * r()), 0};
                const unsigned v = b.corner(foot - w, {0, 1, 0}, col * .35f, kind::Plain);
                b.corner(foot + w, {0, 1, 0}, col * .35f, kind::Plain);
                b.corner(tip, {0, 1, 0}, col * 1.5f, kind::Plain, .13f);
                for (unsigned c : {0u, 1u, 2u, 0u, 2u, 1u})
                    b.s.i.push_back(v + c);
            }
        }
    }
}
/// Who is out tonight: thick on the avenues and round the shops, a few walking home on the open road.
void people(const Stretch& s, Dice& r) {
    const World& w = s.site.world;
    for (int i = s.from; i < s.to; ++i) {
        const RoadPoint& q = s.road.at(i);
        const float town = s.road.town[size_t(i % int(s.road.town.size()))],
                    middle = smooth(800, 250, std::hypot(q.p.x, q.p.z));
        const float busy = s.street() ? .10f + .26f * middle : town > .4f ? .5f : .006f;
        if (r() > busy || s.road.kind == RoadKind::Track)
            continue;
        const float sd = r() < .5f ? -1.f : 1.f;
        Person p;
        p.seed = r() * 50;
        p.scale = r() < .16f ? .68f : .94f + .12f * r();
        const float k = r();
        p.pose = k < .42f ? Person::Stands : k < .90f || s.street() ? Person::Walks : Person::Sits;
        const float x = s.road.half + (s.street()                ? 1.5f + 2.2f * r()
                                       : p.pose == Person::Walks ? 2.6f + r()
                                                                 : 4.3f + r());
        const int far = std::clamp(i + (r() < .5f ? 1 : -1) * (8 + int(12 * r())), s.from, s.to);
        p.a = s.on(i, sd * x, 0);
        p.b = s.on(far, sd * x, 0);
        if (w.ground(p.a.x, p.a.z).road || w.ground(p.b.x, p.b.z).road)
            continue;
        const V3 out = flat(q.right) * -sd;
        p.face = std::atan2(-out.x, -out.z) + (r() - .5f) * 1.6f;
        s.site.out.people.push_back(p);
    }
}
} // namespace
V3 landColour(const World& world, float x, float z, float height) {
    const V3 b = world.biome(x, z);
    const float patch = vnoise(x / 60 + 8, z / 60), dry = vnoise(x / 210, z / 210 + 30);
    V3 c = mix(V3{.105f, .115f, .035f}, V3{.21f, .150f, .055f},
               smooth(.35f, .75f, dry * .7f + patch * .3f)); // savanna grass
    c = mix(c, V3{.045f, .105f, .030f}, b.z);                // tea country
    if (const float deep = world.forest(x, z); deep > 0) // moss and fallen leaves, and little light comes down to them
        c = mix(c, mix(V3{.030f, .046f, .018f}, V3{.062f, .038f, .020f}, smooth(.35f, .7f, vnoise(x / 9 + 3, z / 9))),
                deep * .92f);
    const float salt = std::hypot((x + 4700) * .85f, z - 1500);
    const V3 sand = mix(V3{.40f, .215f, .105f}, V3{.50f, .30f, .155f}, patch);
    c = mix(c, mix(V3{.56f, .50f, .47f}, sand, smooth(760, 1050, salt)), b.y);
    c = mix(c, V3{.115f, .085f, .080f}, smooth(250, 360, height) * (1 - b.y * .5f)); // bare lava high up
    if (x > 3300 && height < 5)
        c = mix(c, V3{.50f, .41f, .28f}, smooth(5, 2.2f, height)); // the beach
    return c;
}
void addLand(Site& site, int tx, int tz) {
    const World& w = site.world;
    const float x0 = corner(tx), z0 = corner(tz);
    const bool roads = !w.roadsIn(tx, tz).empty();
    const V3 land = w.biome(x0 + World::kTile / 2, z0 + World::kTile / 2);
    const bool paved = land.x > .5f || std::hypot(x0 + 70 - 3900, z0 + 70 - 900) < 430;
    const int n = site.detail == Detail::Far ? 4
                  : !site.full()             ? 14
                  : paved                    ? 20
                  : roads                    ? 40
                                             : 28; // towns are nearly flat
    const float step = World::kTile / float(n);
    Builder b{site.out.main};
    const unsigned v = unsigned(b.s.v.size());
    auto heightAt = [&](float x, float z) {
        if (site.detail == Detail::Far)
            return w.land(x, z) - (w.clear(x, z) < 12 ? .8f : 0.f);
        // The garage has a floor of its own, and these squares are too large to lie flat under it
        const V3 p{x, 0, z};
        const float r = w.bay.right(p), out = w.bay.ahead(p);
        const float under = w.bay.on && r > -14 && r < Bay::kRight + 3.5f && out > -12 && out < 9 ? .45f : 0;
        const float gap = w.clear(x, z), y = (gap < 14 ? w.height(x, z) : w.land(x, z)) - under;
        // under a road's own mesh the land steps down out of its way
        return y - (gap < (paved ? 4.5f : 7.5f)
                        ? (site.full() ? .30f : .55f) * smooth(paved ? 6.5f : 8.5f, paved ? 4.f : 6.f, gap)
                        : 0.f);
    };
    for (int j = 0; j <= n; ++j)
        for (int i = 0; i <= n; ++i) {
            const float x = x0 + step * float(i), z = z0 + step * float(j), y = heightAt(x, z),
                        e = std::max(5.f, step * .5f);
            const V3 nn = norm({w.land(x - e, z) - w.land(x + e, z), 2 * e, w.land(x, z - e) - w.land(x, z + e)});
            if (paved)
                b.corner({x, y, z}, nn, {.8f, .8f, .8f}, kind::wall(face::Pavers), x / 4, z / 4);
            else
                b.corner({x, y, z}, nn, landColour(w, x, z, y),
                         .1f * w.biome(x, z).z * (1 - w.forest(x, z)) * smooth(.90f, .97f, nn.y));
        }
    // Behind the street fronts the paving gives way to trodden earth. The change falls under the buildings.
    const V3 earth = x0 > 3000 ? V3{.34f, .27f, .18f} : V3{.185f, .115f, .070f};
    for (unsigned j = 0; j < unsigned(n); ++j)
        for (unsigned i = 0; i < unsigned(n); ++i) {
            const unsigned a = v + j * unsigned(n + 1) + i, c = a + unsigned(n + 1);
            if (paved && site.detail != Detail::Far &&
                w.clear(x0 + step * (float(i) + .5f), z0 + step * (float(j) + .5f)) > 15) {
                const unsigned e = unsigned(b.s.v.size());
                for (unsigned k : {a, c, c + 1, a + 1}) {
                    const Vtx q = b.s.v[k];
                    const float grass = smooth(.52f, .72f, vnoise(q.p.x / 17 + 90, q.p.z / 17));
                    b.corner(q.p, q.n,
                             mix(earth, V3{.085f, .105f, .035f}, grass) * (.8f + .4f * hash2(int(q.p.x), int(q.p.z))),
                             kind::Land);
                }
                b.quad(e, e + 1, e + 2, e + 3);
            } else
                b.quad(a, c, c + 1, a + 1);
        }
    // A curtain round the edge hides the seam between squares of different detail
    const float deep = site.detail == Detail::Far ? 14 : 4;
    auto edge = [&](unsigned at, unsigned stride) {
        for (unsigned k = 0; k < unsigned(n); ++k) {
            const Vtx p = b.s.v[at + k * stride], q = b.s.v[at + (k + 1) * stride];
            const unsigned e = unsigned(b.s.v.size());
            for (Vtx c : {p, q, q, p})
                b.s.v.push_back(c);
            b.s.v[e + 2].p.y -= deep;
            b.s.v[e + 3].p.y -= deep;
            b.quad(e, e + 1, e + 2, e + 3);
            b.quad(e, e + 3, e + 2, e + 1);
        }
    };
    const unsigned row = unsigned(n + 1);
    edge(v, 1);
    edge(v + row * unsigned(n), 1);
    edge(v, row);
    edge(v + unsigned(n), row);
}
void addRoads(Site& site, int tx, int tz) {
    for (auto& [k, from] : site.world.roadsIn(tx, tz)) {
        const Road& road = site.world.roads[size_t(k)];
        const int last = road.loop ? int(road.p.size()) : int(road.p.size()) - 1;
        const Stretch s{site, road, k, from, std::min(from + 24, last)};
        if (s.to <= s.from)
            continue;
        tarmac(s);
        sides(s);
        if (!s.street() && road.kind != RoadKind::Track)
            rails(s);
        crossings(s);
        if (site.full()) {
            Dice r(unsigned(k * 7919 + from));
            smallThings(s, r);
            people(s, r);
        }
    }
}
void addWater(Site& site, int tx, int tz) {
    const float x0 = corner(tx), z0 = corner(tz), x1 = x0 + World::kTile, z1 = z0 + World::kTile;
    Builder b{site.out.main};
    const V3 up{0, 1, 0};
    float low = 1e9f;
    for (int j = 0; j <= 4; ++j)
        for (int i = 0; i <= 4; ++i)
            low = std::min(low, site.world.land(mix(x0, x1, float(i) / 4), mix(z0, z1, float(j) / 4)));
    if (low < 0 && x1 > 3500) {
        const V3 sea{.010f, .045f, .060f};
        const unsigned v = b.corner({x0, 0, z1}, up, sea, kind::Water);
        b.corner({x1, 0, z1}, up, sea, kind::Water);
        b.corner({x1, 0, z0}, up, sea, kind::Water);
        b.corner({x0, 0, z0}, up, sea, kind::Water);
        b.quad(v, v + 1, v + 2, v + 3);
    }
    for (auto& r : site.world.rivers)
        for (size_t i = 0; i + 1 < r.p.size(); ++i) {
            const V3 a = r.p[i], c = r.p[i + 1], m = (a + c) * .5f;
            if (m.x < x0 || m.x >= x1 || m.z < z0 || m.z >= z1)
                continue;
            auto across = [&](size_t k) {
                return flat(cross(r.p[std::min(k + 1, r.p.size() - 1)] - r.p[k ? k - 1 : 0], {0, 1, 0}));
            };
            const V3 s0 = across(i) * (r.w[i] + 5), s1 = across(i + 1) * (r.w[i + 1] + 5), river{.030f, .045f, .038f};
            const unsigned v = b.corner(a - s0, up, river, kind::Water);
            b.corner(a + s0, up, river, kind::Water);
            b.corner(c + s1, up, river, kind::Water);
            b.corner(c - s1, up, river, kind::Water);
            b.quad(v, v + 1, v + 2, v + 3);
        }
}
TileMesh buildTile(const World& world, int tx, int tz, Detail detail) {
    TileMesh out;
    Site site{world, out, detail};
    addLand(site, tx, tz);
    if (detail != Detail::Far)
        addRoads(site, tx, tz);
    addWater(site, tx, tz);
    for (const Thing& t : world.things(tx, tz)) {
        addBuilding(site, t);
        addNature(site, t);
        addYard(site, t);
        addLandmark(site, t);
    }
    return out;
}
