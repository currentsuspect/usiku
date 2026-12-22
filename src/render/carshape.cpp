#include "render/carshape.hpp"

#include <array>
namespace {
Vtx vt(V3 p, V3 n, V3 c, float kind, float u = 0, float v = 0) {
    return {p, n, {c.x, c.y, c.z, kind}, u, v};
}
void quad(Shape& s, unsigned a, unsigned b, unsigned c, unsigned d) {
    Builder{s}.quad(a, b, c, d);
}
void soften(Shape& s, size_t from, size_t firstIndex) {
    Builder{s}.soften(from, firstIndex);
}
template <size_t N, size_t M>
std::array<float, M> along(const float (&t)[N][M],
                           float z) { // smooth curve through a table's rows, by its first column
    size_t k = 0;
    while (k + 2 < N && t[k + 1][0] < z)
        ++k;
    const float w = t[k + 1][0] - t[k][0], x = clamp01((z - t[k][0]) / w);
    std::array<float, M> o{};
    for (size_t j = 0; j < M; ++j) {
        const float a = t[k][j], b = t[k + 1][j];
        const float m0 = k ? (b - t[k - 1][j]) / (t[k + 1][0] - t[k - 1][0]) * w : b - a,
                    m1 = k + 2 < N ? (t[k + 2][j] - a) / (t[k + 2][0] - t[k][0]) * w : b - a;
        const float x2 = x * x, x3 = x2 * x;
        o[j] = (2 * x3 - 3 * x2 + 1) * a + (x3 - 2 * x2 + x) * m0 + (3 * x2 - 2 * x3) * b + (x3 - x2) * m1;
    }
    return o;
}
} // namespace
Shape carBody() {
    //          z      half   floor  belt   top   (heights from the road)
    static const float B[][5] = {
        {-2.13f, .60f, .25f, .45f, .50f},  {-2.06f, .76f, .19f, .54f, .60f},    {-1.86f, .86f, .17f, .62f, .685f},
        {-1.24f, .925f, .16f, .71f, .80f}, {-0.70f, .895f, .15f, .765f, .875f}, {0.10f, .885f, .15f, .81f, .90f},
        {0.85f, .905f, .15f, .845f, .92f}, {1.36f, .945f, .16f, .875f, .945f},  {1.80f, .915f, .21f, .885f, .965f},
        {2.08f, .84f, .29f, .865f, .955f}, {2.17f, .76f, .36f, .80f, .90f}};
    //          z      foot   roof half  height
    static const float G[][4] = {{-0.92f, .60f, .50f, .845f},    {-0.60f, .70f, .53f, 1.00f},
                                 {-0.05f, .755f, .555f, 1.235f}, {0.45f, .765f, .56f, 1.285f},
                                 {0.95f, .765f, .545f, 1.245f},  {1.45f, .74f, .51f, 1.09f},
                                 {1.95f, .66f, .47f, .945f}};
    const V3 paint{0.52f, 0.115f, 0.030f}, glass{0.010f, 0.012f, 0.016f};
    Shape s;
    constexpr int NZ = 72, NP = 26;
    for (int side : {1, -1}) {
        const size_t v0 = s.v.size(), i0 = s.i.size();
        for (int i = 0; i <= NZ; ++i) {
            const float t = float(i) / NZ, z = mix(-2.13f, 2.17f, t);
            const auto r = along(B, z);
            const float w = r[1], lo = r[2], belt = r[3], top = r[4];
            const V3 c[] = {{0, lo, z},
                            {w * .86f, lo, z},
                            {w * .97f, lo + .06f, z},
                            {w, mix(lo, belt, .45f), z},
                            {w * .985f, mix(lo, belt, .72f), z},
                            {w * .955f, belt - .012f, z},
                            {w * .87f, mix(belt, top, .55f), z},
                            {w * .55f, top - .008f, z},
                            {0, top + .012f, z}};
            for (int j = 0; j <= NP; ++j) {
                const float f = float(j) / NP * 8;
                const int k = std::min(7, int(f));
                V3 p = mix(c[k], c[k + 1], f - float(k));
                p.x *= float(side);
                p.y -= .48f;
                s.v.push_back(vt(p, {}, paint, 0));
            }
        }
        for (int i = 0; i < NZ; ++i)
            for (int j = 0; j < NP; ++j) {
                const unsigned a = unsigned(v0) + unsigned(i * (NP + 1) + j), b = a + NP + 1;
                if (side > 0)
                    quad(s, a, a + 1, b + 1, b);
                else
                    quad(s, a, b, b + 1, a + 1);
            }
        soften(s, v0, i0);
        for (int end : {0, NZ}) { // close the nose and the tail with a slightly bowed panel, ring by ring
            const float zs = end ? 1.f : -1.f;
            const size_t ring = v0 + size_t(end * (NP + 1)), c0 = s.v.size(), ci = s.i.size();
            constexpr int RN = 5;
            const V3 base{0, s.v[ring].p.y * .5f + s.v[ring + NP].p.y * .5f, s.v[ring].p.z};
            for (int k = 0; k <= RN; ++k)
                for (int j = 0; j <= NP; ++j) {
                    const float f = float(k) / RN;
                    V3 p = mix(s.v[ring + size_t(j)].p, base, f);
                    p.z += zs * .055f * (1 - (1 - f) * (1 - f));
                    s.v.push_back(vt(p, {}, paint, 0));
                }
            for (int k = 0; k < RN; ++k)
                for (int j = 0; j < NP; ++j) {
                    const unsigned a = unsigned(c0) + unsigned(k * (NP + 1) + j), b = a + NP + 1;
                    if ((side > 0) == (end > 0))
                        quad(s, a, a + 1, b + 1, b);
                    else
                        quad(s, a, b, b + 1, a + 1);
                }
            soften(s, c0, ci);
        }
        const size_t v1 = s.v.size(), i1 = s.i.size();
        constexpr int GZ = 44, GP = 12;
        for (int i = 0; i <= GZ; ++i) {
            const float z = mix(-0.92f, 1.95f, float(i) / GZ);
            const auto r = along(G, z);
            const float y0 = along(B, z)[3] - .01f;
            const float h = std::max(r[3], y0 + .01f);
            const V3 c[] = {{r[1] + .07f, y0, z},
                            {mix(r[1], r[2], .5f) + .035f, mix(y0, h, .55f), z},
                            {r[2] + .02f, h - .035f, z},
                            {r[2] * .62f, h, z},
                            {0, h + .014f, z}};
            for (int j = 0; j <= GP; ++j) {
                const float f = float(j) / GP * 4;
                const int k = std::min(3, int(f));
                V3 p = mix(c[k], c[k + 1], f - float(k));
                p.x *= float(side);
                p.y -= .48f;
                const float sill = mix(y0, h, .10f);
                const bool roof = j >= GP / 2 && z > -0.02f && z < 1.02f,
                           pillar = j < GP / 2 + 1 && ((z > 0.60f && z < 0.72f) || z > 1.42f),
                           frame = p.y + .48f < sill;
                (void)frame;
                s.v.push_back(roof || pillar ? vt(p, {}, paint, 0) : vt(p, {}, glass, .25f));
            }
        }
        for (int i = 0; i < GZ; ++i)
            for (int j = 0; j < GP; ++j) {
                const unsigned a = unsigned(v1) + unsigned(i * (GP + 1) + j), b = a + GP + 1;
                if (side > 0)
                    quad(s, a, a + 1, b + 1, b);
                else
                    quad(s, a, b, b + 1, a + 1);
            }
        soften(s, v1, i1);
        for (size_t k = v0; k < s.v.size(); ++k)
            if (std::fabs(s.v[k].p.x) < 1e-4f)
                s.v[k].n = norm({0, s.v[k].n.y, s.v[k].n.z}); // the two halves meet without a seam
    }
    auto box = [&](V3 a, V3 b, V3 c, float kind) {
        for (int f = 0; f < 6; ++f) {
            const int ax = f / 2;
            const float sg = f & 1 ? 1.f : -1.f;
            const V3 n = ax == 0 ? V3{sg, 0, 0} : ax == 1 ? V3{0, sg, 0} : V3{0, 0, sg};
            const unsigned v = unsigned(s.v.size());
            const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
            const V3 m = (a + b) * .5f, h = (b - a) * .5f;
            for (auto& k : q) {
                const V3 e = ax == 0   ? V3{sg, k[0] * sg, k[1]}
                             : ax == 1 ? V3{k[1], sg, k[0] * sg}
                                       : V3{k[0] * sg, k[1], sg};
                s.v.push_back(vt({m.x + e.x * h.x, m.y + e.y * h.y - .48f, m.z + e.z * h.z}, n, c, kind));
            }
            quad(s, v, v + 1, v + 2, v + 3);
        }
    };
    const V3 black{.014f, .014f, .016f}, steel{.42f, .39f, .34f}, gold{.62f, .36f, .10f};
    auto tube = [&](V3 a, V3 b, float ra, float rb, V3 c, float kind, int N, bool cap) {
        const V3 d = norm(b - a), x = norm(cross(d, std::fabs(d.y) > .9f ? V3{1, 0, 0} : V3{0, 1, 0})), y = cross(d, x);
        const V3 dn{0, -.48f, 0};
        const unsigned v = unsigned(s.v.size());
        for (int i = 0; i <= N; ++i) {
            const float q = 6.2831853f * float(i) / float(N);
            const V3 o = x * std::cos(q) + y * std::sin(q);
            s.v.push_back(vt(a + o * ra + dn, o, c, kind));
            s.v.push_back(vt(b + o * rb + dn, o, c, kind));
        }
        for (unsigned i = 0; i < unsigned(N); ++i)
            quad(s, v + i * 2, v + i * 2 + 2, v + i * 2 + 3, v + i * 2 + 1);
        if (cap) {
            const unsigned m = unsigned(s.v.size());
            s.v.push_back(vt(b - d * .02f + dn, d, {.004f, .004f, .004f}, .75f));
            for (int i = 0; i <= N; ++i) {
                const float q = 6.2831853f * float(i) / float(N);
                s.v.push_back(
                    vt(b + (x * std::cos(q) + y * std::sin(q)) * (rb * .82f) + dn, d, {.02f, .012f, .010f}, .75f));
            }
            for (unsigned i = 0; i < unsigned(N); ++i)
                for (unsigned k : {m, m + 1 + i, m + 2 + i})
                    s.i.push_back(k);
        }
    };
    auto plate = [&](V3 a, V3 b, V3 c, V3 d, V3 col, float kind) {
        const V3 dn{0, -.48f, 0}, n = norm(cross(b - a, c - a));
        for (float sg : {1.f, -1.f}) {
            const unsigned v = unsigned(s.v.size());
            for (V3 p : {a, b, c, d})
                s.v.push_back(vt(p + dn + n * (.004f * sg), n * sg, col, kind));
            if (sg > 0)
                quad(s, v, v + 1, v + 2, v + 3);
            else
                quad(s, v, v + 3, v + 2, v + 1);
        }
    };
    box({-.90f, .115f, -2.24f}, {.90f, .135f, -1.75f}, black, .75f); // splitter, held by two rods
    for (float x : {-.46f, .46f})
        tube({x, .13f, -2.21f}, {x * .96f, .36f, -2.145f}, .006f, .006f, steel, 1, 5, false);
    for (float x : {-1.f, 1.f}) {
        box({x * .915f - .035f, .125f, -.80f}, {x * .915f + .035f, .185f, .92f}, black, .75f); // skirts
        for (int k = 0; k < 2; ++k) {
            const float y = .30f + .13f * float(k), z = -2.02f + .05f * float(k);
            plate({x * .78f, y, z}, {x * .97f, y + .055f, z + .14f}, {x * .965f, y + .115f, z + .36f},
                  {x * .86f, y + .10f, z + .30f}, black, .75f);
        } // canards
        tube({x * .80f, .885f, -.43f}, {x * .90f, .945f, -.43f}, .014f, .012f, black, .75f, 5, false);
    }
    auto pod = [&](V3 m, V3 r, V3 c, float kind) {
        const unsigned v = unsigned(s.v.size());
        constexpr int A = 12, B = 7;
        for (int j = 0; j <= B; ++j)
            for (int i = 0; i <= A; ++i) {
                const float t = 6.2831853f * float(i) / A, p = 3.14159265f * float(j) / B;
                const V3 o{std::sin(p) * std::cos(t), std::cos(p), std::sin(p) * std::sin(t)};
                const bool face = o.z > .55f;
                s.v.push_back(vt({m.x + o.x * r.x, m.y + o.y * r.y - .48f, m.z + std::min(o.z, .58f) * r.z},
                                 face ? V3{0, 0, 1} : norm({o.x / r.x, o.y / r.y, o.z / r.z}),
                                 face ? V3{.05f, .05f, .07f} : c, face ? 1.f : kind));
            }
        for (unsigned j = 0; j < B; ++j)
            for (unsigned i = 0; i < A; ++i) {
                const unsigned a = v + j * (A + 1) + i, b = a + A + 1;
                quad(s, a, a + 1, b + 1, b);
            }
    };
    for (float x : {-.955f, .955f})
        pod({x, .965f, -.43f}, {.105f, .062f, .085f}, {.60f, .055f, .045f}, 1);
    // Rear wing: a curved blade on swan necks
    {
        const unsigned v = unsigned(s.v.size());
        constexpr int N = 14;
        for (int i = 0; i <= N; ++i) {
            const float x = mix(-.80f, .80f, float(i) / N), y = 1.115f - .035f * x * x, z = 2.02f + .05f * x * x;
            const float P[][2] = {{0, 0}, {.07f, .028f}, {.17f, .036f}, {.27f, .020f}, {.17f, .008f}, {.07f, -.006f}};
            for (auto& p : P)
                s.v.push_back(vt({x, y + p[1] - .48f, z + p[0]},
                                 norm({0, p[1] > .012f || p[0] < .01f ? 1.f : -1.f, .1f}), {.030f, .34f, .34f}, 1));
        }
        for (unsigned i = 0; i < N; ++i)
            for (unsigned j = 0; j < 6; ++j)
                quad(s, v + i * 6 + j, v + i * 6 + (j + 1) % 6, v + (i + 1) * 6 + (j + 1) % 6, v + (i + 1) * 6 + j);
    }
    for (float x : {-1.f, 1.f}) {
        plate({x * .81f, 1.03f, 1.99f}, {x * .81f, 1.03f, 2.33f}, {x * .81f, 1.19f, 2.35f}, {x * .81f, 1.17f, 2.03f},
              black, .75f);
        plate({x * .46f, .93f, 1.93f}, {x * .46f, .95f, 2.06f}, {x * .46f, 1.12f, 2.20f}, {x * .46f, 1.12f, 2.06f},
              black, .75f);
    }
    for (int i = -3; i <= 3; ++i)
        if (i)
            plate({float(i) * .17f, .16f, 1.86f}, {float(i) * .17f, .16f, 2.27f}, {float(i) * .17f, .34f, 2.25f},
                  {float(i) * .17f, .30f, 1.95f}, black, .75f); // diffuser
    for (float x : {-.50f, .50f})
        tube({x, .285f, 2.05f}, {x, .295f, 2.30f}, .052f, .056f, steel, 1, 14, true);
    box({-.20f, 1.292f, .06f}, {.20f, 1.335f, .40f}, black, .75f); // roof scoop
    box({-.255f, .485f, 2.222f}, {.255f, .60f, 2.232f}, {.72f, .55f, .10f}, .75f);
    (void)gold; // plate, yellow as they are here
    for (float x : {-.27f, .22f})
        plate({x, .905f, -.905f}, {x + .02f, .908f, -.905f}, {x + .40f, .945f, -.83f}, {x + .38f, .945f, -.83f}, black,
              .75f); // wipers
    return s;
}
Shape carWheel(const CarSpec& sp,
               bool fast) { // axle along x, outer face at +x. A deep gold rim you can see the brake through.
    Shape s;
    constexpr int N = 40;
    const float R = sp.radius, W = .128f;
    const V3 rub{.018f, .018f, .020f}, gold{.66f, .37f, .095f}, dark{.05f, .035f, .022f};
    auto ring = [&](std::initializer_list<std::array<float, 2>> prof, V3 c, float kind) {
        const size_t v0 = s.v.size(), i0 = s.i.size();
        const unsigned M = unsigned(prof.size());
        for (int i = 0; i <= N; ++i) {
            const float a = 6.2831853f * float(i % N) / N;
            for (auto& p : prof)
                s.v.push_back(vt({p[0], p[1] * std::cos(a), p[1] * std::sin(a)}, {}, c, kind));
        }
        for (unsigned i = 0; i < N; ++i)
            for (unsigned j = 0; j + 1 < M; ++j) {
                const unsigned a = unsigned(v0) + i * M + j, b = a + M;
                quad(s, a, b, b + 1, a + 1);
            }
        soften(s, v0, i0);
        for (unsigned j = 0; j < M; ++j) {
            const V3 n = norm(s.v[v0 + j].n + s.v[v0 + size_t(N) * M + j].n);
            s.v[v0 + j].n = s.v[v0 + size_t(N) * M + j].n = n;
        }
    };
    ring({{-W, R * .60f}, {-W, R * .92f}, {-W * .78f, R}, {W * .78f, R}, {W, R * .93f}, {W * 1.02f, R * .80f}}, rub,
         .75f);
    ring({{W * 1.02f, R * .80f}, {W * 1.06f, R * .775f}, {W * .98f, R * .745f}}, {.80f, .50f, .16f}, 1);
    ring({{W * .98f, R * .745f}, {-W * .1f, R * .70f}, {-W * .5f, R * .66f}}, gold * .55f, 1);
    ring({{-W * .02f, R * .56f}, {-W * .02f, R * .16f}}, {.20f, .19f, .18f}, 1);
    ring({{-W * .5f, R * .70f}, {-W * .5f, 0}}, {.010f, .010f, .010f}, .75f); // disc and backing
    if (fast)
        ring({{W * .74f, R * .735f}, {W * .58f, R * .4f}, {W * .62f, R * .14f}}, gold, .5f);
    else
        for (int k = 0; k < 10; ++k) {
            const float a = 6.2831853f * (float(k / 2) / 5 + ((k & 1) ? .052f : -.052f));
            const V3 o{0, std::cos(a), std::sin(a)}, sd{0, -std::sin(a), std::cos(a)};
            const unsigned v = unsigned(s.v.size());
            const float rr[4] = {.13f, .38f, .60f, .745f}, xx[4] = {.62f, .56f, .66f, .92f},
                        ww[4] = {.036f, .024f, .021f, .027f};
            for (int j = 0; j < 4; ++j) {
                const V3 m = o * (R * rr[j]) + V3{W * xx[j], 0, 0};
                const V3 w = sd * ww[j];
                s.v.push_back(vt(m - w * 1.15f - V3{.030f, 0, 0}, norm(sd * -1.f + V3{.2f, 0, 0}), dark, 1));
                s.v.push_back(vt(m - w, norm(V3{1, 0, 0} - sd * .5f), gold, 1));
                s.v.push_back(vt(m + w, norm(V3{1, 0, 0} + sd * .5f), gold, 1));
                s.v.push_back(vt(m + w * 1.15f - V3{.030f, 0, 0}, norm(sd + V3{.2f, 0, 0}), dark, 1));
            }
            for (unsigned j = 0; j < 3; ++j)
                for (unsigned i = 0; i < 3; ++i)
                    quad(s, v + j * 4 + i, v + j * 4 + i + 1, v + j * 4 + i + 5, v + j * 4 + i + 4);
        }
    ring({{W * .60f, R * .17f}, {W * .78f, R * .13f}, {W * .82f, 0}}, {.55f, .05f, .04f}, 1);
    return s;
}
