// Nyuki, the bee: a short tall car with a rack on its roof. The paint, the stripes and where the glass is are worked
// out by the shader (kCarF, PLAIN); this is only its shape. Heights here are from the road.
#include "render/carshape.hpp"

#include <array>
namespace {
using Row = std::array<float, 5>;
const std::vector<Row> kBody = { // z, half, floor, belt, top
    {-1.66f, .60f, .30f, .56f, .66f}, {-1.60f, .69f, .24f, .64f, .75f}, {-1.25f, .735f, .19f, .70f, .84f},
    {-.72f, .745f, .18f, .75f, .90f}, {.4f, .75f, .18f, .78f, .92f},    {1.2f, .745f, .20f, .80f, .93f},
    {1.60f, .71f, .27f, .79f, .92f},  {1.66f, .66f, .32f, .74f, .88f}};
const std::vector<Row> kHouse = { // z, foot half, roof half, height
    {-.88f, .64f, .55f, .90f, 0},  {-.40f, .65f, .57f, 1.24f, 0}, {-.10f, .655f, .58f, 1.36f, 0},
    {.6f, .655f, .58f, 1.385f, 0}, {1.18f, .65f, .56f, 1.34f, 0}, {1.45f, .64f, .54f, 1.18f, 0},
    {1.62f, .62f, .52f, .92f, 0}};
Row along(const std::vector<Row>& t, float z) { // a smooth curve through the rows
    size_t k = 0;
    while (k + 2 < t.size() && t[k + 1][0] < z)
        ++k;
    const float w = t[k + 1][0] - t[k][0], x = clamp01((z - t[k][0]) / w), x2 = x * x, x3 = x2 * x;
    Row o{};
    for (size_t j = 0; j < 5; ++j) {
        const float a = t[k][j], b = t[k + 1][j], m0 = k ? (b - t[k - 1][j]) / (t[k + 1][0] - t[k - 1][0]) * w : b - a,
                    m1 = k + 2 < t.size() ? (t[k + 2][j] - a) / (t[k + 2][0] - t[k][0]) * w : b - a;
        o[j] = (2 * x3 - 3 * x2 + 1) * a + (x3 - 2 * x2 + x) * m0 + (3 * x2 - 2 * x3) * b + (x3 - x2) * m1;
    }
    return o;
}
struct Point {
    V3 p;
    float u = 0, v = 0;
};
/// Both halves of a skin. `at(t, f)`: t runs from nose to tail, f from the outside to the middle.
template <class At> void sheet(Builder& b, int nz, int np, At at) {
    for (float side : {1.f, -1.f}) {
        auto on = [&](int i, int j) {
            Point q = at(float(i) / float(nz), float(j) / float(np));
            q.p.x *= side;
            return q;
        };
        const unsigned first = unsigned(b.s.v.size()), row = unsigned(np) + 1;
        for (int i = 0; i <= nz; ++i)
            for (int j = 0; j <= np; ++j) {
                const V3 du = on(std::min(nz, i + 1), j).p - on(std::max(0, i - 1), j).p,
                         dv = on(i, std::min(np, j + 1)).p - on(i, std::max(0, j - 1)).p;
                V3 n = cross(dv, du) * side;
                if (j == 0 || j == np)
                    n.x = 0; // the halves meet without a seam
                const Point q = on(i, j);
                b.corner(q.p, norm(n), {.7f, .4f, .04f}, kind::Paintwork, q.u, q.v);
            }
        for (unsigned i = 0; i < unsigned(nz); ++i)
            for (unsigned j = 0; j < unsigned(np); ++j) {
                const unsigned a = first + i * row + j;
                if (side > 0)
                    b.quad(a, a + 1, a + row + 1, a + row);
                else
                    b.quad(a, a + row, a + row + 1, a + 1);
            }
    }
}
template <size_t N> V3 between(const V3 (&c)[N], float f) {
    const float q = f * float(N - 1);
    const size_t k = std::min(N - 2, size_t(q));
    return mix(c[k], c[k + 1], q - float(k));
}
} // namespace
Shape nyukiBody() {
    Shape s;
    Builder b{s};
    const Frame f;
    const V3 black{.016f, .016f, .018f}, chrome{.42f, .40f, .36f}, lamp{1.9f, 1.6f, 1.1f}, red{1.f, .035f, .02f},
        amber{1.3f, .5f, .06f};
    const float z0 = kBody.front()[0], z1 = kBody.back()[0];
    sheet(b, 56, 32, [&](float t, float g) {
        const float z = mix(z0, z1, t);
        const Row r = along(kBody, z);
        const float w = r[1], lo = r[2], belt = r[3], top = r[4];
        const V3 c[] = {{0, lo, z},
                        {w * .88f, lo, z},
                        {w * .985f, lo + .07f, z},
                        {w, mix(lo, belt, .50f), z},
                        {w * .99f, mix(lo, belt, .80f), z},
                        {w * .968f, belt, z},
                        {w * .908f, mix(belt, top, .71f), z},
                        {w * .55f, top, z},
                        {0, top + .014f, z}};
        return Point{between(c, g)};
    });
    for (float end : {z0, z1}) { // nose and tail, slightly bowed
        const Row r = along(kBody, end);
        const float way = end == z0 ? -1.f : 1.f;
        constexpr int A = 16, B = 7;
        auto at = [&](int i, int j) {
            const float u = float(i) / (A / 2) - 1, v = float(j) / B, bow = std::sin(v * 3.14159f);
            return V3{u * r[1] * mix(.93f, 1.f, bow) * (1 - .10f * smooth(.75f, 1, v)),
                      mix(r[2], r[4], v) + (j == B ? .014f * (1 - u * u) : 0),
                      end + way * .05f * bow * (1 - u * u * u * u)};
        };
        const unsigned first = unsigned(s.v.size());
        for (int i = 0; i <= A; ++i)
            for (int j = 0; j <= B; ++j) {
                const V3 du = at(std::min(A, i + 1), j) - at(std::max(0, i - 1), j),
                         dv = at(i, std::min(B, j + 1)) - at(i, std::max(0, j - 1));
                b.corner(at(i, j), norm(cross(du, dv) * way), {.7f, .4f, .04f}, kind::Paintwork);
            }
        for (unsigned i = 0; i < unsigned(A); ++i)
            for (unsigned j = 0; j < unsigned(B); ++j) {
                const unsigned a = first + i * (B + 1) + j;
                if (way > 0)
                    b.quad(a, a + B + 1, a + B + 2, a + 1);
                else
                    b.quad(a, a + 1, a + B + 2, a + B + 1);
            }
    }
    const float g0 = kHouse.front()[0], g1 = kHouse.back()[0];
    sheet(b, 40, 16, [&](float t, float g) {
        const float z = mix(g0, g1, t);
        const Row r = along(kHouse, z);
        const float y0 = along(kBody, z)[4] - .05f, h = std::max(r[3], y0 + .01f);
        const V3 c[] = {{r[1] + .045f, y0, z},
                        {mix(r[1], r[2], .5f) + .02f, mix(y0, h, .52f), z},
                        {r[2] + .02f, h - .045f, z},
                        {r[2] * .82f, h, z},
                        {0, h + .016f, z}};
        const V3 p = between(c, g);
        // How far up the window line, and one more than how far across: that is all the shader needs to cut the glass
        return Point{p, (p.y - y0 - .05f) / std::max(.02f, h - y0 - .05f), 1 + p.x / r[2]};
    });
    auto round = [&](V3 p, float r, float way, V3 c) {
        b.ball(p + V3{0, 0, way * .012f}, {r, r, .03f}, c, 14, 6, kind::Lit);
    };
    for (float e : {-1.f, 1.f}) {
        round({e * .47f, .615f, -1.655f}, .104f, -1, lamp);
        b.tube({e * .47f, .615f, -1.62f}, {e * .47f, .615f, -1.668f}, .128f, .122f, chrome, 18, kind::Metal);
        auto box = [&](V3 lo, V3 hi, V3 c, float k) {
            b.block(f, {std::min(e * lo.x, e * hi.x), lo.y, lo.z}, {std::max(e * lo.x, e * hi.x), hi.y, hi.z}, c, k);
        };
        box({.60f, .60f, 1.655f}, {.70f, .80f, 1.70f}, red, kind::Lit);
        box({.60f, .80f, 1.655f}, {.70f, .86f, 1.70f}, amber, kind::Lit);
        box({.744f, .70f, .22f}, {.765f, .725f, .38f}, chrome, kind::Metal);
        b.tube({e * .66f, .94f, -.46f}, {e * .77f, .97f, -.46f}, .014f, .012f, black, 5, kind::Matt);
        b.ball({e * .82f, .985f, -.46f}, {.075f, .052f, .045f}, chrome * .8f, 9, 6, kind::Gloss);
        b.tube({e * .52f, 1.45f, -.10f}, {e * .52f, 1.45f, .92f}, .014f, .014f, black, 5, kind::Matt);
    }
    for (int i = 0; i < 4; ++i)
        b.block(f, {-.32f, .545f + .04f * float(i), -1.72f}, {.32f, .560f + .04f * float(i), -1.66f}, black,
                kind::Matt);
    b.tube({-.72f, .36f, -1.70f}, {.72f, .36f, -1.70f}, .045f, .045f, chrome, 9, kind::Metal);
    b.tube({-.72f, .38f, 1.73f}, {.72f, .38f, 1.73f}, .045f, .045f, chrome, 9, kind::Metal);
    b.block(f, {-.24f, .40f, -1.765f}, {.24f, .50f, -1.745f}, {.62f, .60f, .55f}, kind::Plain);
    b.block(f, {-.24f, .44f, 1.725f}, {.24f, .54f, 1.745f}, {.70f, .50f, .05f}, kind::Plain);
    b.tube({.40f, .25f, 1.5f}, {.40f, .25f, 1.80f}, .024f, .024f, chrome, 8, kind::Metal);
    for (float z : {-.05f, .85f}) // the rack, and what it always carries
        b.tube({-.58f, 1.45f, z}, {.58f, 1.45f, z}, .014f, .014f, black, 5, kind::Matt);
    b.tube({.08f, 1.455f, .42f}, {.08f, 1.56f, .42f}, .24f, .24f, {.024f, .024f, .026f}, 18, kind::Matt);
    b.tube({.08f, 1.455f, .42f}, {.08f, 1.575f, .42f}, .19f, .19f, {.30f, .28f, .25f}, 18, kind::Matt);
    b.ball({.08f, 1.572f, .42f}, {.21f, .014f, .21f}, {.05f, .05f, .05f}, 14, 4, kind::Gloss);
    b.ball({.08f, 1.580f, .42f}, {.15f, .016f, .15f}, {.34f, .31f, .28f}, 14, 4, kind::Gloss);
    for (Vtx& v : s.v)
        v.p.y -= .48f;
    return s;
}
Shape nyukiWheel(const CarSpec& spec) { // axle along x, outer face at +x: pressed steel, painted once
    Shape s;
    Builder b{s};
    const float R = spec.radius, W = .082f;
    const V3 rubber{.022f, .021f, .022f}, metal{.46f, .43f, .38f};
    b.tube({-W, 0, 0}, {W, 0, 0}, R, R, rubber, 26, kind::Matt);
    auto disc = [&](float x, float r0, float r1, V3 c, float k, float dish) {
        for (int i = 0; i < 26; ++i) {
            const float a = 6.2831853f * float(i) / 26, q = 6.2831853f * float(i + 1) / 26;
            auto p = [&](float t, float r, float out) { return V3{out, std::cos(t) * r, std::sin(t) * r}; };
            b.face(p(a, r0, x), p(a, r1, x + dish), p(q, r1, x + dish), p(q, r0, x), c, k);
        }
    };
    disc(-W, .001f, R, rubber * .6f, kind::Matt, 0);
    disc(W + .002f, R * .68f, R, rubber, kind::Matt, 0);
    disc(W - .010f, R * .10f, R * .70f, metal, kind::Gloss, .014f);
    for (int i = 0; i < 8; ++i) {
        const float a = .7854f * float(i);
        b.ball({W, std::cos(a) * R * .48f, std::sin(a) * R * .48f}, {.006f, .022f, .022f}, {.016f, .016f, .018f}, 7, 5,
               kind::Matt);
    }
    b.ball({W, 0, 0}, {.028f, R * .20f, R * .20f}, metal * 1.2f, 10, 6, kind::Gloss);
    return s;
}
