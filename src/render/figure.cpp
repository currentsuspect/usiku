// People. One skin from hip to ankle and from shoulder to wrist, so nothing opens when they bend.
#include "render/figure.hpp"

#include <array>
namespace {
struct Ring { // one slice of a limb or a trunk
    V3 p;
    float x, z; // half width, half depth
    V3 col;
    float turn = 0; // twist about the vertical
};
constexpr float kTau = 6.2831853f;
/// Points round a circle, worked out once: a crowd needs a great many of them.
const V3* circle(int around) {
    static const std::array<std::array<V3, 20>, 19> all = [] {
        std::array<std::array<V3, 20>, 19> t{};
        for (size_t n = 1; n < t.size(); ++n)
            for (size_t i = 0; i <= n; ++i)
                t[n][i] = {std::cos(kTau * float(i) / float(n)), std::sin(kTau * float(i) / float(n)), 0};
        return t;
    }();
    return all[size_t(around)].data();
}
class Sculptor {
public:
    Sculptor(Shape& s, const Frame& f, float tall) : put{s}, out(s), f(f), even(1 / tall) {}
    /// A skin over rings along a path. `side` is what counts as sideways for their widths.
    template <size_t N> void sweep(const std::array<Ring, N>& r, V3 side, int around, bool capA, bool capB) {
        const unsigned v = unsigned(out.v.size());
        const V3* ring = circle(around);
        for (size_t i = 0; i < N; ++i) {
            V3 d = r[std::min(i + 1, N - 1)].p - r[i ? i - 1 : 0].p;
            d = len(d) > 1e-5f ? norm(d) : V3{0, 1, 0};
            V3 sd = swung(side, r[i].turn);
            sd = norm(sd - d * dot(sd, d));
            const V3 ft = cross(d, sd);
            const float slope =
                i + 1 < N && len(r[i + 1].p - r[i].p) > 1e-4f ? (r[i].x - r[i + 1].x) / len(r[i + 1].p - r[i].p) : 0;
            const float tilt = std::clamp(slope, -.8f, .8f), ax = 1 / std::max(.01f, r[i].x),
                        az = 1 / std::max(.01f, r[i].z);
            for (int j = 0; j <= around; ++j) {
                const float c = ring[j].x, s = ring[j].y;
                const V3 o = sd * (c * r[i].x) + ft * (s * r[i].z);
                const float nx = c * ax, nz = s * az, l = 1 / std::sqrt((nx * nx + nz * nz) * (1 + tilt * tilt));
                const float k1 = 1 / std::sqrt(1 + tilt * tilt) * tilt;
                raw(r[i].p + o, sd * (nx * l) + ft * (nz * l) + d * k1, r[i].col);
            }
        }
        const unsigned w = unsigned(around) + 1;
        for (unsigned i = 0; i + 1 < N; ++i)
            for (unsigned j = 0; j + 1 < w; ++j)
                put.quad(v + i * w + j, v + i * w + j + 1, v + (i + 1) * w + j + 1, v + (i + 1) * w + j);
        auto cap = [&](size_t i, bool end) {
            const V3 d = norm(end ? r[N - 1].p - r[N - 2].p : r[0].p - r[1].p);
            const unsigned m = corner(r[i].p + d * (std::min(r[i].x, r[i].z) * .35f), d, r[i].col),
                           from = v + unsigned(i) * w;
            for (unsigned j = 0; j + 1 < w; ++j)
                for (unsigned q : {m, from + j + (end ? 0u : 1u), from + j + (end ? 1u : 0u)})
                    out.i.push_back(q);
        };
        if (capA)
            cap(0, false);
        if (capB)
            cap(N - 1, true);
    }
    unsigned corner(V3 p, V3 n, V3 c, float kind = kind::Plain) {
        return put.corner(f(p.x, p.y, p.z), norm(f.x * n.x + f.y * n.y + f.z * n.z), c, kind);
    }
    unsigned raw(V3 p, V3 n, V3 c) { // the same, with a normal that already has a length of one
        return put.corner(f(p.x, p.y, p.z), (f.x * n.x + f.y * n.y + f.z * n.z) * even, c, kind::Plain);
    }
    void ball(const Frame& g, V3 m, V3 r, V3 col, int around, int down, float kind = kind::Plain, float from = 0,
              float to = 1) {
        const unsigned v = unsigned(out.v.size());
        const V3* ring = circle(around);
        for (int j = 0; j <= down; ++j) {
            const float p = kTau * .5f * mix(from, to, float(j) / float(down)), sp = std::sin(p), cp = std::cos(p);
            for (int i = 0; i <= around; ++i) {
                const V3 o{sp * ring[i].x, cp, sp * ring[i].y};
                corner(g(m.x + o.x * r.x, m.y + o.y * r.y, m.z + o.z * r.z),
                       g.x * (o.x / r.x) + g.y * (o.y / r.y) + g.z * (o.z / r.z), col, kind);
            }
        }
        const unsigned w = unsigned(around) + 1;
        for (unsigned j = 0; j < unsigned(down); ++j)
            for (unsigned i = 0; i + 1 < w; ++i)
                put.quad(v + j * w + i, v + j * w + i + 1, v + (j + 1) * w + i + 1, v + (j + 1) * w + i);
    }
    void box(const Frame& g, V3 lo, V3 hi, V3 c, float kind = kind::Plain) { // g is in the body's own space
        const Frame q{f(g.o.x, g.o.y, g.o.z), turnedBy(g.x), turnedBy(g.y), turnedBy(g.z)};
        put.block(q, lo, hi, c, kind);
    }
    V3 turnedBy(V3 v) const { return f.x * v.x + f.y * v.y + f.z * v.z; }
    Builder put;
    Shape& out;
    Frame f;
    float even; // undoes the frame's own scale
};
Frame along(V3 o, V3 forward, V3 up) { // z behind, x right
    const V3 z = -norm(forward);
    const V3 x = norm(cross(up, z));
    return {o, x, cross(z, x), z};
}
void head(Sculptor& q, const Stance& s, const Look& l, Close detail) {
    const float a = s.gaze + s.shoulders * .25f, up = s.nod;
    V3 fwd = swung({0, -std::sin(up), -std::cos(up)}, a),
       top = swung({std::sin(s.roll), std::cos(up), -std::sin(up)}, a);
    const Frame g = along(s.head, fwd, norm(top));
    const int around = detail == Close::Near ? 14 : 8;
    // A skull from chin to crown: half width, how far the front and the back reach
    static const float rows[8][4] = {{-.122f, .030f, .062f, .000f}, {-.105f, .050f, .084f, .030f},
                                     {-.065f, .066f, .092f, .062f}, {-.020f, .074f, .094f, .084f},
                                     {.030f, .078f, .092f, .098f},  {.075f, .073f, .083f, .096f},
                                     {.108f, .052f, .058f, .072f},  {.126f, .012f, .012f, .018f}};
    const unsigned v = unsigned(q.out.v.size()), w = unsigned(around) + 1;
    for (auto& row : rows) {
        const float fine = l.woman ? mix(.93f, 1.03f, smooth(-.12f, -.05f, row[0])) : 1.f, // a narrower jaw
            r[4] = {row[0], row[1] * fine, row[2] * mix(1.f, fine, .4f), row[3]};
        for (int i = 0; i <= around; ++i) {
            const float t = kTau * float(i) / float(around), c = std::cos(t), n = std::sin(t);
            const float deep = n < 0 ? r[2] : r[3];
            const V3 p{c * r[1], r[0], n * deep}, o{c / r[1] * .07f, r[0] * 7, n / std::max(.02f, deep) * .08f};
            q.corner(g(p.x, p.y, p.z), g.x * o.x + g.y * o.y + g.z * o.z, l.skin);
        }
    }
    for (unsigned j = 0; j < 7; ++j)
        for (unsigned i = 0; i + 1 < w; ++i)
            q.put.quad(v + j * w + i, v + (j + 1) * w + i, v + (j + 1) * w + i + 1, v + j * w + i + 1);
    {
        const V3 shade = l.skin * (l.woman ? .42f : .70f),
                 lip = mix(l.skin, V3{.20f, .050f, .042f}, l.woman ? .50f : .40f);
        const float full = l.woman ? 1.18f : 1.f;
        const float fine = l.woman ? .80f : 1.f;
        const Frame nose{g(0, -.022f, -.090f), g.x * fine, norm(g.y + g.z * .32f) * fine,
                         norm(g.z - g.y * .32f) * fine};
        q.ball(nose, {0, .006f, .002f}, {.0125f, .032f, .016f}, l.skin * 1.10f, 8, 5);
        q.ball(nose, {0, -.018f, -.004f}, {.020f, .011f, .016f}, l.skin * 1.10f, 8, 4);
        q.ball(g, {0, -.0600f, -.0860f}, {.024f, .0062f * full, .010f * full}, lip * .85f, 8, 4);
        const float open = .013f * s.jaw;
        if (detail == Close::Near && s.jaw > .05f)
            q.ball(g, {0, -.0645f - open * .5f, -.0850f}, {.019f, .003f + open * .55f, .008f}, {.020f, .006f, .006f}, 8,
                   4);
        q.ball(g, {0, -.0695f - open, -.0835f}, {.021f - open * .15f, .0075f * full, .011f * full}, lip * 1.15f, 8, 4);
        const float wake = l.woman ? 1.22f : 1.f;
        for (float e : {-1.f, 1.f}) {
            const Frame eye{g(e * .031f, .008f, -.0855f), norm(g.x + g.z * (e * .22f)), g.y,
                            norm(g.z - g.x * (e * .22f))};
            if (detail == Close::Near) {
                q.ball(eye, {}, {.0145f, .0072f * wake, .0065f}, {.50f, .48f, .44f}, 8, 4);
                q.ball(eye, {-e * .001f, 0, -.0032f}, {.0062f * wake, .0068f * wake, .0050f}, {.016f, .009f, .006f}, 6,
                       4);
                q.ball(eye, {0, .0058f * wake * wake - .0050f * s.lids, .0006f - .0012f * s.lids},
                       {.0165f, .0050f + .0036f * s.lids, .0085f}, shade, 8, 4); // the lid
            } else
                q.ball(eye, {}, {.012f, .006f, .006f}, {.02f, .014f, .012f}, 5, 3);
            const float arch = l.woman ? .04f : .10f;
            const Frame brow{g(e * .033f, (l.woman ? .0315f : .0275f) + .0075f * s.brows, -.0885f),
                             norm(g.x - g.y * (e * arch) + g.z * (e * .25f)), norm(g.y + g.x * (e * arch)), g.z};
            q.ball(brow, {}, {l.woman ? .0165f : .0185f, l.woman ? .0025f : .0042f, .0060f},
                   l.hair == Look::Grey ? l.hairs : V3{.016f, .011f, .010f}, 6, 3);
            q.ball(g, {e * .077f, .000f, .010f}, {.012f, .026f, .018f}, l.skin * .70f, 6, 4);
            if (l.woman && detail == Close::Near) // cheeks
                q.ball(g, {e * .036f, -.034f, -.046f}, {.031f, .032f, .031f}, mix(l.skin, V3{.30f, .10f, .07f}, .14f),
                       8, 5);
            if (l.glasses && detail == Close::Near) { // round ones, a little down the nose
                std::array<Ring, 13> wire;
                for (size_t n = 0; n < wire.size(); ++n) {
                    const float t = kTau * float(n) / 12;
                    wire[n] = {g(e * .034f + std::cos(t) * .0265f, .002f + std::sin(t) * .0235f,
                                 -.1035f + e * std::cos(t) * .008f),
                               .0018f,
                               .0018f,
                               {.10f, .035f, .025f}};
                }
                q.sweep(wire, g.z, 4, false, false);
                q.sweep(std::array<Ring, 2>{{{g(0, .006f, -.1065f), .0017f, .0017f, {.10f, .035f, .025f}},
                                             {g(e * .009f, .006f, -.1055f), .0017f, .0017f, {.10f, .035f, .025f}}}},
                        g.z, 4, false, false);
                q.sweep(std::array<Ring, 2>{{{g(e * .060f, .006f, -.0955f), .0016f, .0022f, {.10f, .035f, .025f}},
                                             {g(e * .080f, .010f, .010f), .0016f, .0022f, {.10f, .035f, .025f}}}},
                        g.x, 4, false, false);
            }
            if (l.hair == Look::Crest && detail == Close::Near) { // hoops you can hear in a corner
                std::array<Ring, 13> hoop;
                for (size_t n = 0; n < hoop.size(); ++n) {
                    const float t = kTau * float(n) / 12;
                    hoop[n] = {g(e * .085f, -.056f + std::cos(t) * .030f, .006f + std::sin(t) * .030f),
                               .0032f,
                               .0032f,
                               {.66f, .42f, .08f}};
                }
                q.sweep(hoop, g.x, 5, false, false);
            } else if (l.woman && detail == Close::Near) // gold, and it has been worn every day for years
                q.ball(g, {e * .083f, -.040f, .006f}, {.0085f, .0125f, .0085f}, {.62f, .38f, .07f}, 6, 4, kind::Gloss);
        }
    }
    const V3 h = l.hairs;
    const int down = detail == Close::Near ? 6 : 4;
    auto dome = [&](V3 m, V3 r, float until) { q.ball(g, m, r, h, around, down, kind::Plain, 0, until); };
    switch (l.hair) {
    case Look::Fade:
        dome({0, .030f, .012f}, {.0805f, .104f, .100f}, .40f);
        break;
    case Look::Grey:
        dome({0, .026f, .018f}, {.0815f, .104f, .102f}, .52f);
        q.ball(g, {0, -.092f, -.048f}, {.054f, .042f, .046f}, h, 8, 4); // a short beard
        break;
    case Look::Afro:
        dome({0, .062f, .022f}, {.135f, .130f, .140f}, .74f);
        break;
    case Look::Cap:
        dome({0, .044f, .012f}, {.085f, .098f, .104f}, .49f);
        q.box({g(0, .052f, -.085f), g.x, norm(g.y - g.z * .16f), norm(g.z + g.y * .16f)}, {-.062f, -.006f, -.088f},
              {.062f, .006f, .02f}, h * .8f);
        break;
    case Look::Beanie:
        dome({0, .052f, .010f}, {.088f, .104f, .106f}, .50f);
        { // the cuff, folded once
            std::array<Ring, 4> cuff;
            for (size_t i = 0; i < 4; ++i)
                cuff[i] = {g(0, std::array{.044f, .048f, .080f, .084f}[i], .010f),
                           std::array{.085f, .093f, .092f, .082f}[i], std::array{.103f, .111f, .110f, .100f}[i],
                           h * 1.18f};
            q.sweep(cuff, g.x, around, false, false);
        }
        break;
    case Look::Wrap:
        dome({0, .046f, .022f}, {.094f, .118f, .116f}, .53f);
        if (detail != Close::Near) {
            q.ball(g, {0, .140f, .030f}, {.062f, .046f, .066f}, h * 1.15f, 8, 5);
            break;
        }
        // Cloth wound round twice and tied in front, the ends tucked under
        for (int i = 0; i < 3; ++i) {
            const float y = .050f + .030f * float(i), in = float(i) * float(i) * .0045f, tip = i % 2 ? .20f : -.16f;
            const V3 o = g(0, y, .016f), up = norm(g.y + g.x * tip * .5f - g.z * (.22f + tip));
            const V3 c = i == 1 ? l.trim : h * (i ? 1.22f : 1.08f);
            std::array<Ring, 4> band;
            for (size_t n = 0; n < 4; ++n)
                band[n] = {o + up * std::array{-.019f, -.013f, .013f, .019f}[n],
                           std::array{.086f, .098f, .098f, .086f}[n] - in,
                           std::array{.106f, .118f, .118f, .106f}[n] - in, c};
            q.sweep(band, g.x, around, false, false);
        }
        q.ball(g, {0, .132f, -.062f}, {.024f, .022f, .022f}, h * 1.25f, 8, 5);
        for (float e : {-1.f, 1.f}) {
            const Frame loop{g(e * .046f, .150f, -.052f), norm(g.x * e + g.y * .55f), norm(g.y - g.x * (e * .55f)),
                             g.z};
            q.ball(loop, {}, {.038f, .021f, .017f}, e > 0 ? h * 1.18f : l.trim, 8, 5);
        }
        break;
    case Look::Braids:
        dome({0, .034f, .020f}, {.083f, .106f, .103f}, .44f);

        for (int i = 0; i < 7; ++i) {
            const float t = (float(i) / 6 - .5f) * 2.3f;
            const V3 a = g(std::sin(t) * .078f, .01f, std::cos(t) * .088f),
                     b = g(std::sin(t) * .100f, -.085f, std::cos(t) * .098f),
                     c = g(std::sin(t) * .092f, -.185f, std::cos(t) * .082f);
            q.sweep(std::array<Ring, 3>{{{a, .015f, .015f, h}, {b, .015f, .015f, h}, {c, .008f, .008f, l.trim}}}, g.x,
                    5, false, true);
        }
        break;
    case Look::Bald:
        break;
    case Look::Crest: { // shaved close at the sides, the rest piled high and falling to one side, the ends copper
        const V3 copper{.46f, .15f, .035f};
        q.ball(g, {0, .030f, .012f}, {.0805f, .104f, .102f}, mix(l.skin, h, .72f), around, down, kind::Plain, 0, .42f);
        if (detail != Close::Near) {
            q.ball(g, {.014f, .118f, .004f}, {.070f, .062f, .098f}, h, 8, 5);
            q.ball(g, {.052f, .128f, -.050f}, {.046f, .040f, .046f}, copper, 7, 4);
            break;
        }
        q.ball(g, {.010f, .098f, .004f}, {.056f, .044f, .088f}, h, 9, 5);
        for (int i = 0; i < 58; ++i) { // curl by curl over the top, never two in a row the same size
            const float up = 1 - (float(i) + .5f) / 58 * 1.02f, a = float(i) * 2.39996f, w = std::sqrt(1 - up * up),
                        big = .0185f + .0045f * std::sin(float(i) * 3.3f);
            const V3 at{.014f + std::cos(a) * w * .062f + .016f * up,
                        .100f + up * .056f + .006f * std::sin(float(i) * 1.7f), .002f + std::sin(a) * w * .092f};
            const float end = smooth(-.010f, .070f, at.x - at.z * .55f);
            q.ball(g, at, {big, big, big}, mix(h, copper * (.85f + .25f * std::sin(float(i) * 2.1f)), end), 7, 4);
        }
        for (int i = 0; i < 9; ++i) { // the ones that never stay up
            const float t = float(i) / 8, big = .0165f - .005f * t;
            q.ball(g, {.050f + .024f * t + .008f * std::sin(float(i) * 2.6f), .096f - .066f * t, -.082f + .016f * t},
                   {big, big, big}, copper * (1.05f - .2f * t), 7, 4);
        }
        break;
    }
    case Look::Bun: { // combed back and pinned up; one side has gone grey first
        const V3 grey = mix(h, V3{.40f, .385f, .37f}, .70f);
        dome({0, .040f, .012f}, {.088f, .108f, .115f}, .46f);
        q.ball(g, {0, .098f, .100f}, {.053f, .049f, .049f}, h * 1.10f, 9, 6);
        if (detail == Close::Near) {
            for (float e : {-1.f, 1.f}) { // soft over the ears
                q.ball(g, {e * .062f, .050f, -.004f}, {.020f, .040f, .060f}, h, 8, 5);
                const Frame wave{g(e * .034f, .100f, -.060f), norm(g.x + g.z * (e * .75f) - g.y * (e * .55f)), g.y,
                                 g.z};
                q.ball(wave, {}, {.044f, .019f, .024f}, e > 0 ? grey : h * 1.12f, 8, 5);
            }
            q.ball(g, {.012f, .118f, .092f}, {.040f, .020f, .034f}, grey, 7, 4);
        }
        break;
    }
    }
}
void hand(Sculptor& q, V3 wrist, V3 forward, V3 palm, float e, float fist, V3 skin, Close detail) {
    const Frame g = along(wrist, forward, palm); // y: the back of the hand
    const int n = detail == Close::Near ? 7 : 5;
    q.ball(g, {0, 0, -.040f}, {.036f, .020f + .010f * fist, .046f}, skin, n, 4);
    if (detail != Close::Near)
        return;
    const float curl = fist * 1.9f;
    const V3 knuckle = g(0, 0, -.074f),
             mid = g(0, -.030f * std::sin(curl * .7f), -.074f - .036f * std::cos(curl * .7f)),
             tip = mid + (g.y * -std::sin(curl * 1.25f) - g.z * std::cos(curl * 1.25f)) * .034f;
    q.sweep(
        std::array<Ring, 3>{
            {{knuckle, .034f, .014f, skin}, {mid, .032f, .013f, skin * .94f}, {tip, .026f, .010f, skin * .88f}}},
        g.x, 6, false, true);
    const V3 t0 = g(-e * .030f, 0, -.026f), t1 = g(-e * mix(.052f, .030f, fist), -.012f - .016f * fist, -.066f);
    q.sweep(std::array<Ring, 2>{{{t0, .012f, .012f, skin}, {t1, .009f, .009f, skin}}}, g.x, 5, false, true);
}
void weapon(Sculptor& q, Arm arm, V3 at, V3 dir, V3 other) {
    const V3 steel{.055f, .057f, .065f}, wood{.16f, .075f, .030f};
    if (arm == Arm::Pistol) {
        const Frame g = along(at, dir, {0, 1, 0});
        q.box(g, {-.013f, .028f, -.175f}, {.013f, .064f, .035f}, steel, kind::Gloss);
        q.box(g, {-.011f, .010f, -.13f}, {.011f, .028f, .03f}, steel * .7f);
        q.box({g(0, 0, .012f), g.x, norm(g.y - g.z * .22f), norm(g.z + g.y * .22f)}, {-.013f, -.075f, -.020f},
              {.013f, .03f, .024f}, {.03f, .024f, .02f});
        q.box(g, {-.004f, .064f, -.168f}, {.004f, .072f, -.158f}, {.9f, .35f, .08f}, kind::Lit);
    } else if (arm == Arm::Shotgun) {
        const V3 d = norm(other - at);
        const Frame g = along(at, len(other - at) > .1f ? d : dir, {0, 1, 0});
        for (float y : {.048f, .018f})
            q.sweep(std::array<Ring, 2>{{{g(0, y, -.10f), .013f, .013f, steel},
                                         {g(0, y, y > .03f ? -.74f : -.60f), .012f, .012f, steel}}},
                    g.x, 7, true, true);
        q.box(g, {-.018f, -.004f, -.16f}, {.018f, .062f, .06f}, steel, kind::Gloss);
        q.box({g(0, .010f, -.42f), g.x, g.y, g.z}, {-.023f, -.022f, -.085f}, {.023f, .022f, .085f}, wood);
        q.box({g(0, .02f, .05f), g.x, norm(g.y + g.z * .20f), norm(g.z - g.y * .20f)}, {-.018f, -.050f, 0},
              {.018f, .034f, .27f}, wood);
    }
}
/// Thirty metres away nobody has fingers: the same posture in about a hundred and thirty triangles.
void distant(Sculptor& q, const Stance& s, const Look& l) {
    const float W = l.wide;
    const V3 side{1, 0, 0}, hipL = s.pelvis - V3{0, .10f, 0};
    const bool skirt = l.top == Look::Dress || l.top == Look::Cardigan, coat = l.top == Look::Coat;
    q.sweep(std::array<Ring, 4>{{{s.chest + V3{0, .03f, 0}, .07f, .06f, l.main, s.shoulders},
                                 {s.chest - V3{0, .07f, 0}, .19f * W, .11f, l.main, s.shoulders},
                                 {s.pelvis + V3{0, .04f, 0}, .155f * W, .11f, l.main, s.hips},
                                 {hipL, .14f * W, .10f, skirt || coat ? l.main : l.legs, s.hips}}},
            side, 5, false, true);
    if (skirt || coat)
        q.sweep(std::array<Ring, 2>{{{s.pelvis, .17f * W, .13f, l.main},
                                     {{s.pelvis.x, skirt ? .32f : .62f, 0}, .23f * W, .22f, l.main}}},
                side, 5, false, false);
    q.ball({s.head, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, {0, .0f, -.01f}, {.078f, .125f, .095f}, l.skin, 5, 4);
    if (l.hair != Look::Bald)
        q.ball({s.head, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, {0, .045f, .015f},
               V3{.090f, .100f, .105f} * (l.hair == Look::Afro ? 1.35f : 1.f), l.hairs, 5, 2, kind::Plain, 0, .52f);
    for (int i = 0; i < 2; ++i) {
        const float e = i ? 1.f : -1.f;
        V3 ankle = s.foot[i], wrist = s.hand[i];
        const V3 hip = s.pelvis + V3{e * .085f * W, -.045f, 0},
                 knee = bend(hip, ankle, kThigh, kShin, {e * .1f, .1f, -1}),
                 joint = s.chest + swung({e * .165f * W, -.07f, 0}, s.shoulders),
                 elbow = bend(joint, wrist, kUpper, kFore, {e * .45f, -.75f, .55f});
        const V3 low = skirt ? l.skin : l.legs, arm = l.top == Look::Vest || l.top == Look::Jacket ? l.trim : l.main;
        q.sweep(std::array<Ring, 3>{{{hip, .080f, .085f, low}, {knee, .055f, .058f, low}, {ankle, .042f, .046f, low}}},
                side, 4, false, false);
        q.box({ankle, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, {-.045f, -.08f, -.17f}, {.045f, .0f, .08f}, l.shoes);
        q.sweep(
            std::array<Ring, 3>{
                {{joint, .062f, .062f, arm}, {elbow, .044f, .044f, arm}, {wrist, .030f, .030f, l.skin}}},
            side, 4, false, true);
    }
}
} // namespace
void drawCrate(Shape& out, const Frame& f) { // slats, corners, a label: something worth carrying
    Builder put{out};
    const V3 wood{.26f, .145f, .060f}, dark{.13f, .070f, .030f};
    put.block(f, {-.215f, .015f, -.155f}, {.215f, .275f, .155f}, dark * .6f);
    for (int i = 0; i < 3; ++i) {
        const float y = .010f + .094f * float(i);
        put.block(f, {-.235f, y, -.172f}, {.235f, y + .078f, -.155f}, wood * (i % 2 ? .88f : 1.f));
        put.block(f, {-.235f, y, .155f}, {.235f, y + .078f, .172f}, wood * (i % 2 ? 1.f : .9f));
        put.block(f, {-.235f, y, -.155f}, {-.215f, y + .078f, .155f}, wood * .9f);
        put.block(f, {.215f, y, -.155f}, {.235f, y + .078f, .155f}, wood * .9f);
    }
    for (int i = 0; i < 4; ++i)
        put.block(f, {-.228f + .116f * float(i), .275f, -.168f}, {-.126f + .116f * float(i), .290f, .168f},
                  wood * (i % 2 ? .86f : 1.04f));
    for (float x : {-.222f, .198f})
        for (float z : {-.180f, .172f})
            put.block(f, {x, 0, z}, {x + .024f, .292f, z + .008f}, dark);
    put.block(f, {-.07f, .10f, -.176f}, {.07f, .19f, -.171f}, {.60f, .22f, .05f});
}
void drawFigure(Shape& out, V3 at, float face, const Stance& s, const Look& l, Close detail, Arm arm, float armUp,
                bool carrying) {
    Frame f{at, {std::cos(face), 0, -std::sin(face)}, {0, 1, 0}, {std::sin(face), 0, std::cos(face)}};
    if (s.tip > .001f) { // gone over, about the hips
        const V3 axis = norm(cross(V3{0, 1, 0}, s.over));
        const float c = std::cos(s.tip), n = std::sin(s.tip);
        auto turn = [&](V3 v) { return v * c + cross(axis, v) * n + axis * (dot(axis, v) * (1 - c)); };
        const V3 hip = f(s.pelvis.x, s.pelvis.y, s.pelvis.z);
        f.x = turn(f.x), f.y = turn(f.y), f.z = turn(f.z);
        f.o = hip - V3{0, s.drop, 0} - (f.x * s.pelvis.x + f.y * s.pelvis.y + f.z * s.pelvis.z);
    }
    f.x = f.x * l.tall, f.y = f.y * l.tall, f.z = f.z * l.tall;
    Sculptor q(out, f, l.tall);
    if (detail == Close::Far) {
        distant(q, s, l);
        return;
    }
    const bool near = detail == Close::Near;
    const int trunk = near ? 14 : 8, limb = near ? 9 : 5;
    const float W = l.wide;
    const V3 down = norm(s.pelvis - s.chest);
    const float back = len(s.pelvis - s.chest);
    // The trunk turns bit by bit from the hips to the shoulders
    auto spine = [&](float k) { return s.chest + down * (back * k) + V3{0, 0, .018f * std::sin(k * 3.1f)}; };
    auto twist = [&](float k) { return mix(s.shoulders, s.hips, smooth(0, 1, k)); };
    const bool open = l.top == Look::Jacket || l.top == Look::Coat || l.top == Look::Vest || l.top == Look::Cardigan;
    const float puff = l.top == Look::Hood ? .018f : l.top == Look::Jacket ? .014f : l.top == Look::Coat ? .012f : 0;
    const V3 m = l.main, dark = l.main * .72f,
             belt = l.top == Look::Dress      ? l.trim
                    : l.top == Look::Cardigan ? m * .9f
                                              : l.legs * .55f;
    // Narrower across the shoulders, fuller below them, wider at the hip
    const float sh = l.woman ? .89f : 1.f, bust = l.woman ? .020f : 0.f;
    const bool skirted = l.top == Look::Dress || l.top == Look::Cardigan, longTop = skirted || l.top == Look::Coat;
    // From the neck the shoulders slope out to where the arms begin, so that arm and trunk are one surface
    auto yoke = [&](float y) { return s.chest + V3{0, y, 0}; };
    q.sweep(
        std::array<Ring, 14>{
            {{mix(s.chest, s.head, .72f) + V3{0, 0, .012f}, l.woman ? .042f : .049f, l.woman ? .046f : .053f,
              l.skin * .86f, twist(0)},
             {yoke(.024f) + V3{0, 0, -.003f}, .058f, .058f, l.skin * .9f, twist(0)},
             {yoke(.022f), .080f * W + puff, .072f + puff, open ? l.trim : m, twist(0)},
             {yoke(.006f), .116f * W * sh, .078f + puff, open ? l.trim : m, twist(0)},
             {yoke(.002f), .124f * W * sh, .080f + puff, m, twist(0)},
             {yoke(-.014f), .166f * W * sh, .087f + puff, m, twist(0)},
             {yoke(-.044f), .197f * W * sh, .097f + puff, m, twist(.04f)},
             {spine(.18f) + V3{0, 0, -bust * .55f}, .197f * W * sh, .112f + puff + bust * .5f, m, twist(.15f)},
             {spine(.34f) + V3{0, 0, -bust}, (.180f + puff * .5f) * W * mix(sh, 1.f, .4f), .121f + puff + bust, m,
              twist(.36f)},
             {spine(.64f), (.153f + puff) * W * (l.woman ? .92f : 1.f), .104f + puff, m, twist(.64f)},
             {spine(.90f), (.154f + puff * 1.2f) * W, .110f + puff, m, twist(.9f)},
             {spine(.93f), (.150f + puff) * W, .108f + puff,
              l.top == Look::Jacket || l.top == Look::Hood ? l.trim : dark, twist(.93f)},
             {spine(1.00f), (.156f + puff * .5f) * W, .111f + puff * .5f, belt, twist(1)},
             {spine(1.14f), .100f * W, .080f, l.legs, twist(1)}}},
        {1, 0, 0}, trunk, false, true);
    if (near && (open || l.top == Look::Hood || l.top == Look::Shirt)) { // what shows down the front
        const V3 strip = open ? l.trim : l.top == Look::Hood ? m * .55f : l.trim;
        const float half = l.top == Look::Vest || l.top == Look::Cardigan ? .062f
                           : open                                         ? .034f
                                                                          : .010f,
                    from = .06f, to = l.top == Look::Hood ? .30f : .90f;
        V3 last[2];
        for (int i = 0; i <= 5; ++i) {
            const float k = mix(from, to, float(i) / 5),
                        deep = mix(mix(.092f, .124f, smooth(.04f, .3f, k)), .108f, smooth(.4f, .8f, k)) + puff + .006f +
                               bust * 2.f * smooth(.04f, .24f, k) * smooth(.66f, .40f, k),
                        a = twist(k);
            const V3 c = spine(k), p[2] = {c + swung({-half * (1.35f - k * .5f), 0, -deep}, a),
                                           c + swung({half * (1.35f - k * .5f), 0, -deep}, a)};
            if (i) {
                const V3 n = swung({0, .1f, -1}, a);
                const unsigned v = q.corner(last[0], n, strip);
                q.corner(last[1], n, strip);
                q.corner(p[1], n, strip);
                q.corner(p[0], n, strip);
                q.put.quad(v, v + 3, v + 2, v + 1);
                q.put.quad(v, v + 1, v + 2, v + 3);
            }
            last[0] = p[0], last[1] = p[1];
        }
    }
    if (l.pouch && near) { // a conductor's money pouch, the strap from one shoulder to the other hip
        const V3 leather{.20f, .085f, .030f};
        for (float side : {-1.f, 1.f}) {
            std::array<Ring, 9> strap;
            for (size_t i = 0; i < strap.size(); ++i) {
                const float k = float(i) / 8, x = mix(-.088f, .140f, k), a = twist(k * .92f), wide = .176f * W + puff,
                            deep = mix(mix(.092f, .119f, smooth(0, .35f, k)), .106f, smooth(.4f, .8f, k)) + puff +
                                   (side < 0 ? bust * 1.5f * smooth(.04f, .24f, k) * smooth(.66f, .40f, k) : -.004f),
                            z = deep * std::sqrt(std::max(.05f, 1 - x * x / (wide * wide))) * smooth(-.03f, .15f, k);
                strap[i] = {spine(k * .92f + .004f) + V3{0, .006f * (1 - smooth(0, .15f, k)), 0} +
                                swung({x, 0, side * z}, a),
                            .017f, .005f, leather, a};
            }
            q.sweep(strap, {1, 0, 0}, 4, true, true);
        }
        const V3 at = spine(1.04f) + swung({.128f * W, -.02f, -.092f}, s.hips), x = swung({.86f, 0, .50f}, s.hips),
                 z = swung({-.50f, 0, .86f}, s.hips);
        const Frame bag{at, x, {0, 1, 0}, z};
        q.box(bag, {-.074f, -.062f, -.026f}, {.074f, .052f, .026f}, leather);
        q.box(bag, {-.078f, .000f, -.032f}, {.078f, .057f, .028f}, leather * 1.35f);
        q.box(bag, {-.010f, -.010f, -.037f}, {.010f, .012f, -.030f}, {.62f, .42f, .10f}, kind::Gloss);
        for (int i = 0; i < 3; ++i) // the change never quite fits
            q.box(bag, {-.050f + .028f * float(i), .050f, -.012f},
                  {-.012f + .028f * float(i), .078f + .008f * float(i % 2), -.006f},
                  std::array{V3{.16f, .34f, .17f}, V3{.46f, .20f, .12f}, V3{.18f, .24f, .42f}}[size_t(i)]);
    }
    if (l.top == Look::Hood)
        q.ball({s.chest + swung({0, .035f, .062f}, s.shoulders),
                swung({1, 0, 0}, s.shoulders),
                {0, 1, 0},
                swung({0, 0, 1}, s.shoulders)},
               {}, {.108f * W, .066f, .070f}, m * .86f, 9, 5);
    head(q, s, l, detail);
    V3 hands[2], fwd[2], knees[2];
    for (int i = 0; i < 2; ++i) {
        const float e = i ? 1.f : -1.f;
        // Legs
        const V3 hip = s.pelvis + swung({e * .088f * W, -.045f, 0}, s.hips);
        V3 ankle = s.foot[i];
        const V3 toes = swung({e * std::sin(s.out[i]), 0, -std::cos(s.out[i])}, s.hips * .3f);
        // The knee points where the toes do, and up once the leg itself does
        const float raised = std::max(0.f, dot(norm(ankle - hip), toes));
        const V3 knee = bend(hip, ankle, kThigh, kShin, toes + V3{e * .10f, .12f + 2.5f * raised, 0});
        knees[i] = knee;
        const bool bare = skirted;
        const V3 cloth = bare ? l.skin : l.legs;
        const float w = l.loose ? 1.f : 0.f; // wide trousers fall straight from the hip
        q.sweep(std::array<Ring, 8>{{{hip + V3{0, .055f, 0}, .080f * W, .098f, cloth},
                                     {mix(hip, knee, .20f), .086f * W, .093f, cloth},
                                     {mix(hip, knee, .72f), .064f * W + .012f * w, .068f + .016f * w, cloth},
                                     {knee, .055f + .022f * w, .060f + .026f * w, cloth * .92f},
                                     {mix(knee, ankle, .28f), .053f + .027f * w, .062f + .030f * w, cloth},
                                     {mix(knee, ankle, .78f), (bare ? .036f : .048f) + .038f * w,
                                      (bare ? .040f : .052f) + .044f * w, cloth},
                                     {mix(knee, ankle, bare ? .9f : .97f), (bare ? .033f : .052f) + .038f * w,
                                      (bare ? .036f : .058f) + .044f * w, cloth},
                                     {mix(knee, ankle, 1.0f), .034f, .038f, bare ? cloth : cloth * .5f}}},
                {1, 0, 0}, limb, false, true);
        // Shoes: heel, ball and toe, on a sole of another colour
        const float up = s.toe[i];
        const Frame g = along(ankle, toes * std::cos(up) + V3{0, -std::sin(up), 0},
                              norm(V3{0, std::cos(up), 0} + toes * std::sin(up)));
        const V3 shoe = l.shoes, sole = dot(shoe, shoe) > .3f ? V3{.10f, .09f, .08f} : V3{.42f, .40f, .36f};
        {
            q.sweep(std::array<Ring, 6>{{{g(0, -.030f, .082f), .026f, .026f, shoe},
                                         {g(0, -.018f, .062f), .040f, .044f, shoe},
                                         {g(0, -.012f, .000f), .043f, .052f, shoe},
                                         {g(0, -.034f, -.075f), .047f, .034f, shoe},
                                         {g(0, -.044f, -.145f), .043f, .024f, shoe * 1.05f},
                                         {g(0, -.050f, -.178f), .026f, .014f, shoe * 1.05f}}},
                    g.x, near ? 8 : 5, true, true);
            // The sole follows the shoe all the way round
            q.sweep(std::array<Ring, 6>{{{g(0, -.071f, .088f), .024f, .014f, sole},
                                         {g(0, -.071f, .068f), .038f, .014f, sole},
                                         {g(0, -.071f, .000f), .041f, .014f, sole},
                                         {g(0, -.071f, -.085f), .048f, .014f, sole},
                                         {g(0, -.071f, -.150f), .042f, .014f, sole},
                                         {g(0, -.071f, -.182f), .024f, .013f, sole}}},
                    g.x, near ? 8 : 5, true, true);
        }
        // Arms
        const V3 joint = s.chest + swung({e * .158f * W * sh, -.072f, 0}, s.shoulders);
        V3 wrist = s.hand[i];
        const V3 elbow =
            bend(joint, wrist, kUpper, kFore, swung({e * (s.elbows + .5f * armUp), -.75f, .55f - s.fore}, s.shoulders));
        // Sideways is out of the plane the arm bends in, or it would wring itself like a cloth
        V3 flat = cross(elbow - joint, wrist - elbow);
        flat = len(flat) > .004f ? norm(flat) : swung({1, 0, 0}, s.shoulders);
        const bool sleeve =
            l.top == Look::Jacket || l.top == Look::Hood || l.top == Look::Coat || l.top == Look::Cardigan;
        const V3 arms = l.top == Look::Jacket ? l.trim
                        : l.top == Look::Vest ? l.trim
                                              : m,
                 lower = sleeve ? arms : l.skin;
        const float fat = l.woman ? (sleeve ? .003f : -.004f) : sleeve ? .010f : 0;
        const V3 cap = l.top == Look::Vest ? arms : l.top == Look::Jacket ? m : arms;
        {
            const V3 d = norm(elbow - joint), sd = norm(cross(d, swung({0, 0, 1}, s.shoulders)));
            q.ball({joint, sd, -d, cross(sd, -d)}, {}, {.056f + fat, .046f + fat * .5f, .062f + fat}, cap, limb,
                   near ? 6 : 4);
        }
        q.sweep(std::array<Ring, 8>{{{mix(joint, elbow, .08f), .056f + fat, .062f + fat, cap},
                                     {mix(joint, elbow, .30f), .056f + fat, .060f + fat, arms},
                                     {mix(joint, elbow, .62f), sleeve ? .057f : .049f, sleeve ? .060f : .052f, arms},
                                     {mix(joint, elbow, .66f), sleeve ? .056f : .043f, sleeve ? .059f : .046f, lower},
                                     {elbow, .042f + fat, .045f + fat, lower * .95f},
                                     {mix(elbow, wrist, .30f), .043f + fat, .042f + fat, lower},
                                     {mix(elbow, wrist, .86f), .032f + fat, .030f + fat, sleeve ? lower : l.skin},
                                     {wrist, .026f + fat * .8f, .023f + fat * .8f, sleeve ? m * .8f : l.skin}}},
                flat, limb, false, true);
        hands[i] = wrist;
        fwd[i] = norm(wrist - elbow);
        const bool held = (arm != Arm::Fists && armUp > .3f) || carrying;
        hand(q, wrist, held ? norm(fwd[i] * .5f + V3{0, 0, -1}) : fwd[i],
             held ? V3{e * .8f, .5f, 0}
             : i  ? mix(V3{e, .15f, 0}, V3{.25f, -1, 0}, s.palm)
                  : V3{e, .15f, 0},
             e, arm != Arm::Fists ? 1.f : s.fist, l.skin, detail);
    }
    if (longTop) { // a skirt or a coat hangs from the waist and goes wherever the knees push it
        const bool dress = skirted;
        const V3 cloth = l.top == Look::Cardigan ? l.legs : m, hem = l.top == Look::Dress ? l.trim : cloth * .8f;
        const float front = std::max(.17f, .165f - std::min(knees[0].z, knees[1].z)),
                    behind = std::max(.17f, .150f + std::max(knees[0].z, knees[1].z)), low = dress ? .30f : .60f,
                    wide = dress ? .235f : .225f,
                    feet = std::max(std::fabs(s.foot[0].z), std::fabs(s.foot[1].z)) * (dress ? .55f : .2f);
        auto ring = [&](float y, float w, float f, float b, V3 c) {
            return Ring{{s.pelvis.x, y, s.pelvis.z * .5f + (b - f) * .5f}, w * W, (f + b) * .5f, c, s.hips * .5f};
        };
        const float hip = s.pelvis.y;
        q.sweep(
            std::array<Ring, 7>{
                {ring(hip + .05f, .168f, .122f, .122f, l.top == Look::Cardigan ? m : cloth),
                 ring(hip - .055f, .200f, .146f, .150f, l.top == Look::Cardigan ? m * .85f : cloth),
                 ring(hip - .058f, .190f, .138f, .142f, cloth), ring(hip - .10f, .205f, .150f, .155f, cloth),
                 ring(std::max(low + .10f, knees[0].y * .5f + knees[1].y * .5f), .222f, front, behind, cloth),
                 ring(low + .035f, wide, front * .95f + feet, behind * .8f + feet, cloth),
                 ring(low, wide + .004f, front * .95f + feet, behind * .8f + feet, dress ? hem : dark)}},
            {1, 0, 0}, trunk, false, false);
    }
    if (arm != Arm::Fists) {
        const V3 lift = norm(mix(fwd[1], V3{0, (hands[1].y - 1.44f) / .60f, -1}, smooth(.1f, .8f, armUp)));
        weapon(q, arm, hands[1] + lift * .055f + V3{0, .015f, 0}, lift, hands[0]);
    }
    if (carrying) {
        const V3 mid = (hands[0] + hands[1]) * .5f + V3{0, -.10f, -.115f};
        drawCrate(out, {f(mid.x, mid.y, mid.z), f.x, f.y, f.z});
    }
}
void drawKeys(Shape& out, V3 at, float swing, float flat) {
    // Hanging from the ring at `at`; `flat` lays them down in a palm
    Builder put{out};
    const V3 steel{.46f, .44f, .40f}, brass{.50f, .34f, .11f}, leather{.60f, .15f, .045f};
    auto hang = [&](float lean, float turn, float lie) {
        const V3 up = norm(V3{std::sin(lean + swing), std::cos(lean + swing) * (1 - lie), lie}),
                 side = norm(cross(up, V3{std::sin(turn), 0, std::cos(turn)} + V3{0, lie, 0}));
        return Frame{at, side, up, norm(cross(side, up))};
    };
    { // the ring
        const Frame f = hang(0, .5f, flat);
        for (int i = 0; i < 10; ++i) {
            const float a = kTau * float(i) / 10;
            const V3 c = f(std::cos(a) * .014f, std::sin(a) * .014f, 0), x = f.x * -std::sin(a) + f.y * std::cos(a);
            put.block({c, x, f.z, norm(cross(x, f.z))}, {-.0052f, -.0011f, -.0011f}, {.0052f, .0011f, .0011f}, steel,
                      kind::Gloss);
        }
    }
    auto key = [&](Frame f, V3 col, float size) { // a round head with a hole in it, a blade, and teeth on one side
        f.o = f.o - f.y * .012f;
        for (int i = 0; i < 8; ++i) {
            const float a = kTau * float(i) / 8;
            const V3 c = f(std::cos(a) * .0085f * size, (-.011f + std::sin(a) * .0085f) * size, 0),
                     x = f.x * -std::sin(a) + f.y * std::cos(a);
            put.block({c, x, f.z, norm(cross(x, f.z))}, {-.0048f * size, -.0013f, -.0032f * size},
                      {.0048f * size, .0013f, .0032f * size}, col, kind::Gloss);
        }
        put.block(f, V3{-.0032f, -.056f, -.0011f} * size, V3{.0032f, -.019f, .0011f} * size, col, kind::Gloss);
        for (int i = 0; i < 4; ++i)
            put.block(f, V3{.0030f, -.054f + .007f * float(i), -.0010f} * size,
                      V3{.0056f + .0016f * float(i % 2), -.050f + .007f * float(i), .0010f} * size, col, kind::Gloss);
    };
    key(hang(-.20f, .25f, flat), steel, 1.05f);
    key(hang(.10f, 1.0f, flat * .9f), brass, .86f);
    { // a leather tag, rubbed pale at the edge
        Frame f = hang(.42f, -.2f, flat);
        f.o = f.o - f.y * .012f;
        put.block(f, {-.0110f, -.052f, -.0016f}, {.0110f, -.006f, .0016f}, leather * .55f);
        put.block(f, {-.0090f, -.050f, -.0022f}, {.0090f, -.008f, .0022f}, leather);
        put.block(f, {-.0035f, -.014f, -.0028f}, {.0035f, -.010f, .0028f}, brass, kind::Gloss);
    }
}
void Figures::draw(Shape& out, const Folk& folk, V3 eye, float time, float dt, float ahead, float swing) {
    was.resize(folk.all.size());
    tense += ((folk.awake() > 0 ? 1.f : 0.f) - tense) * (1 - std::exp(-dt * 5));
    for (size_t i = 0; i < folk.all.size(); ++i) {
        const Body& b = folk.all[i];
        Was& w = was[i];
        const bool door = i == 0 && b.away && swing > 0;
        if (b.away && !door) {
            w.known = false;
            continue;
        }
        const V3 at = b.pos + (b.held > 0 || door ? V3{} : b.vel * ahead);
        const float far = len(at - eye);
        if (far > 260)
            continue;
        Stance s = stanceOf(b, time + float(i) * 1.7f, i == 0 || b.mind.awake ? tense : 0, door ? 1 - swing : 0);
        if (b.gripping > 0) { // the hand that is nearer, as far as an arm goes
            const V3 d = b.grip - at,
                     hold{dot(d, V3{std::cos(b.face), 0, -std::sin(b.face)}), d.y, -dot(d, b.forward())};
            V3& h = s.hand[hold.x > 0];
            h = mix(h, hold, b.gripping);
        }
        if (w.known && len(w.pos - b.pos) < 2) {
            // A blow grows out of whatever pose it began in, then keeps its snap; everything else eases over
            if (w.act != b.act || b.t < w.t)
                w.from = w.s;
            const bool sharp = b.striking() || b.act == Act::Fall;
            const float k = 1 - std::exp(-dt * 24);
            Stance q = sharp ? mix(w.from, s, smooth(0, .085f, b.t)) : mix(w.s, s, k);
            if (!sharp && b.busy()) // a leg caught in mid-stride has its own weight to stop
                for (int n = 0; n < 2; ++n)
                    q.foot[n] = mix(w.s.foot[n], s.foot[n], 1 - std::exp(-dt * 15));
            if (!b.busy()) // feet are never eased: they would slide
                for (int n = 0; n < 2; ++n)
                    q.foot[n] =
                        mix(w.s.foot[n], s.foot[n], w.act == b.act && b.t > .15f ? 1.f : 1 - std::exp(-dt * 15)),
                    q.toe[n] = s.toe[n];
            s = q;
        }
        // Nobody faces another way from one picture to the next
        const float turn = std::remainder(b.face - w.face, 6.2831853f);
        const float face = w.known ? w.face + std::clamp(turn, -11 * dt, 11 * dt) : b.face;
        w.pos = b.pos, w.face = face, w.t = b.t, w.act = b.act, w.known = true;
        if (door)
            w.feet.known = false;
        else
            w.feet.hold(b, at, face, s, dt);
        w.s = s; // with the feet where they really are
        Look l = lookOf(b.look);
        if (b.hurt > 0) { // a flash of light, the way a drawing would say it
            const float k = b.hurt * b.hurt * .35f;
            for (V3* c : {&l.skin, &l.main, &l.trim, &l.legs})
                *c = mix(*c, V3{.9f, .55f, .35f}, k);
        }
        drawFigure(out, at, face, s, l,
                   far < 11                          ? Close::Near
                   : far < 32 || b.arm != Arm::Fists ? Close::Mid
                                                     : Close::Far,
                   b.arm, std::max(b.aim, b.act == Act::Reload ? .5f : 0.f), b.carrying);
        if (b.settled > .5f && (b.habit == Habit::Call || b.habit == Habit::Write)) { // a phone, its light on the face
            const V3 r{std::cos(face), 0, -std::sin(face)}, z{std::sin(face), 0, std::cos(face)}, h = s.hand[1];
            const bool call = b.habit == Habit::Call;
            const V3 up = call ? norm(V3{0, 1, 0} + z * .35f) : norm(V3{0, .75f, 0} - z * .6f),
                     out2 = call ? r : norm(cross(r, up));
            const V3 o =
                at + r * (h.x - (call ? .02f : .045f)) + V3{0, h.y + .05f, 0} + z * (h.z - (call ? 0.f : .04f));
            Builder put{out};
            const Frame p{o, call ? z : r, up, out2};
            put.block(p, {-.036f, -.075f, -.005f}, {.036f, .075f, .005f}, {.02f, .02f, .025f}, kind::Gloss);
            put.block(p, {-.032f, -.068f, call ? -.0065f : .005f}, {.032f, .068f, call ? -.005f : .0065f},
                      {.45f, .60f, .75f}, kind::Lit);
        }
    }
}
