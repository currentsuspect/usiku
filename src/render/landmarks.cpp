#include "world/landmarks.hpp"

#include "render/facades.hpp"
#include "render/tilemesh.hpp"
// The things each named place is known by. Their big shapes are drawn at every distance, the small ones close by.
namespace {
using namespace face;
constexpr float kSpan = 12.8f, kDeep = 6; // how far foundations reach down on a slope
const V3 kSteel{.10f, .095f, .09f}, kWood{.095f, .060f, .040f}, kDark{.030f, .027f, .030f}, kWhite{.62f, .58f, .52f},
    kRust{.26f, .10f, .045f}, kRed{.46f, .06f, .035f};
struct Dice {
    uint32_t s;
    float operator()() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s & 0xffffff) / 16777216.f;
    }
};
struct Work {
    Site& site;
    const Thing& t;
    Builder& b;
    Frame f;
    Dice r{977};
    bool full, far;
    Work(Site& s, const Thing& thing) : site(s), t(thing), b(s.b), full(s.full()), far(s.detail == Detail::Far) {
        f.o = t.o;
        f.z = {std::sin(t.face), 0, std::cos(t.face)};
        f.x = {f.z.z, 0, -f.z.x};
    }
    V3 on(float x, float z, float lift) const {
        V3 p = f(x, 0, z);
        p.y = site.world.height(p.x, p.z) + lift;
        return p;
    }
    void side(float x0, float z0, float x1, float z1, float y0, float y1, int layer, V3 tint) {
        const float wide = std::hypot(x1 - x0, z1 - z0) / kSpan;
        b.face(f(x0, y0, z0), f(x1, y0, z1), f(x1, y1, z1), f(x0, y1, z0), tint, kind::wall(layer), 0,
               1 - (y1 - y0) / kSpan, wide, 1);
    }
    void hall(float x0, float z0, float x1, float z1, float y0, float y1, int layer, V3 tint) {
        side(x0, z1, x1, z1, y0, y1, layer, tint);
        side(x1, z1, x1, z0, y0, y1, layer, tint);
        side(x1, z0, x0, z0, y0, y1, layer, tint);
        side(x0, z0, x0, z1, y0, y1, layer, tint);
        b.face(f(x0, y1, z1), f(x1, y1, z1), f(x1, y1, z0), f(x0, y1, z0), tint * .3f);
    }
    int round(int many) const { return far ? 5 : full ? many : many / 2 + 2; }
    void person(float x, float z, float x1, float z1, Person::Pose pose) {
        Person p;
        p.a = on(x, z, 0);
        p.b = on(x1, z1, 0);
        p.pose = pose;
        p.seed = 100 * r();
        p.face = 6.28f * r();
        site.out.people.push_back(p);
    }
    void lamp(V3 p, V3 c, float size) { site.out.lamps.push_back({p, {c.x, c.y, c.z}, size, t.o.y}); }
};
void tower(Work& w) { // three steps up and a needle: the tallest thing in the country
    const float step[][3] = {{13, 0, 92}, {10, 92, 134}, {7, 134, 154}};
    const V3 neon{.35f, 1.15f, 1.1f};
    w.hall(-13, -13, 13, 13, -kDeep, 0, Concrete, {.5f, .5f, .5f});
    for (auto& s : step) {
        const float e = s[0], y = s[2];
        w.hall(-e, -e, e, e, s[1], y, Curtain, {1.05f, 1.02f, 1});
        w.b.block(w.f, {-e - .25f, y - 1.1f, -e - .25f}, {e + .25f, y + .3f, e + .25f}, neon, kind::Lit);
        for (float a : {-1.f, 1.f})
            for (float c : {-1.f, 1.f}) // a line of light up every corner
                w.b.block(w.f, {a * e - .3f, s[1], c * e - .3f}, {a * e + .3f, y, c * e + .3f}, neon * .8f, kind::Lit);
        w.lamp(w.f(0, y, e), {.30f, .84f, .80f}, w.far ? 7.f : 9.f);
    }
    w.b.tube(w.f(0, 154, 0), w.f(0, 172, 0), .7f, .12f, kSteel, 5);
    w.lamp(w.f(0, 172, 0), {1, .10f, .06f}, 4);
    w.side(-13, 13.05f, 13, 13.05f, 0, 5, ShopsOpen, {1, 1, 1});
}
void factory(Work& w) { // a long white withering shed under green iron, and the chimney you smell before you see
    const V3 green{.30f, .85f, .50f};
    w.hall(-24, -8, 16, 8, -kDeep, 11, Shutters, {1.35f, 1.35f, 1.30f});
    for (int i = 0; i < 4; ++i) { // saw-tooth roof
        const float x0 = -24 + 10 * float(i), x1 = x0 + 10;
        w.b.face(w.f(x0, 11, 8.6f), w.f(x1, 14.5f, 8.6f), w.f(x1, 14.5f, -8.6f), w.f(x0, 11, -8.6f), green,
                 kind::wall(Iron), 0, 0, .8f, 1.3f);
        w.b.face(w.f(x1, 11, 8.6f), w.f(x1, 11, -8.6f), w.f(x1, 14.5f, -8.6f), w.f(x1, 14.5f, 8.6f), V3{1, .72f, .34f},
                 kind::Lit);
        for (float z : {8.6f, -8.6f})
            w.b.triangle(w.f(x0, 11, z), w.f(x1, 11, z), w.f(x1, 14.5f, z), kWhite);
    }
    const V3 brick{.27f, .085f, .05f};
    w.b.tube(w.f(21, -kDeep, 2), w.f(21, 27, 2), 1.7f, 1.05f, brick, w.round(12));
    for (float y : {21.f, 23.5f})
        w.b.tube(w.f(21, y, 2), w.f(21, y + 1.1f, 2), 1.29f, 1.25f, kWhite, w.round(12));
    w.site.out.fires.push_back(w.f(21, 26.5f, 2));
    for (float x : {-16.f, -4.f, 8.f}) { // three loading doors under one long awning
        w.b.block(w.f, {x - 2, -kDeep, 7.9f}, {x + 2, 3.4f, 8.12f}, {.045f, .15f, .09f});
        w.b.block(w.f, {x - .06f, -kDeep, 8.1f}, {x + .06f, 3.4f, 8.18f}, kDark);
    }
    w.b.face(w.f(-22, 3.8f, 11), w.f(14, 3.8f, 11), w.f(14, 4.7f, 8), w.f(-22, 4.7f, 8), green, kind::wall(Iron), 0, 0,
             2.8f, .25f);
    w.b.face(w.f(14, 3.8f, 11), w.f(-22, 3.8f, 11), w.f(-22, 4.7f, 8), w.f(14, 4.7f, 8), kDark);
    if (!w.full)
        return;
    for (float x = -21.8f; x < 14.5f; x += 7.12f)
        w.b.tube(w.on(x, 10.8f, -.3f), w.f(x, 3.85f, 10.8f), .08f, .08f, kSteel, 5);
    w.lamp(w.f(-4, 3.4f, 9.5f), {1, .66f, .30f}, 5);
    for (int i = 0; i < 9; ++i) { // sacks and crates at the loading door
        const float x = -14 + 1.15f * float(i % 5) + .3f * float(i / 5);
        w.b.ball(w.on(x, 9.6f, .3f + .55f * float(i / 5)), {.55f, .34f, .42f}, {.34f, .26f, .15f}, 7, 4);
    }
    for (int i = 0; i < 5; ++i)
        w.person(-10 + 4 * float(i), 11 + 2 * w.r(), -6 + 3 * float(i), 12, i % 2 ? Person::Walks : Person::Stands);
}
void salt(Work& w) { // hills of it, a belt that built them, and a shed
    const V3 white{.80f, .78f, .76f};
    const float heap[][4] = {{-14, 0, 6.8f, 7.2f}, {-1, 2, 7.4f, 8.2f}};
    for (auto& h : heap) {
        w.b.tube(w.f(h[0], -1.5f, h[1]), w.f(h[0], h[3] * .55f, h[1]), h[2] * 1.12f, h[2] * .46f, white, w.round(14));
        w.b.tube(w.f(h[0], h[3] * .55f, h[1]), w.f(h[0], h[3], h[1]), h[2] * .46f, .25f, white * 1.06f, w.round(14));
    }
    const V3 a = w.f(11, 1.2f, 1), c = w.f(-1, 9.4f, 2), across = w.f.z * .5f, up{0, .35f, 0};
    w.b.face(a + across, c + across, c + across + up, a + across + up, kRust);
    w.b.face(c - across, a - across, a - across + up, c - across + up, kRust);
    w.b.face(a - across + up, a + across + up, c + across + up, c - across + up, kDark);
    w.b.face(a + across, a - across, c - across, c + across, kDark);
    for (float s : {.3f, .62f}) {
        const V3 p = mix(a, c, s);
        for (float z : {-.9f, .9f})
            w.b.tube(V3{p.x, w.t.o.y - 1, p.z} + w.f.z * z, p + w.f.z * (z * .5f), .09f, .07f, kSteel, 4);
    }
    w.hall(9, -4, 21, 4, -3, 4.6f, Iron, {1.15f, 1.1f, 1.05f});
    w.b.face(w.f(8.6f, 4.6f, 4.4f), w.f(21.4f, 4.6f, 4.4f), w.f(21.4f, 6.4f, 0), w.f(8.6f, 6.4f, 0), {1.3f, .9f, .7f},
             kind::wall(Iron), 0, 0, 1, .4f);
    w.b.face(w.f(21.4f, 4.6f, -4.4f), w.f(8.6f, 4.6f, -4.4f), w.f(8.6f, 6.4f, 0), w.f(21.4f, 6.4f, 0), {1.3f, .9f, .7f},
             kind::wall(Iron), 0, 0, 1, .4f);
    if (!w.full)
        return;
    w.lamp(w.f(14, 3.2f, 5), {1, .75f, .42f}, 3);
    for (int i = 0; i < 4; ++i)
        w.person(-8 + 5 * float(i), 9 + w.r(), -6 + 5 * float(i), 9.6f, i % 2 ? Person::Walks : Person::Stands);
}
void lighthouse(Work& w) {
    const int n = w.round(14);
    w.b.tube(w.f(0, -kDeep, 0), w.f(0, 1, 0), 4, 3.8f, {.30f, .26f, .20f}, n);
    for (int i = 0; i < 5; ++i) { // white, red, white
        const float y0 = 1 + 4 * float(i), r0 = 2.9f - .22f * float(i);
        w.b.tube(w.f(0, y0, 0), w.f(0, y0 + 4, 0), r0, r0 - .22f, i & 1 ? kRed : kWhite, n);
    }
    w.b.tube(w.f(0, 21, 0), w.f(0, 21.4f, 0), 2.7f, 2.7f, kDark, n);
    w.b.tube(w.f(0, 21.4f, 0), w.f(0, 24, 0), 1.2f, 1.2f, {1.5f, 1.2f, .75f}, n, kind::Lit);
    w.b.tube(w.f(0, 24, 0), w.f(0, 26.4f, 0), 1.7f, .1f, kRed, n);
    w.lamp(w.f(0, 22.7f, 0), {1, .86f, .55f}, w.far ? 9.f : 12.f);
    if (!w.full)
        return;
    for (int i = 0; i < 14; ++i) { // the rail round the top
        const float a = .4488f * float(i), c = a + .4488f;
        const V3 p = w.f(2.6f * std::cos(a), 21.4f, 2.6f * std::sin(a)), up{0, 1, 0};
        w.b.tube(p, p + up, .035f, .035f, kDark, 3);
        w.b.tube(p + up, w.f(2.6f * std::cos(c), 22.4f, 2.6f * std::sin(c)), .035f, .035f, kDark, 3);
    }
    w.b.face(w.f(-.55f, 1, 2.93f), w.f(.55f, 1, 2.93f), w.f(.55f, 3.1f, 2.83f), w.f(-.55f, 3.1f, 2.83f),
             {.05f, .27f, .27f});
}
void engine(Work& w) { // the old steam engine that never left, with two of its wagons
    for (float z : {-.72f, .72f})
        w.b.block(w.f, {-24, -.3f, z - .05f}, {24, .12f, z + .05f}, kRust * .7f);
    if (w.full)
        for (int i = 0; i < 34; ++i)
            w.b.block(w.f, {-23.6f + 1.4f * float(i), -.3f, -1.25f}, {-23.2f + 1.4f * float(i), .03f, 1.25f}, kWood);
    const V3 paint{.085f, .11f, .075f};
    const int n = w.round(12);
    auto wheels = [&](float x0, float x1, int many, float r) {
        if (!w.far)
            for (int i = 0; i < many; ++i)
                for (float z : {-.8f, .8f}) {
                    const float x = mix(x0, x1, float(i) / float(std::max(1, many - 1)));
                    const float out = z > 0 ? .08f : -.08f;
                    const V3 in = w.f(x, r + .1f, z - out), rim = w.f(x, r + .1f, z + out);
                    w.b.tube(in, rim, r, r, kRust * .6f, n);
                    w.b.tube(rim, rim + w.f.z * (out * .1f), r, r * .80f, kRust * 1.5f, n);
                    w.b.tube(rim + w.f.z * (out * .1f), rim - w.f.z * (out * .5f), r * .80f, r * .24f, kDark, n);
                    w.b.tube(rim - w.f.z * (out * .5f), rim + w.f.z * out, r * .24f, .02f, kRust * 1.5f, n);
                }
    };
    w.b.block(w.f, {-22, .95f, -1.1f}, {-6, 1.35f, 1.1f}, kRed * .6f);
    w.b.tube(w.f(-21.6f, 2.35f, 0), w.f(-10.6f, 2.35f, 0), 1.05f, 1.05f, paint, n);
    w.b.ball(w.f(-21.6f, 2.35f, 0), {.35f, 1.0f, 1.0f}, kDark, n, 5);
    for (float x : {-19.f, -16.f, -13.f})
        w.b.tube(w.f(x, 2.35f, 0), w.f(x + .14f, 2.35f, 0), 1.09f, 1.09f, {.42f, .27f, .07f}, n); // brass bands
    w.b.tube(w.f(-20, 3.2f, 0), w.f(-20, 4.4f, 0), .26f, .42f, kDark, n);
    w.b.ball(w.f(-15, 3.4f, 0), {.45f, .5f, .45f}, {.42f, .27f, .07f}, n, 5);
    w.b.block(w.f, {-10.6f, 1.35f, -1.4f}, {-7, 4.0f, 1.4f}, paint);
    w.b.block(w.f, {-11, 4.0f, -1.6f}, {-6.6f, 4.2f, 1.6f}, kDark);
    for (float z : {-1.42f, 1.42f})
        w.b.block(w.f, {-9.8f, 2.7f, std::min(z, z * .98f)}, {-8, 3.6f, std::max(z, z * .98f)}, kDark, kind::Glass);
    wheels(-18.6f, -10.4f, 4, .78f);
    for (float x : {2.f, 15.5f}) {
        const V3 c = x < 5 ? V3{1.5f, .60f, .35f} : V3{.60f, .85f, 1.05f};
        w.hall(x - 6, -1.4f, x + 6, 1.4f, 1.0f, 3.7f, Iron, c);
        w.b.block(w.f, {x - 6.1f, .8f, -1.45f}, {x + 6.1f, 1.02f, 1.45f}, kDark);
        w.b.block(w.f, {x - 1.1f, 1.05f, 1.4f}, {x + 1.1f, 3.4f, 1.47f}, kDark);
        wheels(x - 4.6f, x + 4.6f, 4, .46f);
    }
    if (w.full) {
        w.lamp(w.f(2, 3, 2.6f), {1, .60f, .28f}, 2.6f);
        w.person(.4f, 2.4f, 0, 0, Person::Stands);
        w.person(-6, 3, 9, 3.4f, Person::Walks);
    }
}
void gate(Work& w) { // stone either side, a beam across, horns on top: beyond it the mountain begins
    const float e = w.t.w;
    for (float s : {-1.f, 1.f}) {
        const float x0 = s * e - 1.5f, x1 = s * e + 1.5f;
        w.hall(x0, -1.5f, x1, 1.5f, -kDeep, 7, Rubble, {.8f, .8f, .8f});
        w.b.block(w.f, {x0 - .25f, 7, -1.75f}, {x1 + .25f, 7.4f, 1.75f}, kDark);
        V3 last = w.f(s * e, 7.4f, 0);
        for (int i = 1; i <= 5; ++i) { // a great curved horn
            const float q = float(i) / 5;
            const V3 next = w.f(s * (e + 1.9f * std::sin(q * 2.4f)), 7.4f + 3.6f * q, 0);
            w.b.tube(last, next, .42f * (1.1f - q), .42f * (1.1f - q - .2f) + .03f, kWhite, w.round(7));
            last = next;
        }
        w.lamp(w.f(s * (e - 1.7f), 3.4f, 1.7f), {1, .50f, .18f}, 3);
        w.b.block(w.f, {s * (e - 1.6f) - .18f, 3, 1.4f}, {s * (e - 1.6f) + .18f, 3.6f, 1.75f}, {1.5f, .8f, .3f},
                  kind::Lit);
    }
    w.b.block(w.f, {-e, 5.5f, -.45f}, {e, 6.5f, .45f}, kWood * 1.5f);
    const V3 dye[] = {{.55f, .13f, .04f}, {.04f, .30f, .30f}, {.60f, .38f, .08f}};
    if (!w.far)
        for (int i = 0; i < 15; ++i) { // a painted border along it
            const float x = (float(i) - 7) * (e * 2 - 4) / 15, h = .42f;
            for (float z : {-.47f, .47f}) {
                const V3 m = w.f(x, 6, z);
                w.b.triangle(m - w.f.x * .45f, m + w.f.x * .45f, m + V3{0, h, 0}, dye[i % 3]);
                w.b.triangle(m - w.f.x * .45f, m + w.f.x * .45f, m - V3{0, h, 0}, dye[(i + 1) % 3]);
            }
        }
}
void thatched(Work& w, float x, float z, float r, float wall, float top) {
    const V3 foot = w.on(x, z, -.5f), up{0, 1, 0};
    const int n = w.round(11);
    if (wall > 0)
        w.b.tube(foot, foot + up * (wall + .5f), r, r, {.22f, .11f, .055f}, n);
    w.b.tube(foot + up * (wall + .35f), foot + up * (top + .5f), r * 1.35f, .08f, {.27f, .19f, .09f}, n);
}
void deck(Work& w) { // boards out over the edge, some shade, and somewhere to lean
    w.b.block(w.f, {-7, .15f, -5}, {7, .40f, 5}, kWood * 1.7f);
    for (float x : {-6.f, 0.f, 6.f})
        for (float z : {-4.6f, 4.6f})
            w.b.tube(w.f(x, -kDeep, z), w.f(x, .3f, z), .16f, .16f, kWood, 5);
    for (float x : {-5.6f, 5.6f})
        for (float z : {-3.8f, .4f})
            w.b.tube(w.f(x, .3f, z), w.f(x, 3, z), .13f, .11f, kWood, 5);
    const V3 straw{.27f, .19f, .09f},
        top = w.f(0, 5, -1.7f),
        e[4] = {w.f(-6.6f, 2.9f, 1.2f), w.f(6.6f, 2.9f, 1.2f), w.f(6.6f, 2.9f, -4.6f), w.f(-6.6f, 2.9f, -4.6f)};
    for (int i = 0; i < 4; ++i) {
        const V3 ridge = w.f.x * (i == 1 || i == 2 ? 3.4f : -3.4f), next = w.f.x * (i == 0 || i == 1 ? 3.4f : -3.4f);
        w.b.face(e[i], e[(i + 1) % 4], top + next, top + ridge, straw * (i & 1 ? .85f : 1.05f), kind::wall(Thatch), 0,
                 0, 1, .4f);
        w.b.face(e[(i + 1) % 4], e[i], top + ridge, top + next, straw * .3f);
    }
    if (!w.full)
        return;
    auto rail = [&](float x0, float z0, float x1, float z1) {
        const int n = int(std::hypot(x1 - x0, z1 - z0) / 1.4f);
        for (int i = 0; i <= n; ++i) {
            const float q = float(i) / float(n);
            w.b.tube(w.f(mix(x0, x1, q), .4f, mix(z0, z1, q)), w.f(mix(x0, x1, q), 1.4f, mix(z0, z1, q)), .045f, .045f,
                     kWood, 4);
        }
        for (float y : {.9f, 1.4f})
            w.b.tube(w.f(x0, y, z0), w.f(x1, y, z1), .05f, .05f, kWood * 1.5f, 4);
    };
    rail(-6.9f, -4.9f, 6.9f, -4.9f);
    rail(-6.9f, -4.9f, -6.9f, 4.9f);
    rail(6.9f, -4.9f, 6.9f, 4.9f);
    w.b.tube(w.f(3, .4f, -4), w.f(3, 1.5f, -4), .07f, .06f, kSteel, 6); // a telescope, a coin a look
    w.b.tube(w.f(3, 1.45f, -3.6f), w.f(3, 1.72f, -4.5f), .10f, .14f, {.06f, .28f, .28f}, 7);
    w.b.block(w.f, {-4, .4f, -1.4f}, {-1, .85f, -.9f}, kWood * 1.3f);
    w.lamp(w.f(0, 2.6f, -1.6f), {1, .62f, .28f}, 3);
}
void cow(Work& w, float x, float z, float turn, V3 coat) {
    const V3 fwd{std::sin(turn), 0, std::cos(turn)}, side{fwd.z, 0, -fwd.x}, up{0, 1, 0}, foot = w.on(x, z, 0);
    const Frame c{foot, side, up, fwd};
    auto& b = w.site.small;
    b.tube(c(0, 1.02f, -.80f), c(0, 1.05f, .05f), .30f, .36f, coat, 7);
    b.tube(c(0, 1.05f, .05f), c(0, 1.12f, .72f), .36f, .25f, coat, 7);
    b.ball(c(0, 1.02f, -.80f), {.30f, .30f, .30f}, coat, 7, 4);
    b.ball(c(0, 1.40f, .42f), {.16f, .16f, .18f}, coat * .9f, 6, 4); // the hump
    const bool eats = w.r() < .55f;
    const V3 poll = eats ? c(0, .62f, 1.18f) : c(0, 1.48f, 1.08f), nose = eats ? c(0, .22f, 1.42f) : c(0, 1.28f, 1.50f);
    b.tube(c(0, 1.12f, .66f), poll, .22f, .15f, coat, 6);
    b.tube(poll, nose, .15f, .09f, coat * .9f, 6);
    for (float s : {-1.f, 1.f}) { // horns as wide as the cow is long
        const V3 m = poll + side * (s * .42f) + up * .30f;
        b.tube(poll + side * (s * .08f), m, .055f, .045f, kWhite, 5);
        b.tube(m, poll + side * (s * .36f) + up * .85f, .045f, .012f, kWhite, 5);
        for (float q : {-.72f, .52f})
            b.tube(c(s * .19f, .95f, q), c(s * .19f, 0, q + .04f), .085f, .055f, coat * .75f, 5);
    }
    b.tube(c(0, 1.18f, -1.08f), c(.04f, .45f, -1.16f), .03f, .045f, coat * .6f, 4);
}
void boma(Work& w) { // thorn all the way round but for one gap, three houses, and everybody's wealth inside
    thatched(w, -9, -9, 2.6f, 1.9f, 4);
    thatched(w, 0, -12, 2.6f, 1.9f, 4);
    thatched(w, 9, -9, 2.6f, 1.9f, 4);
    const int n = w.far ? 14 : 34;
    for (int i = 0; i < n; ++i) {
        const float a = 6.2831853f * float(i) / float(n);
        if (std::cos(a - 1.5708f) > .965f) // the way in faces the road
            continue;
        const V3 p = w.on(18 * std::cos(a), 18 * std::sin(a), .35f);
        w.b.crown(p, 1.3f + .4f * w.r(), .5f, {.075f, .058f, .036f}, w.full ? 7 : 4, 2);
        for (int j = 0; j < (w.full ? 9 : 3); ++j) { // cut branches, all points
            const float c = 6.2831853f * w.r(), lean = .5f + 1.1f * w.r(), up = .9f + .8f * w.r();
            const V3 d{std::cos(c), 0, std::sin(c)}, s{-d.z, 0, d.x}, at = p + d * (.5f * w.r());
            w.b.triangle(at - s * .16f, at + s * .16f, at + d * lean + V3{0, up, 0},
                         V3{.17f, .125f, .075f} * (.6f + .7f * w.r()));
        }
    }
    if (!w.full)
        return;
    const V3 coat[] = {{.20f, .075f, .035f}, {.36f, .30f, .22f}, {.06f, .045f, .04f}, {.30f, .16f, .08f}};
    for (int i = 0; i < 13; ++i) {
        const float a = 2.4f * float(i), q = 3 + 2.6f * std::sqrt(float(i));
        cow(w, q * std::cos(a), 1.5f + q * .75f * std::sin(a), 6.28f * w.r(), coat[size_t(w.r() * 3.99f)]);
    }
    w.lamp(w.on(0, -8.5f, 1), {1, .48f, .16f}, 2.4f);
    w.site.out.fires.push_back(w.on(0, -8, 0));
    w.person(-1.6f, -7.4f, 0, 0, Person::Sits);
    w.person(1.4f, -7.2f, 0, 0, Person::Sits);
    w.person(4, 12, -4, 13, Person::Walks);
    w.person(7, 6, 0, 0, Person::Stands);
}
void windpump(Work& w) { // the one tap, and what lifts the water to it
    const V3 top = w.f(-7, 12, 0);
    for (float x : {-1.4f, 1.4f})
        for (float z : {-1.4f, 1.4f})
            w.b.tube(w.f(-7 + x, -2, z), top + w.f.x * (x * .1f) + w.f.z * (z * .1f), .07f, .05f, kSteel * 1.4f, 4);
    if (!w.far)
        for (int i = 1; i < 5; ++i) {
            const float y = 2.2f * float(i), e = 1.4f * (1 - y / 13);
            for (float s : {-1.f, 1.f}) {
                w.b.tube(w.f(-7 - e, y, s * e), w.f(-7 + e, y, s * e), .03f, .03f, kSteel, 3);
                w.b.tube(w.f(-7 + s * e, y, -e), w.f(-7 + s * e, y, e), .03f, .03f, kSteel, 3);
            }
        }
    const V3 hub = top + w.f.z * .5f;
    for (int i = 0; i < 12; ++i) { // sails of bent tin
        const float a = .5236f * float(i), c = a + .30f;
        const V3 p = w.f.x * std::cos(a) + V3{0, std::sin(a), 0}, q = w.f.x * std::cos(c) + V3{0, std::sin(c), 0};
        w.b.triangle(hub + p * .35f, hub + p * 2, hub + q * 2 + w.f.z * .15f, i & 1 ? kWhite : kRed);
    }
    w.b.tube(top, top - w.f.z * 2, .04f, .04f, kSteel, 3);
    w.b.triangle(top - w.f.z * 1.6f, top - w.f.z * 3 + V3{0, .7f, 0}, top - w.f.z * 3 - V3{0, .7f, 0}, kRed);
    w.b.tube(w.f(0, -2, -2), w.f(0, 1.9f, -2), 1.8f, 1.8f, {.30f, .24f, .18f}, w.round(14));
    w.b.tube(w.f(0, 1.9f, -2), w.f(0, 1.905f, -2), 1.6f, .02f, {.05f, .13f, .15f}, w.round(14));
    w.hall(4.6f, -3, 11.4f, 3, -3, 3.3f, Plaster, {1.25f, 1.05f, .85f});
    w.b.block(w.f, {4.4f, 3.3f, -3.2f}, {11.6f, 3.6f, 3.2f}, {.30f, .19f, .11f});
    w.b.face(w.f(7.4f, 0, 3.03f), w.f(8.5f, 0, 3.03f), w.f(8.5f, 2.1f, 3.03f), w.f(7.4f, 2.1f, 3.03f),
             {.04f, .24f, .30f});
    if (w.full) {
        w.lamp(w.f(8, 2.5f, 4), {1, .60f, .26f}, 2.6f);
        w.person(1.2f, .6f, 0, 0, Person::Stands);
        w.person(6, 4.2f, 0, 0, Person::Sits);
    }
}
/// A door off a car, hung on a wall: x and y are its lower corner.
void carDoor(Work& w, float x, float y, float z, V3 paint, bool turned) {
    const float W = 1.22f, sill = .66f, top = 1.16f;
    const Frame g{turned ? w.f(x + W, y, z) : w.f(x, y, z), turned ? w.f.x * -1.f : w.f.x, w.f.y, w.f.z};
    auto slab = [&](float x0, float y0, float x1, float y1, float out, V3 c, float k) {
        const V3 a = g(x0, y0, out), b = g(x1, y0, out), c1 = g(x1, y1, out), d = g(x0, y1, out);
        turned ? w.b.face(b, a, d, c1, c, k) : w.b.face(a, b, c1, d, c, k);
    };
    slab(0, 0, W, sill, .09f, paint, kind::Gloss);
    if (w.far)
        return;
    const V3 a = g(.02f, sill, .09f), b = g(W, sill, .09f), c = g(W, top, .09f), d = g(.40f, top, .09f);
    turned ? w.b.face(b, a, d, c, paint * .75f, kind::Gloss) : w.b.face(a, b, c, d, paint * .75f, kind::Gloss);
    const V3 e = g(.17f, sill + .05f, .10f), h = g(W - .08f, sill + .05f, .10f), i = g(W - .08f, top - .07f, .10f),
             j = g(.44f, top - .07f, .10f);
    const V3 glass{.035f, .045f, .065f};
    turned ? w.b.face(h, e, j, i, glass, kind::Gloss) : w.b.face(e, h, i, j, glass, kind::Gloss);
    if (!w.full)
        return;
    slab(.04f, .30f, W - .04f, .325f, .10f, paint * .35f, kind::Plain); // the crease
    slab(W - .27f, sill - .13f, W - .07f, sill - .085f, .12f, {.55f, .52f, .48f}, kind::Gloss);
}
void tyres(Work& w, float x, float z, int many) {
    for (int i = 0; i < many; ++i) {
        const float y = .04f + .21f * float(i) + w.on(x, z, 0).y - w.t.o.y, dx = .05f * (w.r() - .5f);
        w.b.tube(w.f(x + dx, y, z), w.f(x + dx, y + .19f, z), .33f, .33f, kDark, w.round(12));
        w.b.tube(w.f(x + dx, y + .19f, z), w.f(x + dx, y + .195f, z), .31f, .17f, kDark * 1.8f, w.round(12));
    }
}
void hanging(Work& w, float x, float y, float z) { // a tin shade on a wire
    w.b.tube(w.f(x, y, z), w.f(x, y + 1.3f, z), .015f, .015f, kDark, 3);
    w.b.tube(w.f(x, y, z), w.f(x, y + .28f, z), .40f, .07f, {.05f, .24f, .24f}, w.round(12));
    w.b.ball(w.f(x, y - .02f, z), {.12f, .10f, .12f}, {2.2f, 1.6f, .85f}, 6, 4, kind::Lit);
    w.lamp(w.f(x, y - .1f, z), {1, .68f, .32f}, 3.4f);
}
/// Everything that has been put down in there for a minute, and stayed.
void clutter(Work& w, float left, float back) {
    const V3 oil{.035f, .030f, .030f},
        tin[] = {{.52f, .055f, .035f}, {.60f, .36f, .04f}, {.05f, .28f, .30f}, {.55f, .50f, .40f}, {.10f, .22f, .07f}};
    const float stain[][3] = {{4.1f, .4f, .75f},  {4.9f, 2.3f, .40f},  {.1f, -2.4f, .60f},
                              {2.6f, 5.6f, .50f}, {6.2f, -5.0f, .45f}, {-1.9f, 2.6f, .35f}};
    for (auto& s : stain) {
        V3 rim[9];
        for (int i = 0; i < 9; ++i) {
            const float a = .69813f * float(i), r = s[2] * (.6f + .6f * w.r());
            rim[i] = w.on(s[0] + r * std::cos(a), s[1] + r * std::sin(a) * .8f, .10f);
        }
        for (int i = 0; i < 9; ++i)
            w.b.triangle(w.on(s[0], s[1], .10f), rim[i], rim[(i + 1) % 9], oil);
    }
    // Two shelves of tins behind the lift
    for (float y : {1.55f, 2.25f}) {
        w.b.block(w.f, {-2.9f, y, back}, {1.9f, y + .05f, back + .34f}, kWood * 1.8f);
        for (float x = -2.7f; x < 1.7f; x += .24f + .30f * w.r()) {
            const float h = .16f + .16f * w.r();
            const V3 c = tin[int(w.r() * 4.99f)];
            w.b.tube(w.f(x, y + .05f, back + .17f), w.f(x, y + .05f + h, back + .17f), .085f, .085f, c, 8);
            w.b.tube(w.f(x, y + .05f + h, back + .17f), w.f(x, y + .06f + h, back + .17f), .085f, .06f, kWhite * .6f,
                     8);
        }
    }
    // Belts, tubes and a hub cap or two on nails along the wall of the office
    for (int i = 0; i < 9; ++i) {
        const float z = -5.4f + 1.15f * float(i), y = 2.05f + .5f * w.r(), r = .17f + .15f * w.r();
        const bool cap = i % 4 == 2;
        const V3 m = w.f(left + .07f, y, z);
        if (cap) {
            w.b.tube(w.f(left + .02f, y, z), w.f(left + .09f, y, z), .20f, .17f, {.50f, .47f, .42f}, 12, kind::Gloss);
            w.b.tube(w.f(left + .09f, y, z), w.f(left + .11f, y, z), .17f, .02f, {.30f, .29f, .27f}, 12, kind::Gloss);
            continue;
        }
        for (int k = 0; k < 10; ++k) {
            auto at = [&](int n) {
                const float a = .6283f * float(n);
                return m + w.f.z * (r * .7f * std::cos(a)) + V3{0, r * 1.25f * std::sin(a), 0};
            };
            w.b.tube(at(k), at(k + 1), .022f, .022f, i & 1 ? kDark : kRust * .6f, 4);
        }
    }
    // An engine hanging from a hoist, out of the way of everybody but her
    const V3 foot = w.on(9.7f, -3.0f, 0), top = foot + V3{0, 2.0f, 0};
    for (float z : {-.55f, .55f})
        w.b.tube(foot + w.f.z * z, top, .05f, .05f, {.60f, .36f, .04f}, 5);
    w.b.tube(top, top - w.f.x * .9f + V3{0, .15f, 0}, .05f, .045f, {.60f, .36f, .04f}, 5);
    const Frame g{top - w.f.x * .85f - V3{0, 1.15f, 0}, w.f.x, w.f.y, w.f.z};
    w.b.tube(g(0, .5f, 0), g(0, 1.25f, 0), .015f, .015f, kDark, 3);
    w.b.block(g, {-.22f, -.20f, -.34f}, {.22f, .22f, .34f}, {.20f, .20f, .21f}, kind::Gloss);
    w.b.block(g, {-.15f, .22f, -.31f}, {.15f, .38f, .31f}, kRed, kind::Gloss);
    w.b.tube(g(0, -.02f, .34f), g(0, -.02f, .42f), .15f, .15f, kSteel, 10);
    for (int i = 0; i < 4; ++i)
        w.b.tube(g(-.22f, .10f, -.24f + .16f * float(i)), g(-.38f, -.08f, -.24f + .16f * float(i)), .035f, .035f, kRust,
                 5);
    // A calendar from a tyre shop, on the wrong month
    w.b.block(w.f, {8.05f, 1.55f, back}, {8.75f, 2.55f, back + .02f}, kWhite);
    w.b.block(w.f, {8.10f, 2.02f, back}, {8.70f, 2.50f, back + .03f}, tin[2]);
    for (int i = 0; i < 12; ++i)
        w.b.block(w.f, {8.13f + .15f * float(i % 4), 1.62f + .12f * float(i / 4), back},
                  {8.21f + .15f * float(i % 4), 1.69f + .12f * float(i / 4), back + .03f}, i == 6 ? kRed : kDark);
    for (int i = 0; i < 3; ++i) { // and cans, one of them for the lamp nobody has any more
        const float x = 2.75f + .42f * float(i);
        const V3 a = w.on(x, back + .55f, 0);
        const Frame c{a, w.f.x, w.f.y, w.f.z};
        w.b.block(c, {-.16f, 0, -.10f}, {.16f, .44f, .10f}, tin[size_t(i)]);
        w.b.tube(c(.09f, .44f, 0), c(.13f, .52f, 0), .03f, .025f, kDark, 5);
    }
}
/// Mama Wanjiru's. The wall by the bay is made of doors, one from every car that came in dead and drove out.
void hersGarage(Work& w) {
    const V3 wall{1.25f, 1.02f, .74f}, floor{.17f, .145f, .12f}, teal{.045f, .20f, .21f}, yellow{.62f, .38f, .05f};
    const float D = 8, L = -11.1f, M = -3.3f, R = 11.1f, H = 6.3f;
    auto panel = [&](float x0, float x1, float y0, float y1, float z, float v0, float v1) {
        w.b.face(w.f(x0, y0, z), w.f(x1, y0, z), w.f(x1, y1, z), w.f(x0, y1, z), {1.25f, 1.25f, 1.25f},
                 kind::wall(Hers), 0, v0, 1, v1);
    };
    w.hall(L, -D, M, D, -kDeep, 0, Concrete, {.7f, .65f, .6f});
    w.side(R, D, R, -D, -kDeep, 0, Concrete, {.7f, .65f, .6f}); // no lid over the bay: its floor is the ground
    w.side(R, -D, M, -D, -kDeep, 0, Concrete, {.7f, .65f, .6f});
    w.hall(L, -D, M, D, 0, 5.2f, Plaster, wall);
    w.side(R, D, R, -D, 0, H, Plaster, wall); // outside: right, back
    w.side(R, -D, M, -D, 0, 5.2f, Plaster, wall);
    auto inside = [&](float x0, float z0, float x1, float z1) { // limewash, and green to the height of a greasy hand
        const float cut[] = {-.4f, 1.25f, 1.33f, H};
        const V3 c[] = {teal * 1.5f, yellow, {.74f, .55f, .35f}};
        for (int i = 0; i < 3; ++i)
            w.b.face(w.f(x0, cut[i], z0), w.f(x1, cut[i], z1), w.f(x1, cut[i + 1], z1), w.f(x0, cut[i + 1], z0), c[i]);
    };
    inside(R - .5f, -D, R - .5f, D);
    inside(M, -D + .35f, R, -D + .35f);
    inside(M + .02f, D, M + .02f, -D);
    w.b.block(w.f, {R - .5f, -.4f, D - .5f}, {R, H, D + .02f}, teal); // the post at the end of the bay
    for (int j = 0; j < 9; ++j) // the floor lies on the ground, or the wheels would sink into it
        for (int i = 0; i < 6; ++i) {
            const float x0 = mix(M, R, float(i) / 6), x1 = mix(M, R, float(i + 1) / 6), z1 = 9 - 1.889f * float(j),
                        z0 = z1 - 1.889f;
            w.b.face(w.on(x0, z1, .05f), w.on(x1, z1, .05f), w.on(x1, z0, .05f), w.on(x0, z0, .05f), floor);
        }
    // The roof: iron, and open rafters under it
    const V3 iron{1.05f, .62f, .45f};
    w.b.face(w.f(M, H + .9f, D + .9f), w.f(R + .4f, H + .9f, D + .9f), w.f(R + .4f, H - .4f, -D - .3f),
             w.f(M, H - .4f, -D - .3f), iron, kind::wall(Iron), 0, 0, 1.2f, 1.3f);
    w.b.face(w.f(R + .4f, H + .8f, D + .9f), w.f(M, H + .8f, D + .9f), w.f(M, H - .5f, -D - .3f),
             w.f(R + .4f, H - .5f, -D - .3f), {.13f, .085f, .055f});
    // Her name over the bay
    w.b.block(w.f, {M, 4.15f, D - .15f}, {R, H + .75f, D + .10f}, teal);
    panel(M + .15f, M + 4.95f, 4.95f, 6.85f, D + .13f, 0, 150 / 512.f);
    panel(M + 5.05f, R - .15f, 4.95f, 6.85f, D + .13f, 150 / 512.f, 300 / 512.f);
    panel(M + .15f, R - .15f, 4.22f, 4.90f, D + .13f, 302 / 512.f, 388 / 512.f);
    // Doors, three rows of them
    const V3 paint[] = {{.52f, .055f, .035f}, {.60f, .36f, .04f}, {.04f, .25f, .27f}, {.55f, .50f, .40f},
                        {.05f, .09f, .27f},   {.23f, .06f, .25f}, {.10f, .22f, .07f}, {.60f, .19f, .04f}};
    int last = -1;
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 6; ++i) {
            const float x = L + .10f + 1.27f * float(i), y = .12f + 1.25f * float(j);
            if (j < 2 && (i == 2 || i == 3))
                continue;                                               // the way into the office
            if ((j == 1 && (i == 1 || i == 4)) || (j == 2 && i == 1)) { // kept free for yours: see Street::home
                w.b.block(w.f, {x + .03f, y, D}, {x + 1.19f, y + 1.14f, D + .02f}, yellow * .8f);
                w.b.block(w.f, {x + .09f, y + .06f, D}, {x + 1.13f, y + 1.08f, D + .03f}, kDark * 1.5f);
                continue;
            }
            int k = int(w.r() * 7.99f);
            k = k == last ? (k + 3) % 8 : k;
            last = k;
            carDoor(w, x, y, D, paint[k], ((i + j) & 1) != 0);
        }
    w.b.block(w.f, {-8.40f, 0, D}, {-6.05f, 2.5f, D + .06f}, teal);
    w.b.block(w.f, {-8.25f, 0, D + .05f}, {-7.25f, 2.3f, D + .10f}, yellow);
    w.b.face(w.f(-7.1f, 1.05f, D + .09f), w.f(-6.2f, 1.05f, D + .09f), w.f(-6.2f, 2.25f, D + .09f),
             w.f(-7.1f, 2.25f, D + .09f), {.80f, .42f, .13f}, kind::Lit);
    w.b.block(w.f, {-6.68f, 1.05f, D + .08f}, {-6.62f, 2.25f, D + .12f}, teal);
    w.b.block(w.f, {-7.1f, 1.72f, D + .08f}, {-6.2f, 1.77f, D + .12f}, teal);
    // Your room upstairs, with a light on and a place to stand
    const float U = 5.2f, T = 8.5f, F = 5.6f;
    w.hall(L, -2, M, F, U, T, Plaster, {.60f, .95f, .92f});
    w.b.block(w.f, {L - .25f, T, -2.3f}, {M + .25f, T + .16f, F + .9f}, kRust);
    w.b.face(w.f(M + .25f, T, F + .9f), w.f(L - .25f, T, F + .9f), w.f(L - .25f, T, -2.3f), w.f(M + .25f, T, -2.3f),
             kDark * 2);
    w.b.block(w.f, {L - .1f, U - .02f, -D}, {M + .1f, U + .16f, D + .75f}, {.32f, .27f, .21f}); // its floor
    w.b.face(w.f(-10.4f, U + .9f, F + .03f), w.f(-7.8f, U + .9f, F + .03f), w.f(-7.8f, U + 2.4f, F + .03f),
             w.f(-10.4f, U + 2.4f, F + .03f), {.80f, .40f, .12f}, kind::Lit);
    for (float x : {-10.45f, -9.13f, -7.82f})
        w.b.block(w.f, {x, U + .86f, F}, {x + .07f, U + 2.44f, F + .08f}, kWood);
    for (float y : {.84f, 2.38f})
        w.b.block(w.f, {-10.45f, U + y, F}, {-7.75f, U + y + .07f, F + .08f}, kWood);
    for (float x : {-10.38f, -8.32f}) // curtains somebody left you
        w.b.block(w.f, {x, U + .92f, F + .02f}, {x + .5f, U + 2.38f, F + .05f}, {.48f, .07f, .05f});
    w.b.block(w.f, {-6.6f, U + .16f, F}, {-5.5f, U + 2.4f, F + .06f}, yellow);
    w.lamp(w.f(-9.1f, U + 1.6f, F + .9f), {1, .62f, .28f}, 2.6f);
    for (float y : {.62f, 1.10f})
        w.b.tube(w.f(L, U + y, D + .65f), w.f(M, U + y, D + .65f), .035f, .035f, teal, 4);
    // The tank on the roof
    w.b.tube(w.f(8.6f, H + .3f, -3), w.f(8.6f, H + 2.1f, -3), .95f, .95f, kDark, w.round(14));
    w.b.tube(w.f(8.6f, H + 2.1f, -3), w.f(8.6f, H + 2.45f, -3), .95f, .28f, kDark, w.round(14));
    hanging(w, .6f, 3.75f, 2.2f);
    hanging(w, 6.8f, 3.75f, 2.2f);
    hanging(w, 3.7f, 3.75f, -4.4f);
    if (w.far)
        return;
    for (float x = M; x < R + .1f; x += 1.02f) // the shutter, pushed up as far as it goes
        w.b.block(w.f, {x, 3.62f, D - .30f}, {std::min(R - .5f, x + 1.0f), 4.2f, D - .22f}, {.16f, .17f, .17f});
    for (int i = 0; i < 13; ++i)
        w.b.tube(w.f(L + .65f * float(i), U + .1f, D + .65f), w.f(L + .65f * float(i), U + 1.1f, D + .65f), .022f,
                 .022f, teal, 3);
    // Her tea sign by the office door
    w.b.block(w.f, {-10.75f, -.2f, D + 1.5f}, {-9.35f, .95f, D + 1.58f}, kWood);
    panel(-10.7f, -9.4f, .30f, .90f, D + 1.60f, 392 / 512.f, 510 / 512.f);
    // Two posts and four arms: the lift
    for (float x : {-1.95f, 1.75f}) {
        w.b.block(w.f, {x - .16f, -.3f, -3.4f}, {x + .16f, 3.5f, -3.05f}, {.55f, .06f, .035f});
        for (float z : {-4.3f, -2.1f})
            w.b.tube(w.f(x, 1.42f, -3.2f), w.f(x * .45f, 1.46f, z), .06f, .05f, kSteel, 5);
    }
    // The pit, with a yellow line round it so nobody walks into it twice
    w.b.face(w.on(7.3f, 1.3f, .11f), w.on(8.3f, 1.3f, .11f), w.on(8.3f, -3.5f, .11f), w.on(7.3f, -3.5f, .11f),
             {.012f, .011f, .012f});
    for (float x : {7.16f, 8.3f})
        w.b.face(w.on(x, 1.44f, .115f), w.on(x + .14f, 1.44f, .115f), w.on(x + .14f, -3.64f, .115f),
                 w.on(x, -3.64f, .115f), yellow);
    for (float z : {-3.64f, 1.3f})
        w.b.face(w.on(7.16f, z + .14f, .115f), w.on(8.44f, z + .14f, .115f), w.on(8.44f, z, .115f),
                 w.on(7.16f, z, .115f), yellow);
    // The back wall: a bench, and every tool in its own painted outline
    const float B = -D + .38f;
    w.b.block(w.f, {2.4f, .86f, B}, {9.9f, .96f, B + .75f}, kWood * 2.2f);
    for (float x : {2.5f, 6.1f, 9.6f})
        w.b.block(w.f, {x, -.3f, B}, {x + .14f, .86f, B + .7f}, kWood * 1.4f);
    w.b.block(w.f, {2.6f, 1.35f, B}, {7.6f, 3.0f, B + .04f}, {.09f, .30f, .30f});
    for (int i = 0; i < 13; ++i) {
        const float x = 2.85f + .36f * float(i), l = .35f + .75f * w.r();
        w.b.block(w.f, {x, 2.8f - l, B + .05f}, {x + .06f, 2.8f, B + .08f}, {.42f, .40f, .37f}, kind::Gloss);
        w.b.block(w.f, {x - .05f, 2.68f, B + .05f}, {x + .11f, 2.82f, B + .09f}, i % 3 ? V3{.42f, .40f, .37f} : kRed,
                  kind::Gloss);
    }
    w.b.block(w.f, {8.3f, .96f, B + .15f}, {9.1f, 1.38f, B + .42f}, kRed); // the radio
    w.b.face(w.f(8.62f, 1.08f, B + .43f), w.f(9.04f, 1.08f, B + .43f), w.f(9.04f, 1.27f, B + .43f),
             w.f(8.62f, 1.27f, B + .43f), {1.5f, 1.0f, .4f}, kind::Lit);
    clutter(w, M, B);
    tyres(w, 10.0f, -5.4f, 6);
    tyres(w, 10.0f, -4.6f, 4);
    tyres(w, 10.1f, 6.5f, 3);
    tyres(w, -4.0f + 1.35f, 6.6f, 2);
    // The back seat of something, where you wait, and the flask
    w.b.block(w.f, {9.3f, -.10f, -1.2f}, {10.4f, .50f, 1.2f}, {.30f, .09f, .045f});
    w.b.block(w.f, {10.1f, .5f, -1.2f}, {10.45f, 1.15f, 1.2f}, {.36f, .11f, .055f});
    w.b.block(w.f, {9.5f, -.3f, 1.6f}, {10.2f, .5f, 2.3f}, kWood * 1.6f);
    w.b.tube(w.f(9.8f, .5f, 1.95f), w.f(9.8f, .86f, 1.95f), .085f, .075f, kRed, 8);
}
} // namespace
void addLandmark(Site& site, const Thing& t) {
    if (t.kind != ThingKind::Landmark)
        return;
    Work w(site, t);
    switch (landmarks()[t.seed].mark) {
    case Mark::Tower:
        return tower(w);
    case Mark::Factory:
        return factory(w);
    case Mark::Salt:
        return salt(w);
    case Mark::Light:
        return lighthouse(w);
    case Mark::Engine:
        return engine(w);
    case Mark::Gate:
        return gate(w);
    case Mark::Deck:
        return deck(w);
    case Mark::Boma:
        return boma(w);
    case Mark::Windpump:
        return windpump(w);
    case Mark::Garage:
        return hersGarage(w);
    }
}
