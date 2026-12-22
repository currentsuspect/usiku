#include "render/life.hpp"

#include <array>
namespace {
Vtx v0(V3 p, V3 n, V3 c, float k, float u = 0, float v = 0) {
    return {p, n, {c.x, c.y, c.z, k}, u, v};
}
struct Fr {
    V3 o, x, y, z;
    V3 operator()(float a, float b, float c) const { return o + x * a + y * b + z * c; }
};
void face(Shape& s, V3 a, V3 b, V3 c, V3 d, V3 col, float k) {
    const V3 n = norm(cross(b - a, d - a));
    const unsigned v = unsigned(s.v.size());
    for (V3 p : {a, b, c, d})
        s.v.push_back(v0(p, n, col, k));
    for (unsigned i : {0u, 1u, 2u, 0u, 2u, 3u})
        s.i.push_back(v + i);
}
void block(Shape& s, const Fr& f, V3 l, V3 h, V3 c, float k = .4f) {
    face(s, f(l.x, l.y, h.z), f(h.x, l.y, h.z), f(h.x, h.y, h.z), f(l.x, h.y, h.z), c, k);
    face(s, f(h.x, l.y, l.z), f(l.x, l.y, l.z), f(l.x, h.y, l.z), f(h.x, h.y, l.z), c, k);
    face(s, f(h.x, l.y, h.z), f(h.x, l.y, l.z), f(h.x, h.y, l.z), f(h.x, h.y, h.z), c * .85f, k);
    face(s, f(l.x, l.y, l.z), f(l.x, l.y, h.z), f(l.x, h.y, h.z), f(l.x, h.y, l.z), c * .85f, k);
    face(s, f(l.x, h.y, h.z), f(h.x, h.y, h.z), f(h.x, h.y, l.z), f(l.x, h.y, l.z), c, k);
}
void limb(Shape& s, V3 a, V3 b, float ra, float rb, V3 c, int N = 5) {
    const V3 d = norm(b - a), x = norm(cross(d, std::fabs(d.y) > .9f ? V3{1, 0, 0} : V3{0, 1, 0})), y = cross(d, x);
    const unsigned v = unsigned(s.v.size());
    for (int i = 0; i <= N; ++i) {
        const float q = 6.2831853f * float(i) / float(N);
        const V3 o = x * std::cos(q) + y * std::sin(q);
        s.v.push_back(v0(a + o * ra, o, c, .4f));
        s.v.push_back(v0(b + o * rb, o, c, .4f));
    }
    for (unsigned i = 0; i < unsigned(N); ++i)
        for (unsigned k : {0u, 2u, 3u, 0u, 3u, 1u})
            s.i.push_back(v + i * 2 + k);
}
void ball(Shape& s, V3 m, V3 r, V3 c, int A = 7, int B = 5) {
    const unsigned v = unsigned(s.v.size());
    for (int j = 0; j <= B; ++j)
        for (int i = 0; i <= A; ++i) {
            const float t = 6.2831853f * float(i) / float(A), p = 3.14159265f * float(j) / float(B);
            const V3 o{std::sin(p) * std::cos(t), std::cos(p), std::sin(p) * std::sin(t)};
            s.v.push_back(v0(m + V3{o.x * r.x, o.y * r.y, o.z * r.z}, o, c, .4f));
        }
    for (unsigned j = 0; j < unsigned(B); ++j)
        for (unsigned i = 0; i < unsigned(A); ++i) {
            const unsigned a = v + j * unsigned(A + 1) + i, b = a + unsigned(A) + 1;
            for (unsigned k : {a, a + 1, b + 1, a, b + 1, b})
                s.i.push_back(k);
        }
}
const V3 cloth[] = {{.55f, .10f, .06f}, {.08f, .30f, .34f}, {.62f, .42f, .08f}, {.24f, .10f, .30f},
                    {.60f, .54f, .44f}, {.10f, .22f, .10f}, {.62f, .24f, .06f}};
} // namespace
Shape vehicle(int kind, int look) { // in its own space: x right, y up from the road, -z ahead
    Shape s;
    const Fr f{{}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    const V3 body[] = {{.60f, .52f, .38f}, {.06f, .28f, .32f}, {.55f, .09f, .05f}, {.20f, .06f, .24f}},
             trim[] = {{.62f, .20f, .04f}, {.70f, .48f, .08f}, {.72f, .62f, .42f}, {.65f, .30f, .05f}};
    const V3 c = body[look & 3], t = trim[look & 3], glass{.012f, .014f, .020f}, black{.015f, .015f, .017f};
    auto wheel = [&](float x, float z, float r, float w) {
        limb(s, {x - w, r, z}, {x + w, r, z}, r, r, black, 12);
        for (float e : {-1.f, 1.f}) {
            const unsigned v = unsigned(s.v.size());
            s.v.push_back(v0({x + w * e, r, z}, {e, 0, 0}, {.30f, .28f, .26f}, .5f));
            for (int i = 0; i <= 12; ++i) {
                const float q = 6.2831853f * float(i) / 12;
                s.v.push_back(v0({x + w * e, r + r * .62f * std::cos(q), z + r * .62f * std::sin(q)}, {e, 0, 0},
                                 {.24f, .22f, .20f}, .5f));
            }
            for (unsigned i = 0; i < 12; ++i) {
                s.i.push_back(v);
                s.i.push_back(v + (e > 0 ? 1 + i : 2 + i));
                s.i.push_back(v + (e > 0 ? 2 + i : 1 + i));
            }
        }
    };
    auto loft = [&](std::vector<std::array<float, 5>> P,
                    V3 col) { // z, half width, foot, shoulder, top: a van with soft edges
        const unsigned v = unsigned(s.v.size());
        constexpr unsigned K = 10;
        for (auto& p : P) {
            const float q[K][2] = {{p[1] * .92f, p[2]},         {p[1], p[2] + .12f}, {p[1], p[3]},
                                   {p[1] * .93f, p[4] - .10f},  {p[1] * .80f, p[4]}, {-p[1] * .80f, p[4]},
                                   {-p[1] * .93f, p[4] - .10f}, {-p[1], p[3]},       {-p[1], p[2] + .12f},
                                   {-p[1] * .92f, p[2]}};
            for (auto& e : q)
                s.v.push_back(v0({e[0], e[1], p[0]}, {}, col, .5f));
        }
        const size_t i0 = s.i.size();
        for (unsigned i = 0; i + 1 < P.size(); ++i)
            for (unsigned j = 0; j + 1 < K; ++j)
                for (unsigned k : {0u, 1u, K + 1, 0u, K + 1, K})
                    s.i.push_back(v + i * K + j + k);
        for (unsigned j = 1; j + 1 < K; ++j) {
            for (unsigned k : {0u, j + 1, j})
                s.i.push_back(v + k);
            const unsigned e = v + unsigned(P.size() - 1) * K;
            for (unsigned k : {0u, j, j + 1})
                s.i.push_back(e + k);
        }
        for (size_t i = i0; i < s.i.size(); i += 3) {
            Vtx &a = s.v[s.i[i]], &b = s.v[s.i[i + 1]], &d = s.v[s.i[i + 2]];
            const V3 n = cross(b.p - a.p, d.p - a.p);
            a.n += n;
            b.n += n;
            d.n += n;
        }
        for (size_t i = v; i < s.v.size(); ++i)
            s.v[i].n = norm(s.v[i].n);
    };
    if (kind == 0) {
        loft({{-2.38f, .74f, .32f, .74f, .92f},
              {-2.25f, .85f, .26f, .84f, 1.08f},
              {-1.85f, .89f, .24f, 1.05f, 1.32f},
              {-1.15f, .90f, .24f, 1.25f, 2.02f},
              {-.85f, .90f, .24f, 1.3f, 2.10f},
              {1.9f, .90f, .24f, 1.3f, 2.12f},
              {2.28f, .87f, .28f, 1.2f, 2.02f},
              {2.36f, .82f, .34f, 1.0f, 1.86f}},
             c);
        face(s, {.74f, 1.30f, -1.94f}, {-.74f, 1.30f, -1.94f}, {-.66f, 1.93f, -1.265f}, {.66f, 1.93f, -1.265f}, glass,
             .5f);
        for (float e : {-1.f, 1.f}) {
            const float x = .907f * e;
            for (int i = 0; i < 4; ++i) {
                const float a = -1.05f + .80f * float(i), b = a + .70f;
                if (e > 0)
                    face(s, {x, 1.28f, b}, {x, 1.28f, a}, {x - .05f * e, 1.80f, a}, {x - .05f * e, 1.80f, b}, glass,
                         .5f);
                else
                    face(s, {x, 1.28f, a}, {x, 1.28f, b}, {x - .05f * e, 1.80f, b}, {x - .05f * e, 1.80f, a}, glass,
                         .5f);
            }
            for (int i = 0; i < 9; ++i) {
                const float a = -1.9f + .44f * float(i), b = a + .40f;
                const V3 q = i % 3 == 0 ? t : i % 3 == 1 ? V3{.03f, .03f, .035f} : V3{.62f, .56f, .42f};
                const V3 p0{x, .70f, a}, p1{x, .70f, b}, p2{x, .98f, b + .12f}, p3{x, .98f, a + .12f};
                if (e > 0)
                    face(s, p1, p0, p3, p2, q, .5f);
                else
                    face(s, p0, p1, p2, p3, q, .5f);
            }
        } // zigzag down the side
        face(s, {.70f, 1.35f, 2.345f}, {.70f, 1.80f, 2.31f}, {-.70f, 1.80f, 2.31f}, {-.70f, 1.35f, 2.345f}, glass, .5f);
        block(s, f, {-.62f, 2.10f, -1.0f}, {.62f, 2.30f, -.86f}, t * 1.4f, .9f);
        for (float x : {-.6f, .6f})
            block(s, f, {x - .03f, 2.12f, -.4f}, {x + .03f, 2.24f, 1.9f}, black);
        for (int i = 0; i < 3; ++i)
            block(s, f, {-.55f + .3f * float(i), 2.14f, -.1f + .6f * float(i)},
                  {-.05f + .25f * float(i), 2.45f + .1f * float(i), .6f + .55f * float(i)},
                  cloth[size_t(look + i) % 7] * .7f);
        block(s, f, {-.88f, .24f, -2.44f}, {.88f, .44f, -2.28f}, black);
        block(s, f, {-.88f, .28f, 2.3f}, {.88f, .46f, 2.42f}, black);
        for (float x : {-.78f, .78f})
            for (float z : {-1.5f, 1.45f})
                wheel(x, z, .33f, .12f);
        for (float x : {-.58f, .58f}) {
            block(s, f, {x - .14f, .66f, -2.42f}, {x + .14f, .80f, -2.30f}, {1.8f, 1.5f, 1.05f}, .9f);
            block(s, f, {x * 1.28f - .06f, .75f, 2.30f}, {x * 1.28f + .06f, 1.15f, 2.385f}, {1.1f, .03f, .02f}, .9f);
        }
    } else if (kind == 1) {
        wheel(0, -.62f, .30f, .045f);
        wheel(0, .62f, .30f, .06f);
        limb(s, {0, .32f, .62f}, {0, .62f, .1f}, .05f, .07f, black);
        limb(s, {0, .32f, -.62f}, {0, .95f, -.42f}, .03f, .03f, {.3f, .28f, .26f});
        ball(s, {0, .74f, -.18f}, {.15f, .14f, .27f}, t);
        block(s, f, {-.13f, .72f, .05f}, {.13f, .80f, .75f}, black);
        block(s, f, {-.12f, .34f, -.2f}, {.12f, .58f, .2f}, {.10f, .10f, .10f});
        limb(s, {-.32f, .98f, -.38f}, {.32f, .98f, -.38f}, .018f, .018f, black);
        block(s, f, {-.08f, .78f, -.60f}, {.08f, .92f, -.50f}, {1.8f, 1.5f, 1.05f}, .9f);
        block(s, f, {-.06f, .62f, .78f}, {.06f, .69f, .83f}, {1.1f, .03f, .02f}, .9f);
        for (int r = 0; r < 1 + (look & 1); ++r) {
            const float z = .18f + .36f * float(r);
            const V3 q = cloth[size_t(look * 3 + r * 2) % 7];
            limb(s, {0, .82f, z}, {0, 1.34f, z - .06f}, .15f, .17f, q, 7);
            ball(s, {0, 1.56f, z - .08f}, {.13f, .14f, .14f}, r ? V3{.08f, .045f, .03f} : t);
            for (float e : {-1.f, 1.f}) {
                limb(s, {e * .10f, .84f, z}, {e * .20f, .58f, z - .30f}, .075f, .06f, {.05f, .05f, .08f});
                limb(s, {e * .20f, .58f, z - .30f}, {e * .17f, .30f, z - .10f}, .055f, .045f, {.05f, .05f, .08f});
                limb(s, {e * .17f, 1.28f, z - .06f}, r ? V3{e * .12f, 1.05f, z - .30f} : V3{e * .30f, 1.0f, -.36f},
                     .05f, .04f, q * .9f);
            }
        }
    } else {
        loft({{-3.6f, 1.05f, .5f, 1.3f, 1.5f},
              {-3.5f, 1.12f, .45f, 1.5f, 2.3f},
              {-2.9f, 1.14f, .45f, 1.6f, 2.55f},
              {-1.95f, 1.14f, .45f, 1.6f, 2.55f}},
             c);
        face(s, {.95f, 1.55f, -3.57f}, {-.95f, 1.55f, -3.57f}, {-.9f, 2.2f, -3.50f}, {.9f, 2.2f, -3.50f}, glass, .5f);
        block(s, f, {-1.15f, .75f, -1.85f}, {1.15f, 1.0f, 3.6f}, black);
        for (float x : {-1.13f, 1.07f})
            block(s, f, {x, 1.0f, -1.85f}, {x + .06f, 1.75f, 3.6f}, t);
        block(s, f, {-1.13f, 1.0f, 3.52f}, {1.13f, 1.75f, 3.6f}, t); // sacks of tea under a net
        for (int i = 0; i < 12; ++i)
            ball(s, {-.55f + 1.1f * float(i & 1), 1.75f + .15f * float((i / 2) % 2), -1.4f + .86f * float(i / 2)},
                 {.62f, .55f, .56f}, V3{.34f, .27f, .15f} * (i % 3 ? 1.f : .8f), 8, 5);
        for (float x : {-.95f, .95f})
            for (float z : {-2.8f, 1.6f, 2.6f})
                wheel(x, z, .48f, .16f);
        for (float x : {-.8f, .8f}) {
            block(s, f, {x - .15f, .85f, -3.68f}, {x + .15f, 1.02f, -3.56f}, {1.8f, 1.5f, 1.05f}, .9f);
            block(s, f, {x * 1.15f - .1f, .80f, 3.58f}, {x * 1.15f + .1f, .95f, 3.64f}, {1.1f, .03f, .02f}, .9f);
        }
    }
    return s;
}
void Life::fill(const Track& t) {
    unsigned r = 5551;
    auto rnd = [&] {
        r = r * 1664525u + 1013904223u;
        return float((r >> 8) & 0xffff) / 65535.f;
    };
    const int n = int(t.pts.size());
    for (int i = 0; i < n; ++i) {
        const float vil = t.village[size_t(i)];
        const RoadPoint& q = t.at(i);
        const V3 flat = norm(V3{q.right.x, 0, q.right.z});
        auto spot = [&](float x, int at) {
            const RoadPoint& e = t.at(at);
            const V3 fl = norm(V3{e.right.x, 0, e.right.z});
            V3 o = e.p + fl * x;
            int h = at;
            h = ((h % n) + n) % n;
            o.y = t.ground(o.x, o.z, h).height;
            return o;
        };
        if (vil > .4f && rnd() < .62f) {
            Person p;
            const float sd = rnd() < .5f ? -1.f : 1.f;
            p.seed = rnd() * 50;
            p.scale = rnd() < .2f ? .68f : .94f + .12f * rnd();
            const float k = rnd();
            p.kind = k < .5f ? 0 : k < .85f ? 1 : 2;
            const float x = sd * (p.kind == 1 ? 8.4f + 2 * rnd() : 10.5f + 2.2f * rnd());
            p.o = p.a = spot(x, i);
            p.b = spot(x, i + 12 + int(14 * rnd()));
            p.face = std::atan2(-flat.x * -sd, -flat.z * -sd) + (rnd() - .5f) * 1.4f;
            people.push_back(p);
        } else if (vil <= 0 && i % 90 == 40) {
            Person p;
            p.seed = rnd() * 50;
            p.kind = 1;
            const float x = (rnd() < .5f ? -1.f : 1.f) * 8.6f;
            if (t.rail[size_t(i)])
                continue;
            p.a = p.o = spot(x, i);
            p.b = spot(x, i + 26);
            people.push_back(p);
        }
        if (vil > .6f && i % 23 == 0)
            fires.push_back(spot((i % 46 ? -1.f : 1.f) * 11.2f, i));
    }
}
void Life::draw(const Track& t, V3 eye, V3 car, float slide, float time, Shape& s) const {
    s.v.clear();
    s.i.clear();
    (void)t;
    for (const Person& p : people) {
        V3 o = p.o;
        float face2 = p.face, st = 0;
        const float T = time + p.seed;
        if (p.kind == 1) {
            const float L = len(p.b - p.a), u = std::fmod(T * 1.25f / L, 2.f), k = u < 1 ? u : 2 - u;
            o = mix(p.a, p.b, k);
            const V3 d = (p.b - p.a) * (u < 1 ? 1.f : -1.f);
            face2 = std::atan2(-d.x, -d.z);
            st = std::sin(T * 7.2f);
        }
        const V3 to = car - o;
        const float dd = len(o - eye), dc = len(to);
        if (dd > 150)
            continue; // they turn to look as you come through, and throw their arms up if you come through sideways
        const bool seen = dc < 26;
        if (seen && p.kind != 1)
            face2 = std::atan2(-to.x, -to.z);
        const float joy = dc < 45 ? smooth(.15f, .4f, slide) : 0, hop = joy * std::fabs(std::sin(T * 9)) * .14f;
        const float k = p.scale;
        const V3 z{std::sin(face2), 0, std::cos(face2)}, x{z.z, 0, -z.x};
        const Fr f{o + V3{0, hop, 0}, x * k, V3{0, k, 0}, z * k};
        const V3 skin{.085f, .045f, .028f}, top2 = cloth[size_t(p.seed * 7) % 7],
                                            leg = cloth[size_t(p.seed * 13 + 3) % 7] * .35f;
        const float sit = p.kind == 2 ? .42f : 0, br = .01f * std::sin(T * 1.8f),
                    lean = p.kind == 0 ? .03f * std::sin(T * .7f) : 0;
        const int N = dd < 50 ? 6 : 4;
        const bool dress = int(p.seed * 3) % 3 == 0;
        if (p.kind == 2)
            block(s, f, {-.22f, 0, -.1f}, {.22f, .42f, .25f}, {.12f, .07f, .04f});
        const V3 hip = f(lean, .88f - sit, 0), neck = f(lean * 2, 1.44f - sit + br, 0);
        limb(s, hip, neck, .15f * k, .165f * k, top2, N);
        ball(s, f(lean * 2.4f, 1.66f - sit + br, -.01f), V3{.105f, .125f, .115f} * k, skin, N, 4);
        if (int(p.seed * 5) % 3 == 0)
            ball(s, f(lean * 2.4f, 1.73f - sit + br, .02f), V3{.125f, .09f, .13f} * k, cloth[size_t(p.seed * 11) % 7],
                 N, 3);
        for (float e : {-1.f, 1.f}) {
            const float w = st * e * .24f;
            if (dress && p.kind != 2) {
                if (e > 0)
                    limb(s, hip, f(0, .28f, st * .03f), .16f * k, .25f * k, top2 * .8f, N + 1);
                limb(s, f(e * .08f, .3f, 0), f(e * .08f, .02f, w * .7f), .05f * k, .045f * k, skin, 4);
            } else if (p.kind == 2) {
                limb(s, f(e * .09f, .46f, 0), f(e * .11f, .47f, -.42f), .075f * k, .06f * k, leg, 4);
                limb(s, f(e * .11f, .47f, -.42f), f(e * .11f, .02f, -.45f), .06f * k, .05f * k, leg, 4);
            } else
                limb(s, f(e * .08f, .9f, 0), f(e * .09f, .02f, w), .085f * k, .055f * k, leg, N);
            const V3 sh = f(lean * 2 + e * .18f, 1.38f - sit, 0),
                     down = f(e * .24f, .92f - sit, -w * .8f - (p.kind == 2 ? .25f : 0)),
                     up = f(e * (.30f + .08f * std::sin(T * 11 + e)), 1.92f, -.05f), hand = mix(down, up, joy);
            limb(s, sh, hand, .055f * k, .035f * k, joy > .5f ? skin : top2 * .9f, 4);
        }
    }
    for (int g = 0; g < 3; ++g) { // cranes going home, three lines of them, always somewhere over the valley
        const float a = time * (.018f + .004f * float(g)) + 2.1f * float(g);
        const V3 m{470 + 330 * std::cos(a), 118 + 14 * float(g), -130 + 380 * std::sin(a)},
            d = norm({-330 * std::sin(a), 0, 380 * std::cos(a)}), sd{-d.z, 0, d.x};
        for (int i = 0; i < 9; ++i) {
            const float row = float((i + 1) / 2), e = i & 1 ? 1.f : -1.f, T = time * 5.2f - row * .6f + float(i);
            const V3 o = m - d * (row * 4.4f) + sd * (e * row * 3.8f) + V3{0, std::sin(time * .8f + float(i)) * .6f, 0};
            const float fl = std::sin(T) * .75f;
            const V3 c{.035f, .030f, .045f};
            auto tri = [&](V3 p, V3 q, V3 r2) {
                const unsigned v = unsigned(s.v.size());
                for (V3 z : {p, q, r2})
                    s.v.push_back(v0(z, {0, 1, 0}, c, .4f));
                for (unsigned k : {0u, 1u, 2u, 0u, 2u, 1u})
                    s.i.push_back(v + k);
            };
            tri(o + d * 1.5f, o - sd * .12f - d * .2f, o + sd * .12f - d * .2f);
            tri(o - d * 1.2f, o - sd * .15f + d * .2f, o + sd * .15f + d * .2f);
            for (float w : {-1.f, 1.f}) {
                const V3 el = o + sd * (w * .85f) + V3{0, fl * .55f, 0} + d * .15f,
                         tip = o + sd * (w * 1.75f) + V3{0, fl * 1.15f - .1f, 0} - d * .25f;
                tri(o + d * .35f, el, o - d * .35f);
                tri(el, tip, o - d * .3f + sd * (w * .5f));
            }
        }
    }
}
