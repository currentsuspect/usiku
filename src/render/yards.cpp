#include "render/facades.hpp"
#include "render/tilemesh.hpp"
// Behind the street fronts: sheds, containers, washing, water, fences, a place to play, a tree to sit under.
namespace {
using namespace face;
struct Dice {
    uint32_t s;
    explicit Dice(unsigned seed) : s((seed * 2654435761u + 191) | 1) {}
    float operator()() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s & 0xffffff) / 16777216.f;
    }
    int pick(int n) { return std::min(n - 1, int(operator()() * float(n))); }
    bool chance(float p) { return operator()() < p; }
};
const V3 kSteel{.10f, .095f, .09f}, kWood{.095f, .060f, .040f}, kDark{.030f, .027f, .030f};
const V3 kCloth[] = {{.50f, .08f, .05f}, {.05f, .28f, .30f}, {.62f, .42f, .10f}, {.50f, .46f, .38f},
                     {.12f, .13f, .32f}, {.42f, .10f, .22f}, {.10f, .24f, .12f}};
struct Yard {
    Site& site;
    const Thing& t;
    Builder& b;
    Frame f;
    Dice r;
    Yard(Site& s, const Thing& thing) : site(s), t(thing), b(s.b), r(thing.seed) {
        f.o = t.o;
        f.z = {std::sin(t.face), 0, std::cos(t.face)};
        f.x = {f.z.z, 0, -f.z.x};
    }
    V3 on(float x, float z, float lift) const { // on the ground, wherever that is here
        V3 p = f(x, 0, z);
        p.y = site.world.height(p.x, p.z) + lift;
        return p;
    }
    void iron(V3 a, V3 c, V3 d, V3 e, V3 tint, float wide, float high) { // corrugated sheet
        const float u = float(r.pick(8)) / 8;
        b.face(a, c, d, e, tint, kind::wall(Iron), u, 0, u + wide / 12.8f, high / 12.8f);
    }
    void person(float x, float z, float x1, float z1, Person::Pose pose, float scale = 1) {
        Person p;
        p.a = on(x, z, 0);
        p.b = on(x1, z1, 0);
        p.pose = pose;
        p.scale = scale;
        p.seed = 100 * r();
        p.face = 6.28f * r();
        site.out.people.push_back(p);
    }
};
void shed(Yard& y) {
    const float w = y.t.w, d = y.t.d, h = y.t.h, up = h + .5f;
    const V3 tint = V3{1.0f, .96f, .92f} * (.8f + .6f * y.r()), rust{1.3f, .85f, .60f};
    const V3 c = y.r.chance(.5f) ? tint : rust;
    auto& f = y.f;
    y.iron(f(-w, -.6f, d), f(w, -.6f, d), f(w, up, d), f(-w, up, d), c, 2 * w, h);
    y.iron(f(w, -.6f, d), f(w, -.6f, -d), f(w, h, -d), f(w, up, d), c * .9f, 2 * d, h);
    y.iron(f(w, -.6f, -d), f(-w, -.6f, -d), f(-w, h, -d), f(w, h, -d), c * .85f, 2 * w, h);
    y.iron(f(-w, -.6f, -d), f(-w, -.6f, d), f(-w, up, d), f(-w, h, -d), c * .9f, 2 * d, h);
    y.iron(f(-w - .2f, up, d + .35f), f(w + .2f, up, d + .35f), f(w + .2f, h, -d - .2f), f(-w - .2f, h, -d - .2f),
           c * 1.25f, 2 * w, 2 * d);
    y.b.face(f(w + .2f, up - .03f, d + .35f), f(-w - .2f, up - .03f, d + .35f), f(-w - .2f, up - .03f, d),
             f(w + .2f, up - .03f, d), kDark);
    const bool home = y.r.chance(.45f);
    const float x = (y.r() - .5f) * w;
    y.b.face(f(x - .42f, 0, d + .02f), f(x + .42f, 0, d + .02f), f(x + .42f, 1.9f, d + .02f),
             f(x - .42f, 1.9f, d + .02f), home ? V3{1.1f, .62f, .24f} : V3{.07f, .04f, .025f},
             home ? kind::Lit : kind::Plain);
    if (home)
        y.site.out.lamps.push_back({f(x, 1.7f, d + .8f), {1, .56f, .22f}, 1.9f, y.t.o.y});
    if (!y.site.full())
        return;
    for (int i = 0, n = 2 + y.r.pick(4); i < n; ++i) { // stones and a tyre keep the roof on
        const V3 at = f((y.r() - .5f) * 1.7f * w, h + .42f, (y.r() - .5f) * 1.2f * d);
        y.b.ball(at, {.16f, .10f, .14f}, {.17f, .15f, .13f}, 5, 3);
    }
}
void container(Yard& y) {
    static const V3 paint[] = {{.45f, 1.3f, 1.5f},  {2.1f, .55f, .28f},  {.60f, .75f, 1.6f},
                               {1.9f, 1.25f, .35f}, {.65f, 1.15f, .55f}, {1.5f, 1.4f, 1.3f}};
    const V3 c = paint[y.r.pick(6)];
    const float w = y.t.w, d = y.t.d, h = y.t.h;
    auto& f = y.f;
    y.iron(f(-w, 0, d), f(w, 0, d), f(w, h, d), f(-w, h, d), c, 2 * w, h);
    y.iron(f(w, 0, -d), f(-w, 0, -d), f(-w, h, -d), f(w, h, -d), c, 2 * w, h);
    y.b.face(f(w, 0, d), f(w, 0, -d), f(w, h, -d), f(w, h, d), c * .24f);
    y.b.face(f(-w, 0, -d), f(-w, 0, d), f(-w, h, d), f(-w, h, -d), c * .24f);
    y.b.face(f(-w, h, d), f(w, h, d), f(w, h, -d), f(-w, h, -d), c * .22f);
    const V3 rim = c * .13f;
    for (float s : {-1.f, 1.f}) {
        y.b.block(f, {-w, 0, s * d - .05f}, {w, .14f, s * d + .05f}, rim);
        y.b.block(f, {-w, h - .12f, s * d - .05f}, {w, h + .02f, s * d + .05f}, rim);
    }
    const bool shop = y.r.chance(.5f);
    if (shop) { // half the containers in town are somebody's business
        const float goods = float(y.r.pick(4)) / 4 + .015f;
        const V3 warm = y.r.chance(.7f) ? V3{1, .60f, .26f} : V3{.5f, .85f, 1};
        y.b.face(f(-1.4f, .95f, d + .02f), f(1.4f, .95f, d + .02f), f(1.4f, 2.1f, d + .02f), f(-1.4f, 2.1f, d + .02f),
                 V3{1, 1, 1}, kind::wall(ShopsOpen), goods, .30f, goods + .22f, .82f);
        const V3 cloth = kCloth[y.r.pick(7)];
        y.b.face(f(-1.5f, 1.95f, d + 1.2f), f(1.5f, 1.95f, d + 1.2f), f(1.5f, 2.35f, d + .02f),
                 f(-1.5f, 2.35f, d + .02f), cloth);
        y.b.face(f(1.5f, 1.95f, d + 1.2f), f(-1.5f, 1.95f, d + 1.2f), f(-1.5f, 2.35f, d + .02f),
                 f(1.5f, 2.35f, d + .02f), cloth * .4f);
        y.b.block(f, {-1.5f, .85f, d}, {1.5f, .93f, d + .35f}, kWood);
        y.site.out.lamps.push_back({f(0, 1.7f, d + 1), {warm.x, warm.y, warm.z}, 2.6f, y.t.o.y});
        if (y.site.full())
            y.person(-.4f, d + 1.3f, 0, 0, Person::Stands);
    }
    if (y.site.full())
        for (float z : {-.5f, -.16f, .16f, .5f}) // the bars on its doors
            y.b.tube(f(w + .04f, .15f, z), f(w + .04f, h - .15f, z), .022f, .022f, kSteel * 1.8f, 4);
}
void laundry(Yard& y) {
    const float w = y.t.w, h = y.t.h;
    auto& f = y.f;
    for (float s : {-1.f, 1.f})
        y.b.tube(f(s * w, -.4f, 0), f(s * w, h, 0), .05f, .04f, kWood, y.site.full() ? 5 : 3);
    auto sag = [&](float x) { return h - .06f - .16f * (1 - (x / w) * (x / w)); };
    for (int i = 0; i < 4; ++i) {
        const float a = mix(-w, w, float(i) / 4), c = mix(-w, w, float(i + 1) / 4);
        y.b.tube(f(a, sag(a), 0), f(c, sag(c), 0), .012f, .012f, kDark, 3);
    }
    for (float x = -w + .4f; x < w - .5f;) { // sheets, shirts and a kanga or two; the wind has the lower half
        const float wide = .45f + .8f * y.r(), drop = .55f + .75f * y.r(), x1 = std::min(x + wide, w - .2f);
        const V3 c = kCloth[y.r.pick(7)];
        const float sway = .05f + .05f * y.r();
        for (float s : {1.f, -1.f}) {
            const V3 n = f.z * s;
            const float a = s > 0 ? x : x1, e = s > 0 ? x1 : x;
            const unsigned v = y.b.corner(f(a, sag(a) - drop, .01f * s), n, c * .85f, kind::Plain, sway);
            y.b.corner(f(e, sag(e) - drop, .01f * s), n, c * .85f, kind::Plain, sway);
            y.b.corner(f(e, sag(e), .01f * s), n, c, kind::Plain);
            y.b.corner(f(a, sag(a), .01f * s), n, c, kind::Plain);
            y.b.quad(v, v + 1, v + 2, v + 3);
        }
        x = x1 + .08f + .25f * y.r();
    }
    if (y.site.full() && y.r.chance(.5f))
        y.person(w * (y.r() - .5f), .8f, 0, 0, Person::Stands);
}
void tank(Yard& y) { // water, up high enough to run down again
    auto& f = y.f;
    const float w = y.t.w, top = 4.1f;
    for (float x : {-w, w})
        for (float z : {-w, w})
            y.b.tube(f(x, -.5f, z), f(x * .8f, top, z * .8f), .06f, .05f, kSteel, 4);
    if (y.site.full())
        for (float s : {-1.f, 1.f}) {
            y.b.tube(f(-w, .6f, s * w), f(w * .82f, top - .3f, s * w * .82f), .025f, .025f, kSteel, 3);
            y.b.tube(f(s * w, .6f, w), f(s * w * .82f, top - .3f, -w * .82f), .025f, .025f, kSteel, 3);
        }
    y.b.block(f, {-w, top, -w}, {w, top + .12f, w}, kWood);
    const int n = y.site.full() ? 12 : 7;
    y.b.tube(f(0, top + .12f, 0), f(0, top + 1.8f, 0), .95f, .95f, kDark, n);
    y.b.ball(f(0, top + 1.8f, 0), {.95f, .34f, .95f}, kDark, n, 3);
    y.b.tube(f(w * .7f, 0, w * .7f), f(w * .5f, top + .3f, w * .5f), .03f, .03f, {.16f, .20f, .26f}, 4);
    if (y.site.full() && y.r.chance(.6f)) { // cans in a row, waiting to be filled
        for (int i = 0, m = 3 + y.r.pick(4); i < m; ++i)
            y.b.block({y.on(-w + .42f * float(i), w + .7f, 0), f.x, f.y, f.z}, {-.13f, 0, -.09f}, {.13f, .38f, .09f},
                      i % 3 == 2 ? V3{.08f, .22f, .45f} : V3{.62f, .44f, .06f});
        y.person(w + .6f, w + .9f, 0, 0, Person::Stands);
    }
}
void fence(Yard& y) {
    const float w = y.t.w, h = y.t.h * (.94f + .1f * y.r());
    const V3 c = y.r.chance(.6f) ? V3{1.1f, 1, .92f} * (.7f + .6f * y.r()) : V3{1.4f, .85f, .55f};
    const V3 a = y.on(-w, 0, -.05f), e = y.on(w, 0, -.05f), up{0, h, 0};
    y.iron(a, e, e + up, a + up, c, 2 * w, h);
    y.iron(e, a, a + up, e + up, c * .8f, 2 * w, h);
    if (!y.site.full())
        return;
    for (float x : {-w, 0.f, w})
        y.b.tube(y.on(x, -.05f, -.3f), y.on(x, -.05f, h + .08f), .05f, .04f, kWood, 4);
    if (y.r.chance(.3f)) { // somebody has written on it
        const float x = -w + .3f, u = float(y.r.pick(4)) / 4, wide = 3.2f;
        const V3 p = y.on(x, .03f, .25f), q = y.on(x + wide, .03f, .25f), high{0, 1.55f, 0};
        y.b.face(p, q, q + high, p + high, {1, 1, 1}, kind::wall(Sprayed), u, .845f, u + .25f, .966f);
    }
}
void pitch(Yard& y) {
    const float w = y.t.w, d = y.t.d;
    const V3 chalk{.56f, .52f, .46f};
    auto stroke = [&](float x0, float z0, float x1, float z1) { // in short lengths, so it lies on the ground
        const float L = std::hypot(x1 - x0, z1 - z0);
        const int n = std::max(1, int(L / 3));
        const float ox = (z1 - z0) / L * .06f, oz = -(x1 - x0) / L * .06f;
        for (int i = 0; i < n; ++i) {
            const float a = float(i) / float(n), c = float(i + 1) / float(n), ax = mix(x0, x1, a), az = mix(z0, z1, a),
                        cx = mix(x0, x1, c), cz = mix(z0, z1, c);
            y.b.face(y.on(ax + ox, az + oz, .035f), y.on(cx + ox, cz + oz, .035f), y.on(cx - ox, cz - oz, .035f),
                     y.on(ax - ox, az - oz, .035f), chalk);
            y.b.face(y.on(cx + ox, cz + oz, .035f), y.on(ax + ox, az + oz, .035f), y.on(ax - ox, az - oz, .035f),
                     y.on(cx - ox, cz - oz, .035f), chalk);
        }
    };
    stroke(-w, -d, w, -d);
    stroke(-w, d, w, d);
    stroke(-w, -d, -w, d);
    stroke(w, -d, w, d);
    stroke(-w, 0, w, 0);
    for (int i = 0; i < 14; ++i) {
        const float a = .4488f * float(i), c = a + .4488f;
        stroke(2 * std::cos(a), 2 * std::sin(a), 2 * std::cos(c), 2 * std::sin(c));
    }
    for (float s : {-1.f, 1.f}) { // two poles and a bar are enough for a goal
        const V3 l = y.on(-1.6f, s * d, 0), r = y.on(1.6f, s * d, 0), up{0, 1.9f, 0};
        y.b.tube(l, l + up, .05f, .05f, chalk, 5);
        y.b.tube(r, r + up, .05f, .05f, chalk, 5);
        y.b.tube(l + up, r + up, .05f, .05f, chalk, 5);
    }
    y.site.out.lamps.push_back({y.on(w, 0, 4.5f), {1, .80f, .52f}, 4.6f, y.t.o.y});
    y.b.tube(y.on(w + .5f, 0, 0), y.on(w + .5f, 0, 4.7f), .07f, .05f, kSteel, 5);
    if (!y.site.full())
        return;
    for (int i = 0; i < 6; ++i) {
        const float x = (y.r() - .5f) * 1.6f * w, z = (y.r() - .5f) * 1.6f * d;
        y.person(x, z, x * -.4f + 2 * (y.r() - .5f), z + (z > 0 ? -7.f : 7.f), Person::Walks, .82f + .2f * y.r());
    }
    for (int i = 0; i < 3; ++i)
        y.person(-w - 1.2f, -4 + 2.2f * float(i), 0, 0, i == 1 ? Person::Sits : Person::Stands);
}
void mango(Yard& y) { // broad and dark, with a bench in its shade
    const float h = y.t.h, R = h * .62f;
    const V3 leaf{.030f, .070f, .022f}, foot = y.t.o;
    y.b.tube(foot - V3{0, .4f, 0}, foot + V3{0, h * .5f, 0}, .28f, .18f, kWood, y.site.full() ? 7 : 4);
    const int n = y.site.full() ? 12 : 7, m = y.site.full() ? 5 : 3;
    y.b.crown(foot + V3{0, h * .62f, 0}, R, h * .36f, leaf, n, m);
    if (!y.site.full())
        return;
    y.b.crown(y.f(R * .45f, h * .72f, R * .3f), R * .62f, h * .26f, leaf * 1.25f, 9, 4);
    y.b.crown(y.f(-R * .5f, h * .66f, -R * .2f), R * .58f, h * .25f, leaf * 1.1f, 9, 4);
    for (int i = 0; i < 7; ++i) {
        const float a = 6.28f * y.r();
        y.b.ball(foot + V3{std::cos(a) * R * .7f, h * (.42f + .1f * y.r()), std::sin(a) * R * .7f}, {.07f, .10f, .07f},
                 {.55f, .28f, .04f}, 5, 3);
    }
    const Frame seat{y.on(0, 1.3f, 0), y.f.x, y.f.y, y.f.z};
    y.b.block(seat, {-.9f, .40f, -.16f}, {.9f, .47f, .16f}, kWood * 1.6f);
    for (float x : {-.75f, .75f})
        y.b.block(seat, {x - .05f, 0, -.12f}, {x + .05f, .40f, .12f}, kWood);
    if (y.r.chance(.6f)) {
        y.person(-1.6f, 1.7f, 0, 0, Person::Sits);
        y.person(-.2f, 2.5f, 0, 0, Person::Stands);
    }
}
} // namespace
void addYard(Site& site, const Thing& t) {
    if (site.detail == Detail::Far)
        return;
    Yard y(site, t);
    switch (t.kind) {
    case ThingKind::Shed:
        return shed(y);
    case ThingKind::Container:
        return container(y);
    case ThingKind::Laundry:
        return laundry(y);
    case ThingKind::Tank:
        return tank(y);
    case ThingKind::Fence:
        return fence(y);
    case ThingKind::Pitch:
        return pitch(y);
    case ThingKind::Mango:
        return mango(y);
    default:
        return;
    }
}
