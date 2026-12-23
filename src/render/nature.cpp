#include "render/tilemesh.hpp"
namespace {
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
void acacia(Site& site, const Thing& t, Dice& r) {
    Builder& b = site.b;
    const float H = t.h, R = 2.9f + 2.4f * r();
    const V3 bark{.075f, .055f, .040f}, leaf{.060f, .090f, .030f}, o = t.o;
    const V3 fork{o.x + r() - .5f, o.y + H * .55f, o.z + r() - .5f};
    if (!site.full()) {
        b.tube(o - V3{0, .4f, 0}, {fork.x, o.y + H * .95f, fork.z}, .22f, .12f, bark, 3);
        b.crown({fork.x, o.y + H, fork.z}, R * 1.15f, 1.3f, leaf, 8, 3);
        return;
    }
    b.tube(o - V3{0, .4f, 0}, fork, .24f, .17f, bark, 6);
    for (int k = 0; k < 4; ++k) {
        const float a = 1.6f * float(k) + r();
        b.tube(fork, {fork.x + std::cos(a) * R * .55f, o.y + H * .97f, fork.z + std::sin(a) * R * .55f}, .11f, .04f,
               bark, 4);
    }
    b.crown({fork.x, o.y + H, fork.z}, R, 1.15f, leaf, 14, 5);
    b.crown({fork.x + R * .42f, o.y + H + .55f, fork.z - R * .25f}, R * .55f, .85f, leaf * 1.25f, 10, 4);
    b.crown({fork.x - R * .45f, o.y + H + .35f, fork.z + R * .3f}, R * .5f, .75f, leaf * 1.12f, 10, 4);
}
/// Leaves as long bent blades from one point.
void blades(Builder& b, V3 from, int count, int parts, float length, float width, float lift, float fall, V3 col,
            Dice& r) {
    for (int l = 0; l < count; ++l) {
        const float a = 6.2831853f / float(count) * float(l) + r() * .3f, L = length * (.85f + .3f * r());
        const V3 d{std::cos(a), 0, std::sin(a)}, side{-d.z, 0, d.x};
        V3 was = from;
        float wasW = .06f;
        for (int k = 1; k <= parts; ++k) {
            const float f = float(k) / float(parts), w = width * std::sin(std::min(3.f, f * 2.7f + .3f)) + .02f;
            const V3 e = from + d * (L * f) + V3{0, lift * std::sin(f * 2.2f) - fall * f * f, 0},
                     c = col * (.6f + .6f * f);
            const unsigned v = unsigned(b.s.v.size());
            for (float z : {-1.f, 1.f}) {
                b.corner(was + side * (wasW * z), {0, 1, 0}, c, kind::Plain, .30f * std::max(0.f, f - .25f));
                b.corner(e + side * (w * z), {0, 1, 0}, c * 1.15f, kind::Plain, .30f * f);
            }
            b.quad(v, v + 1, v + 3, v + 2);
            b.quad(v, v + 2, v + 3, v + 1);
            was = e;
            wasW = w;
        }
    }
}
void palm(Site& site, const Thing& t, Dice& r) {
    V3 b = t.o - V3{0, .3f, 0};
    const float bend = (r() - .5f) * 2.4f, a = r() * 6.28f;
    const int parts = site.full() ? 4 : 2;
    for (int k = 1; k <= parts; ++k) {
        const float f = float(k) / float(parts);
        const V3 e = t.o + V3{std::cos(a) * bend * f * f, t.h * f, std::sin(a) * bend * f * f};
        site.b.tube(b, e, .19f - .06f * f, .17f - .06f * f, {.12f, .085f, .055f}, site.full() ? 6 : 3);
        b = e;
    }
    blades(site.b, b, site.full() ? 11 : 6, site.full() ? 4 : 2, 2.7f, .28f, .75f, 1.25f, {.060f, .10f, .032f}, r);
}
void baobab(Site& site, const Thing& t, Dice& r) {
    const V3 bark{.17f, .115f, .085f}, o = t.o;
    const int n = site.full() ? 12 : 6;
    const float h = t.h * .62f;
    site.b.tube(o - V3{0, .6f, 0}, o + V3{0, h * .3f, 0}, t.w * 1.15f, t.w, bark, n);
    site.b.tube(o + V3{0, h * .3f, 0}, o + V3{0, h, 0}, t.w, t.w * .62f, bark, n);
    const int arms = site.full() ? 8 : 4;
    for (int k = 0; k < arms; ++k) {
        const float a = 6.2831853f * float(k) / float(arms) + r(), L = 1.6f + 2.4f * r();
        const V3 d{std::cos(a), 0, std::sin(a)}, from = o + V3{0, h * .95f, 0} + d * (t.w * .3f),
                                                 elbow = from + d * L + V3{0, L * .7f, 0},
                                                 tip = elbow + d * (L * .5f) + V3{0, L * .55f, 0};
        site.b.tube(from, elbow, .42f, .20f, bark, site.full() ? 6 : 3);
        site.b.tube(elbow, tip, .20f, .06f, bark, 4);
        site.b.crown(tip, .9f + .5f * r(), .45f, {.075f, .095f, .040f}, site.full() ? 8 : 5, 3);
    }
}
void candelabra(Site& site, const Thing& t, Dice& r) { // euphorbia, standing like a lampstand
    const V3 c{.070f, .115f, .060f};
    const int n = site.full() ? 6 : 3;
    site.b.tube(t.o - V3{0, .3f, 0}, t.o + V3{0, t.h, 0}, .22f, .13f, c, n);
    const int arms = site.full() ? 7 : 4;
    for (int k = 0; k < arms; ++k) {
        const float a = 6.2831853f * float(k) / float(arms) + r() * .5f, y = t.h * (.35f + .3f * r()),
                    L = .7f + .6f * r();
        const V3 d{std::cos(a), 0, std::sin(a)}, p = t.o + V3{0, y, 0}, e = p + d * L + V3{0, .35f, 0};
        site.b.tube(p, e, .11f, .12f, c, n);
        site.b.tube(e, e + V3{0, t.h * (.35f + .25f * r()), 0}, .13f, .08f, c * 1.15f, n);
    }
}
void bush(Site& site, const Thing& t, Dice& r) {
    const float R = .6f + 1.0f * r();
    const V3 c = site.world.biome(t.o.x, t.o.z).y > .5f ? V3{.115f, .10f, .055f} : V3{.055f, .085f, .028f};
    site.b.crown(t.o + V3{0, R * .35f, 0}, R, R * .8f, c, site.full() ? 9 : 5, site.full() ? 4 : 2);
    if (site.full())
        site.b.crown(t.o + V3{R * .8f, R * .2f, R * .4f}, R * .6f, R * .55f, c * 1.15f, 7, 3);
}
void rock(Site& site, const Thing& t, Dice& r) {
    const V3 c = site.world.biome(t.o.x, t.o.z).y > .5f ? V3{.30f, .16f, .09f} : V3{.17f, .125f, .10f};
    site.b.crown(t.o + V3{0, t.w * .1f, 0}, t.w, t.w * (.6f + .5f * r()), c, site.full() ? 8 : 5, site.full() ? 4 : 3);
}
/// A tree of the cloud forest: a trunk that spreads into roots, boughs in layers, moss hanging off them.
void cedar(Site& site, const Thing& t, Dice& r) {
    Builder& b = site.b;
    const float H = t.h, R = 2.3f + H * .085f, lean = (r() - .5f) * 1.2f, turn = r() * 6.28f;
    const V3 bark = mix(V3{.062f, .044f, .036f}, V3{.050f, .056f, .034f}, r()),
             leaf = mix(V3{.034f, .088f, .040f}, V3{.066f, .108f, .030f}, r()), moss{.095f, .115f, .060f}, o = t.o,
             top = o + V3{std::cos(turn) * lean, H * .86f, std::sin(turn) * lean};
    if (!site.full()) {
        b.tube(o - V3{0, .5f, 0}, top, t.w, t.w * .4f, bark, 3);
        b.crown(o + V3{0, H * .66f, 0}, R * 1.15f, H * .17f, leaf * .85f, 6, 3);
        b.crown(top, R * .8f, H * .17f, leaf * 1.1f, 6, 3);
        return;
    }
    b.tube(o - V3{0, .5f, 0}, o + V3{0, 1.3f, 0}, t.w * 1.75f, t.w * 1.02f, bark, 7);
    b.tube(o + V3{0, 1.3f, 0}, top, t.w, t.w * .38f, bark, 6);
    for (int k = 0; k < 3; ++k) { // roots
        const float a = turn + 2.1f * float(k) + r();
        b.tube(o + V3{0, .8f, 0}, o + V3{std::cos(a) * t.w * 3.4f, -.25f, std::sin(a) * t.w * 3.4f}, t.w * .5f,
               t.w * .16f, bark, 4);
    }
    for (int k = 0; k < 4; ++k) {
        const float a = turn + 1.7f * float(k) + r() * .8f, y = H * (.46f + .105f * float(k)),
                    L = R * (.95f - .12f * float(k));
        const V3 d{std::cos(a), 0, std::sin(a)}, from = mix(o, top, y / (H * .86f)),
                                                 e = from + d * L + V3{0, L * .22f, 0};
        b.tube(from, e, t.w * .28f, .05f, bark, 4);
        b.crown(e + V3{0, .3f, 0}, R * (.80f - .05f * float(k)), R * .52f, leaf * (.85f + .12f * float(k)), 8, 3);
        if (k < 3) { // moss, in rags
            const V3 m = mix(from, e, .45f + .3f * r()), z{-d.z * .24f, 0, d.x * .24f};
            b.triangle(m - z, m + z, m - V3{0, 1.0f + 1.6f * r(), 0}, moss, .12f);
        }
    }
    b.crown(top + V3{0, H * .03f, 0}, R * .80f, R * .66f, leaf * 1.25f, 9, 4);
}
void dhow(Site& site, const Thing& t) { // a boat riding at anchor, its sail furled at a slant
    Builder& b = site.b;
    Frame f{{t.o.x, .1f, t.o.z}, {}, {0, 1, 0}, {std::sin(t.face), 0, std::cos(t.face)}};
    f.x = {f.z.z, 0, -f.z.x};
    const V3 wood{.13f, .070f, .035f};
    const float sec[][4] = {{-5, .15f, 1.7f, .2f},
                            {-3, 1.3f, 1.0f, -.3f},
                            {0, 1.6f, .85f, -.4f},
                            {3, 1.3f, 1.05f, -.3f},
                            {5, .7f, 1.5f, .1f}};
    const unsigned v = unsigned(b.s.v.size());
    const size_t v0 = b.s.v.size(), i0 = b.s.i.size();
    for (auto& s : sec)
        for (float x : {-1.f, 0.f, 1.f})
            b.corner(f(x * s[1], x == 0 ? s[3] : s[2], s[0]), {}, wood, kind::Plain);
    for (unsigned i = 0; i < 4; ++i)
        for (unsigned j = 0; j < 2; ++j) {
            b.quad(v + i * 3 + j, v + i * 3 + 3 + j, v + i * 3 + 4 + j, v + i * 3 + 1 + j);
            b.quad(v + i * 3 + j, v + i * 3 + 1 + j, v + i * 3 + 4 + j, v + i * 3 + 3 + j);
        }
    b.soften(v0, i0);
    b.tube(f(0, 0, .6f), f(0, t.h, .2f), .10f, .06f, wood, 5);
    b.tube(f(0, t.h * .35f, -4), f(0, t.h * 1.15f, 3.4f), .06f, .04f, wood, 4);
    b.face(f(0, t.h * .35f, -4), f(.3f, t.h * .5f, .5f), f(0, t.h * 1.13f, 3.2f), f(0, t.h * .74f, -.3f),
           {.50f, .44f, .34f});
    b.face(f(.3f, t.h * .5f, .5f), f(0, t.h * .35f, -4), f(0, t.h * .74f, -.3f), f(0, t.h * 1.13f, 3.2f),
           {.40f, .35f, .28f});
    site.out.lamps.push_back({f(0, 2.4f, 4.4f), {1, .6f, .25f}, 1.8f, 0});
}
} // namespace
void addNature(Site& site, const Thing& t) {
    Dice r(t.seed);
    if (site.detail == Detail::Far) { // a dark clump on the horizon, and only every third
        const bool tree = t.kind == ThingKind::Acacia || t.kind == ThingKind::Palm || t.kind == ThingKind::Baobab,
                   cedar = t.kind == ThingKind::Cedar;
        if ((tree && t.seed % 3 == 0) || (cedar && t.seed % 2 == 0))
            for (int k = 0; k < 2; ++k) {
                const V3 d = k ? V3{0, 0, 3.6f} : V3{3.6f, 0, 0}, top = t.o + V3{0, t.h + .9f, 0};
                site.b.triangle(t.o + V3{0, t.h * .55f, 0} - d, t.o + V3{0, t.h * .55f, 0} + d, top,
                                {.040f, .055f, .022f});
            }
        return;
    }
    switch (t.kind) {
    case ThingKind::Acacia:
        return acacia(site, t, r);
    case ThingKind::Palm:
        return palm(site, t, r);
    case ThingKind::Banana:
        return blades(site.b, t.o + V3{0, t.h * .45f, 0}, site.full() ? 7 : 4, site.full() ? 3 : 2, 2, .42f, 1.3f, 1.1f,
                      {.075f, .135f, .038f}, r);
    case ThingKind::Baobab:
        return baobab(site, t, r);
    case ThingKind::Cactus:
        return candelabra(site, t, r);
    case ThingKind::Cedar:
        return cedar(site, t, r);
    case ThingKind::Fern:
        return blades(site.b, t.o + V3{0, .08f, 0}, site.full() ? 7 : 3, site.full() ? 2 : 1, t.h * 1.1f, .17f, .75f,
                      .55f, {.036f, .078f, .022f}, r);
    case ThingKind::Bush:
        return bush(site, t, r);
    case ThingKind::Rock:
        return rock(site, t, r);
    case ThingKind::Dhow:
        return dhow(site, t);
    default:
        return;
    }
}
