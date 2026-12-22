#include "render/shapes.hpp"
void Builder::face(V3 a, V3 b, V3 c, V3 d, V3 col, float k, float u0, float v0, float u1, float v1) {
    const V3 n = norm(cross(b - a, d - a));
    const unsigned i = corner(a, n, col, k, u0, v1);
    corner(b, n, col, k, u1, v1);
    corner(c, n, col, k, u1, v0);
    corner(d, n, col, k, u0, v0);
    quad(i, i + 1, i + 2, i + 3);
}
void Builder::block(const Frame& f, V3 lo, V3 hi, V3 c, float k) {
    face(f(lo.x, lo.y, hi.z), f(hi.x, lo.y, hi.z), f(hi.x, hi.y, hi.z), f(lo.x, hi.y, hi.z), c, k);
    face(f(hi.x, lo.y, lo.z), f(lo.x, lo.y, lo.z), f(lo.x, hi.y, lo.z), f(hi.x, hi.y, lo.z), c, k);
    face(f(hi.x, lo.y, hi.z), f(hi.x, lo.y, lo.z), f(hi.x, hi.y, lo.z), f(hi.x, hi.y, hi.z), c * .82f, k);
    face(f(lo.x, lo.y, lo.z), f(lo.x, lo.y, hi.z), f(lo.x, hi.y, hi.z), f(lo.x, hi.y, lo.z), c * .82f, k);
    face(f(lo.x, hi.y, hi.z), f(hi.x, hi.y, hi.z), f(hi.x, hi.y, lo.z), f(lo.x, hi.y, lo.z), c, k);
}
void Builder::tube(V3 a, V3 b, float ra, float rb, V3 col, int sides, float k) {
    const V3 d = norm(b - a), x = norm(cross(d, std::fabs(d.y) > .9f ? V3{1, 0, 0} : V3{0, 1, 0})), y = cross(d, x);
    const unsigned v = unsigned(s.v.size());
    for (int i = 0; i <= sides; ++i) {
        const float q = 6.2831853f * float(i) / float(sides);
        const V3 o = x * std::cos(q) + y * std::sin(q);
        corner(a + o * ra, o, col, k);
        corner(b + o * rb, o, col, k);
    }
    for (unsigned i = 0; i < unsigned(sides); ++i)
        quad(v + i * 2, v + i * 2 + 2, v + i * 2 + 3, v + i * 2 + 1);
}
void Builder::ball(V3 m, V3 r, V3 col, int around, int down, float k) {
    const unsigned v = unsigned(s.v.size());
    for (int j = 0; j <= down; ++j)
        for (int i = 0; i <= around; ++i) {
            const float t = 6.2831853f * float(i) / float(around), p = 3.14159265f * float(j) / float(down);
            const V3 o{std::sin(p) * std::cos(t), std::cos(p), std::sin(p) * std::sin(t)};
            corner(m + V3{o.x * r.x, o.y * r.y, o.z * r.z}, o, col, k);
        }
    for (unsigned j = 0; j < unsigned(down); ++j)
        for (unsigned i = 0; i < unsigned(around); ++i) {
            const unsigned a = v + j * unsigned(around + 1) + i, b = a + unsigned(around) + 1;
            quad(a, a + 1, b + 1, b);
        }
}
void Builder::crown(V3 c, float rx, float ry, V3 col, int around, int down) {
    const unsigned v = unsigned(s.v.size());
    for (int j = 0; j <= down; ++j)
        for (int i = 0; i <= around; ++i) {
            const float th = 6.2831853f * float(i % around) / float(around), ph = 3.14159265f * float(j) / float(down);
            const float k = 1 + .20f * std::sin(th * 3 + c.x) + .12f * std::sin(th * 5 + c.z) +
                            .07f * std::sin(th * 9 + float(j) * 2);
            V3 o{std::sin(ph) * std::cos(th) * k, std::cos(ph), std::sin(ph) * std::sin(th) * k};
            if (o.y < 0)
                o.y *= .30f;
            const float lit = smooth(-.3f, 1, o.y + .25f * (k - 1));
            corner(c + V3{o.x * rx, o.y * ry, o.z * rx}, norm({o.x, o.y * 2.2f + .1f, o.z}),
                   mix(col * .34f, col * 1.25f + V3{.018f, .012f, 0}, lit), kind::Plain, std::min(.22f, ry * .16f));
        }
    for (unsigned j = 0; j < unsigned(down); ++j)
        for (unsigned i = 0; i < unsigned(around); ++i) {
            const unsigned a = v + j * unsigned(around + 1) + i, b = a + unsigned(around) + 1;
            quad(a, a + 1, b + 1, b);
        }
}
void Builder::triangle(V3 a, V3 b, V3 c, V3 col, float sway) {
    const unsigned v = corner(a, {0, 1, 0}, col, kind::Plain, 0);
    corner(b, {0, 1, 0}, col, kind::Plain, 0);
    corner(c, {0, 1, 0}, col, kind::Plain, sway);
    for (unsigned k : {0u, 1u, 2u, 0u, 2u, 1u})
        s.i.push_back(v + k);
}
void Builder::soften(size_t from, size_t firstIndex) {
    for (size_t i = from; i < s.v.size(); ++i)
        s.v[i].n = {0, 0, 0};
    for (size_t i = firstIndex; i + 2 < s.i.size(); i += 3) {
        Vtx &a = s.v[s.i[i]], &b = s.v[s.i[i + 1]], &c = s.v[s.i[i + 2]];
        const V3 n = cross(b.p - a.p, c.p - a.p);
        a.n += n;
        b.n += n;
        c.n += n;
    }
    for (size_t i = from; i < s.v.size(); ++i)
        s.v[i].n = norm(s.v[i].n);
}
