#include "render/facades.hpp"
#include "render/tilemesh.hpp"
// Buildings are simple solids dressed in painted fronts; what makes them real is what hangs on them: signs, awnings,
// tanks, wires, light.
namespace {
using namespace face;
constexpr float kFloor = 3.2f, kStreetFloor = 4.2f, kSpan = 12.8f; // one layer covers 4 bays by 4 floors
struct Dice {
    uint32_t s;
    explicit Dice(unsigned seed) : s(seed | 1) {}
    float operator()() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s & 0xffffff) / 16777216.f;
    }
    int pick(int n) { return std::min(n - 1, int(operator()() * float(n))); }
    bool chance(float p) { return operator()() < p; }
};
const V3 kTints[] = {{1, .94f, .84f},    {.92f, .62f, .46f}, {.60f, .80f, .82f},  {1.05f, .84f, .52f},
                     {.86f, .70f, .74f}, {.70f, .76f, .60f}, {1.1f, 1.06f, .98f}, {.74f, .56f, .44f}};
const V3 kDark{.030f, .027f, .030f};
const V3 kTubes[] = {{1, .16f, .30f}, {.10f, .85f, 1}, {1, .42f, .06f}, {.75f, .22f, 1},
                     {1, .72f, .16f}, {.16f, 1, .55f}, {.20f, .55f, 1}, {1, .20f, .10f}};
struct Dress { // a building being put up
    Site& site;
    const Thing& t;
    Frame f;
    Dice r;
    float shift; // whole repeats, so neighbours with the same front have different windows lit
    Dress(Site& s, const Thing& thing) : site(s), t(thing), r(thing.seed * 2654435761u + 77) {
        f.o = t.o;
        f.z = {std::sin(t.face), 0, std::cos(t.face)};
        f.x = {f.z.z, 0, -f.z.x};
        shift = float(r.pick(64));
    }
    /// One wall from (x0,z0) to (x1,z1), outside on the right hand of that walk turned left.
    void wall(float x0, float z0, float x1, float z1, float y0, float y1, int layer, V3 tint) {
        const float width = std::hypot(x1 - x0, z1 - z0), bays = std::max(1.f, std::round(width / kFloor));
        const float u = shift + bays / 4, v = -(y1 - y0) / kSpan;
        site.b.face(f(x0, y0, z0), f(x1, y0, z1), f(x1, y1, z1), f(x0, y1, z0), tint, kind::wall(layer), shift, v, u,
                    0);
    }
    /// A wall with nothing to sell: what is painted on it stands on the ground.
    void back(float x0, float z0, float x1, float z1, float y1, V3 tint) {
        const float u = float(r.pick(4)) / 4, wide = std::hypot(x1 - x0, z1 - z0) / kSpan;
        const int layer = r.chance(.28f) ? Sprayed : Plaster;
        site.b.face(f(x0, 0, z0), f(x1, 0, z1), f(x1, y1, z1), f(x0, y1, z0), tint, kind::wall(layer), u,
                    1 - y1 / kSpan, u + wide, 1);
    }
    void walls(float w, float d, float y0, float y1, int front, int sides, V3 tint) {
        wall(-w, d, w, d, y0, y1, front, tint);
        wall(w, d, w, -d, y0, y1, sides, tint * .94f);
        wall(w, -d, -w, -d, y0, y1, front, tint * .9f);
        wall(-w, -d, -w, d, y0, y1, sides, tint * .94f);
    }
    void flat(float w, float d, float y, int layer, V3 tint, float zoom = 8) {
        site.b.face(f(-w, y, d), f(w, y, d), f(w, y, -d), f(-w, y, -d), tint, kind::wall(layer), 0, 0, 2 * w / zoom,
                    2 * d / zoom);
    }
    void parapet(float w, float d, float y, float h, V3 c) {
        site.b.block(f, {-w, y, d - .25f}, {w, y + h, d}, c);
        site.b.block(f, {-w, y, -d}, {w, y + h, -d + .25f}, c);
        site.b.block(f, {-w, y, -d + .25f}, {-w + .25f, y + h, d - .25f}, c);
        site.b.block(f, {w - .25f, y, -d + .25f}, {w, y + h, d - .25f}, c);
    }
    void lamp(V3 at, V3 colour, float size) {
        site.out.lamps.push_back({at, {colour.x, colour.y, colour.z}, size, t.o.y});
    }
    /// An upright sign standing out from the wall, so it is read from along the street.
    void uprightSign(float x, float y0, float h) {
        const int k = r.pick(8);
        const float u = float(k) / 8 + .004f, w = h / 7.6f;
        const Frame g{f(x, y0, t.d + .35f + w / 2), f.z, f.y, f.x * -1.f}; // turned to face along the wall
        const float half = .11f;
        site.b.block(g, {-w / 2, 0, -half}, {w / 2, h, half}, kDark, kind::Plain);
        for (float s : {1.f, -1.f}) {
            const Frame q{g.o + g.z * (s * (half + .012f)), g.x * s, g.y, g.z * s};
            site.b.face(q(-w / 2, 0, 0), q(w / 2, 0, 0), q(w / 2, h, 0), q(-w / 2, h, 0), {1, 1, 1},
                        kind::wall(NeonTall), u, 0, u + .117f, 1);
        }
        if (site.full()) {
            site.b.tube(f(x, y0 + h * .2f, t.d), g(0, h * .2f, 0), .03f, .03f, kDark, 4);
            site.b.tube(f(x, y0 + h * .8f, t.d), g(0, h * .8f, 0), .03f, .03f, kDark, 4);
        }
        lamp(g(0, h * .45f, 0), kTubes[k], 3.4f);
    }
    void wideSign(float x, float y, float z, float w) {
        const int k = r.pick(8);
        const float u = float(k & 1) / 2, v = float(k / 2) / 4, h = w * .5f;
        site.b.block({f(x, y, z), f.x, f.y, f.z}, {-w / 2, 0, -.10f}, {w / 2, h, .08f}, kDark);
        site.b.face(f(x - w / 2, y, z + .1f), f(x + w / 2, y, z + .1f), f(x + w / 2, y + h, z + .1f),
                    f(x - w / 2, y + h, z + .1f), {1, 1, 1}, kind::wall(NeonWide), u + .004f, v + .004f, u + .496f,
                    v + .246f);
        static const V3 glow[] = {{1, .30f, .08f}, {.12f, .9f, .85f}, {1, .75f, .12f}, {.9f, .18f, .75f},
                                  {.25f, .6f, 1},  {.65f, .35f, 1},   {1, .2f, .12f},  {.2f, 1, .5f}};
        lamp(f(x, y + h / 2, z + 1), glow[k], 3.2f);
    }
    void shopFront(float w, float d, float h) {
        const bool open = r.chance(.68f);
        const int layer = open ? ShopsOpen : ShopsRolled;
        const float shops = std::max(1.f, std::round(2 * w / 3.4f)), first = float(r.pick(4)) / 4;
        site.b.face(f(-w, 0, d), f(w, 0, d), f(w, h, d), f(-w, h, d), {1, 1, 1}, kind::wall(layer), first, 0,
                    first + shops / 4, 1);
        if (open)
            lamp(f(0, h * .5f, d + 1.6f), {1, .66f, .34f}, 2.8f);
        if (!site.full())
            return;
        const V3 cloth[] = {
            {.50f, .08f, .05f}, {.05f, .28f, .30f}, {.62f, .42f, .10f}, {.12f, .13f, .32f}, {.42f, .38f, .32f}};
        for (int i = 0; i < int(shops); ++i) { // awnings, each its own colour and its own slope
            if (r.chance(.25f))
                continue;
            const float x0 = mix(-w, w, float(i) / shops) + .1f, x1 = mix(-w, w, float(i + 1) / shops) - .1f,
                        out = 1.3f + .7f * r(), y = h - .9f, drop = .35f + .3f * r();
            const V3 a = cloth[r.pick(5)], c2 = r.chance(.5f) ? V3{.58f, .52f, .42f} : a * .7f;
            constexpr int stripes = 6;
            for (int k = 0; k < stripes; ++k) {
                const float u0 = mix(x0, x1, float(k) / stripes), u1 = mix(x0, x1, float(k + 1) / stripes);
                const V3 c = k & 1 ? c2 : a;
                site.b.face(f(u0, y - drop, d + out), f(u1, y - drop, d + out), f(u1, y, d + .02f), f(u0, y, d + .02f),
                            c);
                site.b.face(f(u1, y - drop, d + out), f(u0, y - drop, d + out), f(u0, y, d + .02f), f(u1, y, d + .02f),
                            c * .35f);
                site.b.face(f(u0, y - drop - .22f, d + out), f(u1, y - drop - .22f, d + out), f(u1, y - drop, d + out),
                            f(u0, y - drop, d + out), c * .9f);
            }
        }
    }
    void roofThings(float w, float d, float y) {
        if (r.chance(.8f)) { // the stair head, and a black tank beside it
            const float x = (r() - .5f) * w;
            site.b.block(f, {x - 1.6f, y, -d * .5f}, {x + 1.6f, y + 2.6f, -d * .5f + 3}, kTints[0] * .38f);
        }
        const int tanks = site.full() ? 1 + r.pick(3) : 1;
        for (int i = 0; i < tanks; ++i) {
            const float x = (r() - .5f) * w * 1.4f, z = (r() - .5f) * d;
            site.b.tube(f(x, y + .8f, z), f(x, y + 2.3f, z), .75f, .75f, kDark, 9);
            site.b.ball(f(x, y + 2.3f, z), {.75f, .28f, .75f}, kDark, 9, 3);
            if (site.full())
                for (float s : {-1.f, 1.f})
                    site.b.block(f, {x + s * .5f - .06f, y, z - .06f}, {x + s * .5f + .06f, y + .8f, z + .06f},
                                 {.12f, .10f, .09f});
        }
        if (!site.full())
            return;
        for (int i = 0; i < 2; ++i) {
            const float x = (r() - .5f) * w * 1.6f, z = (r() - .5f) * d * 1.5f, h = 2 + 3 * r();
            site.b.tube(f(x, y, z), f(x, y + h, z), .03f, .02f, {.14f, .13f, .13f}, 3);
            site.b.tube(f(x - .5f, y + h * .85f, z), f(x + .5f, y + h * .85f, z), .015f, .015f, {.14f, .13f, .13f}, 3);
        }
    }
};
void apartments(Dress& d) {
    const Thing& t = d.t;
    Dice& r = d.r;
    const V3 tint = kTints[r.pick(8)];
    const int fronts[] = {Concrete, Balconies, Shutters, Deco, Balconies, Louvres}, front = fronts[r.pick(6)];
    const int floors = std::max(1, int(std::round((t.h - kStreetFloor) / kFloor)));
    const float top = kStreetFloor + float(floors) * kFloor;
    d.back(t.w, t.d, t.w, -t.d, kStreetFloor, tint * .85f);
    d.back(-t.w, -t.d, -t.w, t.d, kStreetFloor, tint * .85f);
    d.back(t.w, -t.d, -t.w, -t.d, kStreetFloor, tint * .85f);
    d.shopFront(t.w, t.d, kStreetFloor);
    const bool painted = r.chance(.22f);
    d.walls(t.w, t.d, kStreetFloor, top, front, painted ? Kanga : Shutters, tint);
    if (r.chance(.12f) && floors > 2) // a great painted face on the side
        for (float s : {-1.f, 1.f}) {
            const float x = s * (t.w + .02f), z = t.d * .85f, h = std::min(top - kStreetFloor, 2 * z);
            d.site.b.face(d.f(x, kStreetFloor, s * z), d.f(x, kStreetFloor, -s * z), d.f(x, kStreetFloor + h, -s * z),
                          d.f(x, kStreetFloor + h, s * z), {1, 1, 1}, kind::wall(Murals), 0, 0, 1, 1);
        }
    d.flat(t.w, t.d, top, Roof, {1, 1, 1});
    d.parapet(t.w, t.d, top, .9f, tint * .34f);
    d.roofThings(t.w, t.d, top);
    if (r.chance(.62f)) {
        const float h = std::min(top - 5, 5 + 5 * r());
        if (h > 3)
            d.uprightSign((r.chance(.5f) ? -1.f : 1.f) * (t.w - 1.1f), 4.6f, h);
    }
    if (r.chance(.35f))
        d.wideSign((r() - .5f) * t.w * .6f, kStreetFloor + .25f, t.d + .2f, 3.4f + 1.6f * r());
}
void tower(Dress& d) {
    const Thing& t = d.t;
    Dice& r = d.r;
    const V3 tint = r.chance(.5f) ? V3{1, 1, 1} : kTints[r.pick(8)];
    const int skins[] = {Curtain, Ribbon, Louvres, Curtain, Concrete}, skin = skins[r.pick(5)];
    const float base = kStreetFloor + 2 * kFloor, w = t.w * .86f, dd = t.d * .86f, step = t.h * (.6f + .2f * r());
    const bool stepped = r.chance(.6f);
    d.back(t.w, t.d, t.w, -t.d, kStreetFloor, tint * .85f);
    d.back(-t.w, -t.d, -t.w, t.d, kStreetFloor, tint * .85f);
    d.shopFront(t.w, t.d, kStreetFloor);
    d.walls(t.w, t.d, kStreetFloor, base, Ribbon, Ribbon, tint);
    d.flat(t.w, t.d, base, Roof, {1, 1, 1});
    const float mid = stepped ? step : t.h;
    d.walls(w, dd, base, mid, skin, skin, tint);
    d.flat(w, dd, mid, Roof, {1, 1, 1});
    float top = mid;
    if (stepped) {
        d.walls(w * .68f, dd * .68f, mid, t.h, skin, skin, tint);
        d.flat(w * .68f, dd * .68f, t.h, Roof, {1, 1, 1});
        top = t.h;
    }
    const float tw = stepped ? w * .68f : w, td = stepped ? dd * .68f : dd;
    d.site.b.block(d.f, {-tw * .5f, top, -td * .5f}, {tw * .5f, top + 3.4f, td * .5f}, tint * .30f);
    d.site.b.tube(d.f(0, top + 3, 0), d.f(0, top + 14, 0), .16f, .05f, {.16f, .15f, .15f}, 4);
    d.lamp(d.f(0, top + 14, 0), {1, .10f, .06f}, 2.4f); // the light that keeps aeroplanes away
    // light running down the corners
    const V3 edge = kTubes[r.pick(8)] * 1.1f;
    if (r.chance(.55f))
        for (float sx : {-1.f, 1.f})
            d.site.b.block(d.f, {sx * w - .12f, base, dd - .02f}, {sx * w + .12f, mid, dd + .12f}, edge, kind::Lit);
    if (r.chance(.6f))
        d.wideSign(0, top - 6, stepped ? td : dd, std::min(9.f, tw * 1.5f));
    if (r.chance(.5f))
        d.uprightSign((r.chance(.5f) ? -1.f : 1.f) * (t.w - 1.2f), 4.8f, 7);
}
void hotel(Dress& d) {
    const Thing& t = d.t;
    const V3 tint = kTints[d.r.pick(2) * 6];
    d.back(t.w, t.d, t.w, -t.d, kStreetFloor, tint * .85f);
    d.back(-t.w, -t.d, -t.w, t.d, kStreetFloor, tint * .85f);
    d.shopFront(t.w, t.d, kStreetFloor);
    d.walls(t.w, t.d, kStreetFloor, t.h, Balconies, Ribbon, tint);
    d.flat(t.w, t.d, t.h, Roof, {1, 1, 1});
    d.parapet(t.w, t.d, t.h, 1, tint * .4f);
    d.uprightSign(t.w - 1.6f, 5, std::min(15.f, t.h - 7));
    d.wideSign(0, t.h + .2f, t.d - .4f, 11);
    d.site.b.block(d.f, {-4, 3.5f, t.d}, {4, 3.9f, t.d + 3.4f}, tint * .5f); // the canopy at the door
    d.site.b.face(d.f(-3.8f, 3.48f, t.d), d.f(3.8f, 3.48f, t.d), d.f(3.8f, 3.48f, t.d + 3.2f),
                  d.f(-3.8f, 3.48f, t.d + 3.2f), V3{1, .72f, .38f} * 1.6f, kind::Lit);
    d.lamp(d.f(0, 3.2f, t.d + 2), {1, .72f, .38f}, 4);
}
/// A shop: painted front, tin roof on a slope, a lit doorway and hatch, its sign across the top.
void duka(Dress& d) {
    const Thing& t = d.t;
    Dice& r = d.r;
    Builder& b = d.site.b;
    const Frame& f = d.f;
    static const V3 paint[] = {{.10f, .33f, .36f}, {.55f, .22f, .08f}, {.52f, .42f, .24f},
                               {.33f, .07f, .06f}, {.16f, .20f, .36f}, {.42f, .36f, .30f}};
    const float w = t.w - .3f, h = t.h - .5f, z = t.d - 1.4f, back = -t.d;
    const V3 c = paint[r.pick(6)], tin{.23f, .16f, .13f};
    b.block(f, {-w, -1.4f, back}, {w, h, z}, c);
    const V3 lime = mix(c * 2.2f, V3{1, 1, 1}, .35f);
    d.back(w + .015f, z, w + .015f, back, h, lime);
    d.back(-w - .015f, back, -w - .015f, z, h, lime);
    d.back(w, back - .015f, -w, back - .015f, h, lime);
    b.block(f, {-w, -1.4f, z}, {w, .16f, t.d}, {.20f, .13f, .09f});
    const V3 warm = r.chance(.75f) ? V3{1, .56f, .20f} : V3{.45f, .85f, .95f};
    const bool open = r.chance(.85f);
    const float side = r.chance(.5f) ? -1.f : 1.f;
    const int ridges = d.site.full() ? 14 : 1;
    for (int i = 0; i < ridges; ++i) {
        const float x0 = mix(-w - .3f, w + .3f, float(i) / float(ridges)),
                    x1 = mix(-w - .3f, w + .3f, float(i + 1) / float(ridges));
        b.face(f(x0, h - .28f, t.d + .1f), f(x1, h - .28f, t.d + .1f), f(x1, h + .55f, back - .2f),
               f(x0, h + .55f, back - .2f),
               tin * (ridges == 1 ? 1.f
                      : i & 1     ? 1.25f
                                  : .72f));
    }
    const V3 in = open ? warm * 1.7f : V3{.05f, .035f, .03f};
    const float glow = open ? kind::Lit : kind::Plain;
    auto panel = [&](float x0, float y0, float x1, float y1, float zz, V3 col, float k) {
        b.face(f(x0, y0, zz), f(x1, y0, zz), f(x1, y1, zz), f(x0, y1, zz), col, k);
    };
    panel(side * w * .55f - .5f, .16f, side * w * .55f + .5f, 2.15f, z + .02f, in, glow);
    panel(-side * w * .35f - .85f, 1, -side * w * .35f + .85f, 1.95f, z + .02f, in * .85f, glow);
    const float u = float(r.pick(8)) / 8;
    b.face(f(-w * .72f, h - .05f, t.d + .16f), f(w * .72f, h - .05f, t.d + .16f), f(w * .72f, h + .75f, t.d + .14f),
           f(-w * .72f, h + .75f, t.d + .14f), {1, 1, 1}, kind::Sign, u + .002f, 1920 / 2048.f + .001f, u + .123f,
           .9995f);
    if (open)
        d.lamp(f(-side * w * .35f, 1.7f, t.d), warm, 2.6f);
    if (!d.site.full())
        return;
    panel(-w, .16f, w, .85f, z + .012f, c * .42f, kind::Plain);
    b.block(f, {-w - .3f, h - .37f, t.d + .04f}, {w + .3f, h - .27f, t.d + .12f}, tin * .5f);
    for (float x : {-w + .1f, w - .1f})
        b.tube(f(x, .1f, t.d - .1f), f(x, h - .25f, t.d - .1f), .05f, .05f, {.10f, .07f, .05f}, 5);
    if (open)
        for (int i = 0; i < 5; ++i) { // goods on the counter
            const float x = -side * w * .35f - .7f + .34f * float(i);
            b.block(f, {x - .10f, 1, z + .03f}, {x + .10f, 1.18f + .22f * r(), z + .1f}, paint[r.pick(6)] * .5f);
        }
    if (r.chance(.12f))
        d.site.out.fires.push_back(f(w * .5f, 0, t.d + 1.5f)); // someone roasting maize
}
void house(Dress& d) {
    const Thing& t = d.t;
    Builder& b = d.site.b;
    const Frame& f = d.f;
    const V3 c = kTints[d.r.pick(8)] * .42f, tin = d.r.chance(.5f) ? V3{.30f, .10f, .06f} : V3{.20f, .19f, .19f};
    const float w = t.w, z = t.d, h = 2.8f, ridge = 4.4f;
    b.block(f, {-w, -1.6f, -z}, {w, h, z}, c);
    for (float s : {-1.f, 1.f}) {
        const Frame g{f.o, f.x * s, f.y, f.z * s};
        b.face(g(-w - .5f, h - .25f, z + .5f), g(w + .5f, h - .25f, z + .5f), g(w + .5f, ridge, 0),
               g(-w - .5f, ridge, 0), tin);
        const unsigned v = b.corner(g(w, h, z), g.x, c, kind::Plain);
        b.corner(g(w, h, -z), g.x, c, kind::Plain);
        b.corner(g(w, ridge - .2f, 0), g.x, c, kind::Plain);
        for (unsigned k : {0u, 1u, 2u})
            b.s.i.push_back(v + k);
    }
    const bool home = d.r.chance(.7f);
    const V3 light = home ? V3{1.2f, .70f, .28f} : V3{.02f, .025f, .035f};
    for (float x : {-w * .55f, w * .55f})
        b.face(f(x - .5f, 1.1f, z + .02f), f(x + .5f, 1.1f, z + .02f), f(x + .5f, 2.1f, z + .02f),
               f(x - .5f, 2.1f, z + .02f), light, home ? kind::Lit : kind::Plain);
    b.face(f(-.45f, 0, z + .02f), f(.45f, 0, z + .02f), f(.45f, 2.05f, z + .02f), f(-.45f, 2.05f, z + .02f),
           {.07f, .035f, .02f});
}
void hut(Dress& d) {
    const Frame& f = d.f;
    Builder& b = d.site.b;
    const float w = d.t.w;
    const int n = d.site.full() ? 14 : 7;
    b.tube(f(0, -1, 0), f(0, 2.1f, 0), w, w, {.24f, .125f, .065f}, n);
    const unsigned v = unsigned(b.s.v.size());
    for (int i = 0; i <= n; ++i) { // thatch, in a cone that overhangs
        const float a = 6.2831853f * float(i) / float(n);
        const V3 o = f.x * std::cos(a) + f.z * std::sin(a);
        b.corner(f.o + o * (w + .8f) + V3{0, 1.75f, 0}, norm(o + V3{0, 1, 0}), {.8f, .8f, .8f}, kind::wall(Thatch),
                 float(i) / float(n) * 5, 1.2f);
        b.corner(f.o + o * .1f + V3{0, 4.6f, 0}, norm(o + V3{0, 1, 0}), {1.2f, 1.2f, 1.2f}, kind::wall(Thatch),
                 float(i) / float(n) * 5, 0);
    }
    for (unsigned i = 0; i < unsigned(n); ++i)
        b.quad(v + i * 2 + 2, v + i * 2, v + i * 2 + 1, v + i * 2 + 3);
    b.face(f(-.45f, 0, w + .03f), f(.45f, 0, w + .03f), f(.45f, 1.7f, w + .03f), f(-.45f, 1.7f, w + .03f),
           V3{1, .45f, .14f} * .8f, kind::Lit);
}
/// The old town: lime over coral stone, carved doors, a wooden balcony over the lane.
void stoneHouse(Dress& d) {
    const Thing& t = d.t;
    Dice& r = d.r;
    Builder& b = d.site.b;
    const Frame& f = d.f;
    const V3 tint = V3{1, .97f, .90f} * (.8f + .3f * r());
    const float top = std::max(6.4f, std::round(t.h / kFloor) * kFloor);
    d.walls(t.w, t.d, 0, top, Coral, r.chance(.4f) ? Rubble : Coral, tint);
    d.flat(t.w, t.d, top, Roof, V3{1, .95f, .85f} * 1.8f);
    const V3 lime = tint * .5f, wood{.10f, .045f, .022f};
    if (d.site.full())
        for (int i = 0; i < int(2 * t.w / .9f); ++i) // teeth along the roof line
            b.block(f, {-t.w + .9f * float(i), top, t.d - .3f}, {-t.w + .9f * float(i) + .5f, top + .7f, t.d}, lime);
    else
        d.parapet(t.w, t.d, top, .6f, lime);
    b.block(f, {-1.05f, 0, t.d}, {1.05f, 2.9f, t.d + .10f}, wood * 1.5f);
    b.block(f, {-.75f, 0, t.d + .1f}, {.75f, 2.5f, t.d + .14f}, wood);
    if (d.site.full()) {
        for (int i = 0; i < 12; ++i) // brass studs
            b.block(f, {-.62f + .36f * float(i % 4), .5f + .7f * float(i / 4), t.d + .14f},
                    {-.54f + .36f * float(i % 4), .58f + .7f * float(i / 4), t.d + .20f}, {.55f, .34f, .08f},
                    kind::Gloss);
        for (float s : {-1.f, 1.f})
            b.block(f, {s * 2 - .9f, 0, t.d}, {s * 2 + .9f, .5f, t.d + .6f}, lime); // the stone bench where people sit
    }
    if (r.chance(.6f)) {
        const float y = 3.5f, w = t.w * .7f;
        b.block(f, {-w, y, t.d}, {w, y + .16f, t.d + 1.15f}, wood);
        b.block(f, {-w, y + 2.5f, t.d}, {w, y + 2.62f, t.d + 1.3f}, wood);
        b.block(f, {-w, y + .95f, t.d + 1.06f}, {w, y + 1.05f, t.d + 1.15f}, wood * 1.4f);
        const int posts = d.site.full() ? 7 : 3;
        for (int i = 0; i < posts; ++i) {
            const float x = mix(-w + .06f, w - .06f, float(i) / float(posts - 1));
            b.block(f, {x - .05f, y, t.d + 1.05f}, {x + .05f, y + 2.5f, t.d + 1.15f}, wood * 1.2f);
        }
    }
    b.block(f, {1.35f, 2.35f, t.d + .1f}, {1.6f, 2.75f, t.d + .35f}, V3{1, .55f, .16f} * 1.8f, kind::Lit); // a lantern
    if (r.chance(.55f))
        d.lamp(f(1.5f, 2.5f, t.d + .7f), {1, .52f, .16f}, 2.8f);
}
void mosque(Dress& d) {
    const Thing& t = d.t;
    Builder& b = d.site.b;
    const Frame& f = d.f;
    const V3 white{.62f, .60f, .54f};
    d.walls(t.w, t.d, 0, 7, Coral, Coral, {1.25f, 1.25f, 1.2f});
    d.flat(t.w, t.d, 7, Roof, {2.6f, 2.5f, 2.3f});
    d.parapet(t.w, t.d, 7, .8f, white);
    b.tube(f(0, 7, 0), f(0, 8.6f, 0), t.w * .5f, t.w * .5f, white, 16);
    b.ball(f(0, 8.6f, 0), {t.w * .52f, t.w * .55f, t.w * .52f}, {.10f, .32f, .27f}, 16, 10, kind::Gloss);
    const float x = t.w - 1;
    b.tube(f(x, 0, t.d - 1), f(x, 17, t.d - 1), 1.1f, .8f, white, 10);
    b.tube(f(x, 14, t.d - 1), f(x, 14.6f, t.d - 1), 1.5f, 1.5f, white * .9f, 10);
    b.tube(f(x, 17, t.d - 1), f(x, 20, t.d - 1), .85f, .05f, {.10f, .32f, .27f}, 10);
    b.tube(f(x, 14.7f, t.d - 1), f(x, 15.6f, t.d - 1), .96f, .94f, V3{.35f, 1, .55f} * 1.3f, 10, kind::Lit);
    d.lamp(f(x, 15, t.d - 1), {.3f, 1, .5f}, 4);
}
void warehouse(Dress& d) {
    const Thing& t = d.t;
    Builder& b = d.site.b;
    const V3 tint = kTints[d.r.pick(8)];
    const float eave = t.h * .7f;
    d.walls(t.w, t.d, 0, eave, Iron, Iron, tint);
    constexpr int n = 8;
    for (int i = 0; i < n; ++i) { // a barrel roof
        const float a = 3.14159f * float(i) / n, c = 3.14159f * float(i + 1) / n;
        const float x0 = -t.w * std::cos(a), x1 = -t.w * std::cos(c), y0 = eave + (t.h - eave) * std::sin(a),
                    y1 = eave + (t.h - eave) * std::sin(c);
        b.face(d.f(x0, y0, t.d + .4f), d.f(x1, y1, t.d + .4f), d.f(x1, y1, -t.d - .4f), d.f(x0, y0, -t.d - .4f),
               tint * 1.3f, kind::wall(Iron), float(i) / 4, 0, float(i + 1) / 4, 2);
        const unsigned v = b.corner(d.f(x0, y0, t.d), d.f.z, tint * .2f, kind::Plain);
        b.corner(d.f(x1, y1, t.d), d.f.z, tint * .2f, kind::Plain);
        b.corner(d.f(0, eave, t.d), d.f.z, tint * .2f, kind::Plain);
        for (unsigned k : {0u, 2u, 1u})
            b.s.i.push_back(v + k);
    }
    b.face(d.f(-3, 0, t.d + .03f), d.f(3, 0, t.d + .03f), d.f(3, 4.4f, t.d + .03f), d.f(-3, 4.4f, t.d + .03f),
           {1, 1, 1}, kind::wall(ShopsRolled), 0, .25f, .25f, 1);
    d.wideSign(0, eave - .4f, t.d + .2f, 4);
}
void fuelStop(Dress& d) {
    const Thing& t = d.t;
    Builder& b = d.site.b;
    const Frame& f = d.f;
    const V3 brand = d.r.chance(.5f) ? V3{.60f, .12f, .03f} : V3{.03f, .34f, .30f}, steel{.30f, .29f, .28f};
    for (float x : {-t.w + 2, t.w - 2})
        b.block(f, {x - .2f, 0, -.2f}, {x + .2f, 5, .2f}, steel);
    b.block(f, {-t.w, 5, -t.d + 1}, {t.w, 5.9f, t.d - 1}, brand, kind::Gloss);
    b.face(f(-t.w + .3f, 4.98f, -t.d + 1.3f), f(t.w - .3f, 4.98f, -t.d + 1.3f), f(t.w - .3f, 4.98f, t.d - 1.3f),
           f(-t.w + .3f, 4.98f, t.d - 1.3f), {1.5f, 1.45f, 1.3f}, kind::Lit);
    for (float x : {-1.f, 1.f}) {
        b.block(f, {x - .35f, 0, -.35f}, {x + .35f, 1.7f, .35f}, brand * .8f, kind::Gloss);
        for (float s : {-1.f, 1.f})
            b.face(f(x - .25f * s, 1.1f, .36f * s), f(x + .25f * s, 1.1f, .36f * s), f(x + .25f * s, 1.5f, .36f * s),
                   f(x - .25f * s, 1.5f, .36f * s), {.5f, 1.2f, .9f}, kind::Lit);
    }
    b.block(f, {t.w - .8f, 0, t.d - .3f}, {t.w + .8f, 7.4f, t.d + .1f}, steel * .4f);
    b.face(f(t.w - .7f, 4, t.d + .12f), f(t.w + .7f, 4, t.d + .12f), f(t.w + .7f, 7.2f, t.d + .12f),
           f(t.w - .7f, 7.2f, t.d + .12f), brand * 3, kind::Lit);
    d.lamp(f(0, 4.4f, 0), {1, .95f, .82f}, 6);
}
void billboard(Dress& d) {
    Builder& b = d.site.b;
    const Frame& f = d.f;
    const float w = d.t.w, v = d.r.chance(.5f) ? 0 : .5f;
    b.tube(f(0, -1, 0), f(0, 5, 0), .3f, .26f, {.13f, .12f, .12f}, 8);
    b.block(f, {-w, 4.6f, -.2f}, {w, 4.6f + w, .2f}, kDark);
    b.face(f(-w + .1f, 4.7f, .22f), f(w - .1f, 4.7f, .22f), f(w - .1f, 4.5f + w, .22f), f(-w + .1f, 4.5f + w, .22f),
           {1, 1, 1}, kind::wall(Posters), .002f, v + .003f, .998f, v + .497f);
    d.lamp(f(0, 6.5f, 2), {1, .72f, .42f}, 4);
}
void streetLamp(Dress& d) {
    Builder& b = d.site.b;
    const Frame& f = d.f;
    const V3 steel{.10f, .095f, .09f};
    const float h = d.t.h, reach = 2;
    const int n = d.site.full() ? 6 : 3;
    b.tube(f(0, -.4f, 0), f(0, h, 0), .10f, .065f, steel, n);
    b.tube(f(0, h - .1f, 0), f(0, h + .3f, reach), .05f, .04f, steel, n);
    b.block(f, {-.13f, h + .22f, reach - .35f}, {.13f, h + .36f, reach + .35f}, steel);
    b.face(f(-.11f, h + .21f, reach - .3f), f(.11f, h + .21f, reach - .3f), f(.11f, h + .21f, reach + .3f),
           f(-.11f, h + .21f, reach + .3f), V3{1, .62f, .24f} * 3, kind::Lit);
    d.lamp(f(0, h + .1f, reach), {1, .60f, .24f}, 4.4f);
}
void pole(Dress& d) {
    const V3 wood{.085f, .060f, .045f};
    d.site.b.tube(d.f(0, -.5f, 0), d.f(0, 7.4f, 0), .13f, .09f, wood, d.site.full() ? 6 : 3);
    d.site.b.block(d.f, {-.05f, 6.85f, -.85f}, {.05f, 6.97f, .85f}, wood);
}
} // namespace
void addBuilding(Site& site, const Thing& t) {
    if (site.detail == Detail::Far) { // only what makes the skyline, as plain boxes in the same dress
        if (t.kind != ThingKind::Tower && t.kind != ThingKind::Hotel && t.h < 14)
            return;
        Dress d(site, t);
        const V3 tint = kTints[d.r.pick(8)];
        const int skin = t.kind == ThingKind::Tower ? Curtain : Concrete;
        d.walls(t.w * .9f, t.d * .9f, -4, t.h, skin, skin, tint);
        d.flat(t.w * .9f, t.d * .9f, t.h, Roof, {1, 1, 1});
        if (t.kind == ThingKind::Tower)
            d.lamp(d.f(0, t.h + 12, 0), {1, .10f, .06f}, 2.4f);
        return;
    }
    Dress d(site, t);
    switch (t.kind) {
    case ThingKind::Block:
        return apartments(d);
    case ThingKind::Tower:
        return tower(d);
    case ThingKind::Hotel:
        return hotel(d);
    case ThingKind::Duka:
        return duka(d);
    case ThingKind::House:
        return house(d);
    case ThingKind::Hut:
        return hut(d);
    case ThingKind::Stone:
        return stoneHouse(d);
    case ThingKind::Mosque:
        return mosque(d);
    case ThingKind::Warehouse:
        return warehouse(d);
    case ThingKind::Fuel:
        return fuelStop(d);
    case ThingKind::Billboard:
        return billboard(d);
    case ThingKind::Lamp:
        return streetLamp(d);
    case ThingKind::Pole:
        return pole(d);
    default:
        return;
    }
}
