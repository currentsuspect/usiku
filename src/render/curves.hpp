#pragma once
#include "render/carshape.hpp"

#include <array>
/// What the small cars are bent from: a body and a house, each a few cross sections with a smooth skin over them.
namespace curves {
using Row = std::array<float, 5>;
inline Row along(const std::vector<Row>& t, float z) { // a smooth curve through the rows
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
/// The whole skin. Body rows: z, half, floor, belt, top. House rows: z, foot half, roof half, height.
inline void shell(Builder& b, const std::vector<Row>& kBody, const std::vector<Row>& kHouse) {
    Shape& s = b.s;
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
}
} // namespace curves
