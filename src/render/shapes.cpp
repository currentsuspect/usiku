#include "render/shapes.hpp"

#include <array>
#include <cstdint>
namespace {
struct Rnd {
    uint32_t s;
    float operator()() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s & 0xffffff) / 16777216.f;
    }
};
Vtx vt(V3 p, V3 n, V3 c, float kind, float u = 0, float v = 0) {
    return {p, n, {c.x, c.y, c.z, kind}, u, v};
}
void quad(Shape& s, unsigned a, unsigned b, unsigned c, unsigned d) {
    for (unsigned k : {a, b, c, a, c, d})
        s.i.push_back(k);
}
/// Smooth normals for vertices added since `from`.
void soften(Shape& s, size_t from, size_t firstIndex) {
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
void bin(Shape& all, std::vector<Chunk>& chunks, const Shape& part) { // one finished piece becomes one chunk
    if (part.i.empty())
        return;
    Chunk c;
    c.first = unsigned(all.i.size());
    c.count = unsigned(part.i.size());
    const unsigned base = unsigned(all.v.size());
    V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    for (auto& v : part.v) {
        lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
        hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
        all.v.push_back(v);
    }
    for (unsigned k : part.i)
        all.i.push_back(base + k);
    c.mid = (lo + hi) * 0.5f;
    c.r = len(hi - lo) * 0.5f;
    chunks.push_back(c);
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
void buildLand(const Track& t, Shape& out, std::vector<Chunk>& chunks) {
    constexpr int C = 28;
    auto H = [&](int i, int j) {
        i = std::clamp(i, 0, t.gw - 1);
        j = std::clamp(j, 0, t.gh - 1);
        const size_t k = size_t(j * t.gw + i);
        return t.g[k] - smooth(24, 15, t.gd[k]) * 0.9f;
    };
    for (int cj = 0; cj + 1 < t.gh; cj += C)
        for (int ci = 0; ci + 1 < t.gw; ci += C) {
            Shape p;
            const int w = std::min(C, t.gw - 1 - ci), h = std::min(C, t.gh - 1 - cj);
            for (int j = 0; j <= h; ++j)
                for (int i = 0; i <= w; ++i) {
                    const int gi = ci + i, gj = cj + j;
                    const float x = t.minX + float(gi) * Track::kCell, z = t.minZ + float(gj) * Track::kCell,
                                y = H(gi, gj);
                    const V3 n = norm({H(gi - 1, gj) - H(gi + 1, gj), 2 * Track::kCell, H(gi, gj - 1) - H(gi, gj + 1)});
                    const float steep = smooth(.90f, .74f, n.y), dry = smooth(10, 34, hills(x * 1.7f + 900, z * 1.7f)),
                                tea = smooth(30, 46, y) * (1 - steep) * smooth(18, 30, t.gd[size_t(gj * t.gw + gi)]);
                    V3 c = mix(V3{.085f, .120f, .035f}, V3{.215f, .165f, .062f}, dry * .8f);
                    c = mix(c, V3{.060f, .150f, .035f}, tea);
                    c = mix(c, V3{.185f, .085f, .045f}, steep);
                    p.v.push_back(vt({x, y, z}, n, c, tea * .099f));
                }
            for (int j = 0; j < h; ++j)
                for (int i = 0; i < w; ++i) {
                    const unsigned a = unsigned(j * (w + 1) + i), b = a + unsigned(w) + 1;
                    quad(p, a, b, b + 1, a + 1);
                }
            bin(out, chunks, p);
        }
}
void buildRoad(const Track& t, Shape& out, std::vector<Chunk>& chunks) {
    static const float X[] = {-19.5f, -14,  -10.5f, -8.2f, -6.8f, -6,    -4.6f, -2.3f, 0,
                              2.3f,   4.6f, 6,      6.8f,  8.2f,  10.5f, 14,    19.5f};
    constexpr int K = int(std::size(X));
    const int n = int(t.pts.size());
    constexpr int L = 40;
    for (int c = 0; c < n; c += L) {
        Shape p;
        const int m = std::min(L, n - c);
        for (int i = 0; i <= m; ++i) {
            const RoadPoint& r = t.at(c + i);
            for (float x : X) {
                const V3 flat = norm(V3{r.right.x, 0, r.right.z});
                const float e = std::clamp(x, -6.f, 6.f), hx = r.p.x + flat.x * x, hz = r.p.z + flat.z * x;
                const float y = t.land(hx, hz, std::fabs(x), r.p.y - e * r.bank) - (std::fabs(x) > 19 ? .5f : 0);
                p.v.push_back(vt({hx, y, hz}, {}, {.125f, .125f, .040f}, 1, x, float(c + i) * Track::kStep));
            }
        }
        for (int i = 0; i < m; ++i)
            for (int j = 0; j + 1 < K; ++j) {
                const unsigned a = unsigned(i * K + j), b = a + unsigned(K);
                quad(p, a, a + 1, b + 1, b);
            }
        soften(p, 0, 0);
        bin(out, chunks, p);
    }
}
void buildProps(const Track& t, Shape& out, std::vector<Chunk>& chunks, std::vector<Lamp>& lamps) {
    Rnd r{77777};
    const int n = int(t.pts.size());
    constexpr int L = 60;
    auto tube = [&](Shape& s, V3 a, V3 b, float ra, float rb, V3 col, int N) {
        const V3 d = norm(b - a), x = norm(cross(d, std::fabs(d.y) > .9f ? V3{1, 0, 0} : V3{0, 1, 0})), y = cross(d, x);
        const unsigned v = unsigned(s.v.size());
        for (int i = 0; i <= N; ++i) {
            const float q = 6.2831853f * float(i) / float(N);
            const V3 o = x * std::cos(q) + y * std::sin(q);
            s.v.push_back(vt(a + o * ra, o, col, .4f));
            s.v.push_back(vt(b + o * rb, o, col, .4f));
        }
        for (unsigned i = 0; i < unsigned(N); ++i)
            quad(s, v + i * 2, v + i * 2 + 2, v + i * 2 + 3, v + i * 2 + 1);
    };
    // A clump of leaves: lit from above in painted steps, darker where it folds in.
    auto crown = [&](Shape& s, V3 c, float rx, float ry, V3 col, int A = 14, int B = 6) {
        const unsigned v = unsigned(s.v.size());
        for (int j = 0; j <= B; ++j)
            for (int i = 0; i <= A; ++i) {
                const float th = 6.2831853f * float(i % A) / float(A), ph = 3.14159265f * float(j) / float(B),
                            k = 1 + .20f * std::sin(th * 3 + c.x) + .12f * std::sin(th * 5 + c.z) +
                                .07f * std::sin(th * 9 + float(j) * 2);
                V3 o{std::sin(ph) * std::cos(th) * k, std::cos(ph), std::sin(ph) * std::sin(th) * k};
                if (o.y < 0)
                    o.y *= .30f;
                const float lit = smooth(-.3f, 1, o.y + .25f * (k - 1));
                const V3 e = mix(col * .34f, col * 1.25f + V3{.018f, .012f, 0}, lit);
                s.v.push_back(vt(c + V3{o.x * rx, o.y * ry, o.z * rx}, norm({o.x, o.y * 2.2f + .1f, o.z}), e, .4f,
                                 std::min(.22f, ry * .16f)));
            }
        for (unsigned j = 0; j < unsigned(B); ++j)
            for (unsigned i = 0; i < unsigned(A); ++i) {
                const unsigned a = v + j * unsigned(A + 1) + i, b = a + unsigned(A) + 1;
                quad(s, a, a + 1, b + 1, b);
            }
    };
    struct Frame {
        V3 o, x, y, z;
        V3 operator()(float a, float b, float c) const { return o + x * a + y * b + z * c; }
    };
    auto face = [&](Shape& s, V3 a, V3 b, V3 c, V3 d, V3 col, float kind, float u0 = 0, float v0 = 0, float u1 = 0,
                    float v1 = 0) {
        const V3 nn = norm(cross(b - a, d - a));
        const unsigned v = unsigned(s.v.size());
        s.v.push_back(vt(a, nn, col, kind, u0, v1));
        s.v.push_back(vt(b, nn, col, kind, u1, v1));
        s.v.push_back(vt(c, nn, col, kind, u1, v0));
        s.v.push_back(vt(d, nn, col, kind, u0, v0));
        quad(s, v, v + 1, v + 2, v + 3);
    };
    auto block = [&](Shape& s, const Frame& f, V3 lo, V3 hi, V3 col) {
        const float a = lo.x, b = hi.x, y0 = lo.y, y1 = hi.y, c = lo.z, d = hi.z;
        face(s, f(a, y0, d), f(b, y0, d), f(b, y1, d), f(a, y1, d), col, .4f);
        face(s, f(b, y0, c), f(a, y0, c), f(a, y1, c), f(b, y1, c), col, .4f);
        face(s, f(b, y0, d), f(b, y0, c), f(b, y1, c), f(b, y1, d), col * .8f, .4f);
        face(s, f(a, y0, c), f(a, y0, d), f(a, y1, d), f(a, y1, c), col * .8f, .4f);
        face(s, f(a, y1, d), f(b, y1, d), f(b, y1, c), f(a, y1, c), col, .4f);
    };
    const V3 walls[] = {{.10f, .33f, .36f}, {.55f, .22f, .08f}, {.52f, .42f, .24f},
                        {.33f, .07f, .06f}, {.16f, .20f, .36f}, {.42f, .36f, .30f}};
    // A shop: painted front, tin roof on a slope, a lit doorway and hatch, its sign across the top. +z looks at the
    // road.
    auto duka = [&](Shape& s, const Frame& f, int k) {
        const float w = 2.6f + 1.1f * r(), dp = 3.6f, h = 2.7f + .5f * r();
        const V3 c = walls[size_t(k) % 6];
        block(s, f, {-w, -.6f, -dp}, {w, h, 0}, c);
        block(s, f, {-w, -.6f, 0}, {w, .16f, 1.3f}, {.20f, .13f, .09f});
        face(s, f(-w, .16f, .012f), f(w, .16f, .012f), f(w, .85f, .012f), f(-w, .85f, .012f), c * .42f, .4f);
        const V3 tin{.23f, .16f, .13f};
        const int N = 16;
        for (int i = 0; i < N; ++i) {
            const float x0 = mix(-w - .35f, w + .35f, float(i) / N), x1 = mix(-w - .35f, w + .35f, float(i + 1) / N);
            const V3 q = tin * (i & 1 ? 1.25f : .72f);
            face(s, f(x0, h - .28f, 1.55f), f(x1, h - .28f, 1.55f), f(x1, h + .62f, -dp - .3f),
                 f(x0, h + .62f, -dp - .3f), q, .4f);
        }
        face(s, f(-w - .35f, h - .36f, 1.55f), f(w + .35f, h - .36f, 1.55f), f(w + .35f, h - .27f, 1.55f),
             f(-w - .35f, h - .27f, 1.55f), tin * .5f, .4f);
        for (float x : {-w + .1f, w - .1f})
            tube(s, f(x, .1f, 1.25f), f(x, h - .2f, 1.25f), .05f, .05f, {.10f, .07f, .05f}, 5);
        const V3 warm = r() < .75f ? V3{1.0f, .56f, .20f} : V3{.45f, .85f, .95f};
        const bool open = r() < .85f;
        const V3 in = open ? warm * 1.7f : V3{.05f, .035f, .03f};
        const float dx = r() < .5f ? -1.f : 1.f;
        face(s, f(dx * w * .55f - .5f, .16f, .02f), f(dx * w * .55f + .5f, .16f, .02f),
             f(dx * w * .55f + .5f, 2.15f, .02f), f(dx * w * .55f - .5f, 2.15f, .02f), in, open ? .9f : .4f);
        face(s, f(-dx * w * .35f - .85f, 1.0f, .02f), f(-dx * w * .35f + .85f, 1.0f, .02f),
             f(-dx * w * .35f + .85f, 1.95f, .02f), f(-dx * w * .35f - .85f, 1.95f, .02f), in * .85f, open ? .9f : .4f);
        if (open)
            for (int i = 0; i < 5; ++i) {
                const float x = -dx * w * .35f - .7f + .34f * float(i);
                block(s, f, {x - .10f, 1.0f, .03f}, {x + .10f, 1.18f + .22f * r(), .06f},
                      walls[size_t(i + k) % 6] * .5f);
            } // goods on the counter
        const float u = float(k % 8) / 8;
        face(s, f(-w * .72f, h - .02f, 1.62f), f(w * .72f, h - .02f, 1.62f), f(w * .72f, h + .80f, 1.60f),
             f(-w * .72f, h + .80f, 1.60f), {1, 1, 1}, .6f, u + .002f, 1920 / 2048.f + .001f, u + .123f, .9995f);
        if (open)
            lamps.push_back({f(-dx * w * .35f, 1.7f, 1.2f), {warm.x, warm.y, warm.z}, 2.6f, f(0, .16f, 0).y});
    };
    V3 wire{};
    bool wired = false;
    for (int c = 0; c < n; c += L) {
        Shape p;
        const int m = std::min(L, n - c);
        for (int i = c; i < c + m; ++i) {
            const RoadPoint& q = t.at(i);
            const V3 flat = norm(V3{q.right.x, 0, q.right.z}), dir = norm(V3{q.dir.x, 0, q.dir.z});
            const float vil = t.village[size_t(i)];
            const unsigned char rl = t.rail[size_t(i)];
            auto spot = [&](float x) {
                V3 o{q.p.x + flat.x * x, 0, q.p.z + flat.z * x};
                int h = i;
                o.y = t.ground(o.x, o.z, h).height;
                return o;
            };
            if (rl) {
                const float sd = rl == 1 ? -1.f : 1.f;
                const RoadPoint& q2 = t.at(i + 1);
                const V3 f2 = norm(V3{q2.right.x, 0, q2.right.z});
                const V3 a = spot(sd * kRail);
                V3 b{q2.p.x + f2.x * sd * kRail, 0, q2.p.z + f2.z * sd * kRail};
                int h = i + 1 < n ? i + 1 : 0;
                b.y = t.ground(b.x, b.z, h).height;
                const V3 inw = flat * -sd; // two-wave steel, posts behind it
                const float yy[] = {.42f, .50f, .58f, .64f, .72f, .80f}, oo[] = {0, .055f, .055f, 0, .055f, 0};
                const unsigned v = unsigned(p.v.size());
                for (V3 e : {a, b})
                    for (int k = 0; k < 6; ++k)
                        p.v.push_back(vt(e + inw * oo[k] + V3{0, yy[k], 0},
                                         norm(inw + V3{0, k == 1 || k == 4 ? -.2f : .5f, 0}),
                                         V3{.40f, .38f, .38f} * (oo[k] > 0 ? 1.f : .55f), .5f));
                for (unsigned k = 0; k < 5; ++k) {
                    if (sd > 0)
                        quad(p, v + k, v + k + 6, v + k + 7, v + k + 1);
                    else
                        quad(p, v + k, v + k + 1, v + k + 7, v + k + 6);
                }
                if (i % 2 == 0)
                    tube(p, a - inw * .07f - V3{0, .3f, 0}, a - inw * .07f + V3{0, .78f, 0}, .05f, .05f,
                         {.16f, .14f, .13f}, 5);
                if (i % 5 == 0 && std::fabs(q.curve) > 1 / 60.f) {
                    const V3 o = spot(sd * (kRail + .9f));
                    const V3 toCar = norm(dir * -1.f - flat * (sd * .35f)), rt = norm(cross(V3{0, 1, 0}, toCar));
                    const Frame f{o, rt, {0, 1, 0}, toCar};
                    block(p, f, {-.42f, .95f, -.03f}, {.42f, 1.75f, 0}, {.62f, .42f, .03f});
                    const float g = rl == 1 ? 1.f : -1.f;
                    for (float x : {-.22f, .10f}) {
                        face(p, f(x * g - .02f, 1.05f, .012f), f(x * g + .13f, 1.05f, .012f),
                             f(x * g + .13f + .14f * g, 1.35f, .012f), f(x * g - .02f + .14f * g, 1.35f, .012f),
                             {.02f, .02f, .02f}, .4f);
                        face(p, f(x * g - .02f + .14f * g, 1.35f, .012f), f(x * g + .13f + .14f * g, 1.35f, .012f),
                             f(x * g + .13f, 1.65f, .012f), f(x * g - .02f, 1.65f, .012f), {.02f, .02f, .02f}, .4f);
                    }
                    tube(p, o - V3{0, .3f, 0}, o + V3{0, .95f, 0}, .04f, .04f, {.3f, .28f, .26f}, 5);
                }
            }
            if (i % 7 == 0 && !rl && vil < .5f)
                for (float sd : {-1.f, 1.f}) {
                    const bool outer = std::fabs(q.curve) > 1 / 160.f && q.curve * sd < 0;
                    if (!outer && i % 21)
                        continue;
                    const V3 o = spot(sd * 6.9f);
                    tube(p, o - V3{0, .2f, 0}, o + V3{0, .28f, 0}, .085f, .085f, {.02f, .02f, .02f}, 6);
                    tube(p, o + V3{0, .28f, 0}, o + V3{0, .82f, 0}, .085f, .07f, {.72f, .70f, .64f}, 6);
                }
            if (i % 19 == 0) {
                const float x = -11.8f;
                const V3 o = spot(x), top = o + V3{0, 7.4f, 0};
                tube(p, o - V3{0, .4f, 0}, top, .13f, .09f, {.085f, .060f, .045f}, 6);
                const Frame f{top, flat, {0, 1, 0}, dir};
                block(p, f, {-.85f, -.55f, -.05f}, {.85f, -.43f, .05f},
                      {.085f, .060f, .045f}); // leaning poles and slack wires
                if (wired)
                    for (float w : {-.75f, .75f}) {
                        V3 a = wire + flat * w, b = top + flat * w;
                        a.y -= .42f;
                        b.y -= .42f;
                        V3 pr = a;
                        for (int k = 1; k <= 6; ++k) {
                            const float g = float(k) / 6;
                            V3 e = mix(a, b, g);
                            e.y -= 1.1f * 4 * g * (1 - g);
                            const unsigned v = unsigned(p.v.size());
                            const V3 up{0, .016f, 0};
                            for (V3 z : {pr - up, e - up, e + up, pr + up})
                                p.v.push_back(vt(z, flat, {.012f, .010f, .012f}, .4f));
                            quad(p, v, v + 1, v + 2, v + 3);
                            quad(p, v, v + 3, v + 2, v + 1);
                            pr = e;
                        }
                    }
                wire = top;
                wired = true;
                if (vil > .2f || i % 38 == 0) {
                    const V3 arm = top + flat * 3.1f + V3{0, -.1f, 0};
                    tube(p, top + V3{0, -.5f, 0}, arm, .05f, .04f, {.10f, .09f, .085f}, 5);
                    const Frame g{arm, flat, {0, 1, 0}, dir};
                    block(p, g, {-.35f, -.12f, -.12f}, {.25f, 0, .12f}, {.12f, .11f, .10f});
                    face(p, g(-.32f, -.13f, -.1f), g(.22f, -.13f, -.1f), g(.22f, -.13f, .1f), g(-.32f, -.13f, .1f),
                         V3{1, .62f, .24f} * 3, .9f);
                    lamps.push_back({arm + V3{0, -.18f, 0}, {1, .60f, .22f}, 4.2f, q.p.y});
                }
            }
            if (vil > .5f && i % 4 == 0)
                for (float sd : {-1.f, 1.f})
                    if (r() < .86f) {
                        const V3 o = spot(sd * (14.6f + 1.5f * r()));
                        const Frame f{o + V3{0, .1f, 0}, norm(cross(V3{0, 1, 0}, flat * -sd)), {0, 1, 0}, flat * -sd};
                        duka(p, f, int(r() * 8));
                    }
            for (int k = 0; k < 2; ++k)
                if (r() < .34f) {
                    const float sd = r() < .5f ? -1.f : 1.f, x = sd * (13 + 120 * r() * r());
                    const V3 o{q.p.x + flat.x * x, 0, q.p.z + flat.z * x};
                    int h = -1;
                    const Ground g = t.ground(o.x, o.z, h);
                    if (std::fabs(g.lateral) < 13 || g.normal.y < .8f || (vil > 0 && std::fabs(g.lateral) < 24))
                        continue;
                    const float y = g.height, kind = r();
                    if (kind < .42f) {
                        const float H = 5.5f + 4 * r(), R0 = 3.2f + 2.6f * r();
                        const V3 bark{.075f, .055f, .040f}, fork{o.x + r() - .5f, y + H * .55f, o.z + r() - .5f};
                        tube(p, {o.x, y - .4f, o.z}, fork, .24f, .17f, bark, 6);
                        for (int b = 0; b < 4; ++b) {
                            const float a = 1.6f * float(b) + r();
                            tube(p, fork,
                                 {fork.x + std::cos(a) * R0 * .55f, y + H * .97f, fork.z + std::sin(a) * R0 * .55f},
                                 .11f, .04f, bark, 4);
                        }
                        crown(p, {fork.x, y + H, fork.z}, R0, 1.15f, {.060f, .090f, .030f}, 18, 6);
                        crown(p, {fork.x + R0 * .42f, y + H + .55f, fork.z - R0 * .25f}, R0 * .55f, .85f,
                              {.078f, .108f, .036f});
                        crown(p, {fork.x - R0 * .45f, y + H + .35f, fork.z + R0 * .3f}, R0 * .5f, .75f,
                              {.070f, .098f, .033f});
                    } else if (kind < .54f && y < 48) {
                        const float H = 5 + 3 * r();
                        V3 b{o.x, y - .3f, o.z};
                        const float ln = r() - .5f;
                        for (int s2 = 0; s2 < 4; ++s2) {
                            const float f = float(s2 + 1) / 4;
                            const V3 e{o.x + ln * 1.6f * f * f, y + H * f, o.z};
                            tube(p, b, e, .17f - .02f * float(s2), .15f - .02f * float(s2), {.12f, .085f, .055f}, 6);
                            b = e;
                        } // a palm: leaves as long bent blades
                        for (int l = 0; l < 11; ++l) {
                            const float a = .571f * float(l) + r() * .3f, len2 = 2.2f + .7f * r();
                            const V3 d{std::cos(a), 0, std::sin(a)}, sd2{-d.z, 0, d.x};
                            V3 pr = b;
                            float wp = .06f;
                            for (int s2 = 1; s2 <= 4; ++s2) {
                                const float f = float(s2) / 4;
                                const V3 e = b + d * (len2 * f) + V3{0, .75f * std::sin(f * 2.2f) - 1.15f * f * f, 0};
                                const float w = .26f * std::sin(std::min(3.f, f * 2.7f + .3f)) + .02f;
                                const unsigned v = unsigned(p.v.size());
                                const V3 c0 = V3{.060f, .10f, .032f} * (.6f + .6f * f);
                                for (float z : {-1.f, 1.f}) {
                                    p.v.push_back(vt(pr + sd2 * (wp * z), {0, 1, 0}, c0, .4f, .30f * (f - .25f)));
                                    p.v.push_back(vt(e + sd2 * (w * z), {0, 1, 0}, c0 * 1.15f, .4f, .30f * f));
                                }
                                quad(p, v, v + 1, v + 3, v + 2);
                                quad(p, v, v + 2, v + 3, v + 1);
                                pr = e;
                                wp = w;
                            }
                        }
                    } else if (kind < .66f) {
                        const float R0 = .5f + 1.3f * r();
                        const unsigned v0 = unsigned(p.v.size());
                        crown(p, {o.x, y + R0 * .15f, o.z}, R0, R0 * .8f, {.17f, .125f, .10f}, 7, 4);
                        (void)v0;
                    } // rock
                    else {
                        const float R0 = .7f + 1.1f * r();
                        crown(p, {o.x, y + R0 * .35f, o.z}, R0, R0 * .8f, {.055f, .085f, .028f}, 10, 5);
                        crown(p, {o.x + R0 * .8f, y + R0 * .2f, o.z + R0 * .4f}, R0 * .6f, R0 * .55f,
                              {.065f, .092f, .030f}, 9, 4);
                    }
                }
        }
        bin(out, chunks, p);
    }
}
void buildGrass(const Track& t, Shape& out,
                std::vector<Chunk>& chunks) { // blades along the verge: they are what makes speed visible
    Rnd r{4242};
    const int n = int(t.pts.size());
    constexpr int L = 20;
    for (int c = 0; c < n; c += L) {
        Shape p;
        const int m = std::min(L, n - c);
        for (int i = c; i < c + m; ++i) {
            const RoadPoint& q = t.at(i);
            const V3 flat = norm(V3{q.right.x, 0, q.right.z}), dir = norm(V3{q.dir.x, 0, q.dir.z});
            const float vil = t.village[size_t(i)];
            for (int k = 0; k < 26; ++k) {
                if (r() < vil * .8f)
                    continue;
                const float sd = r() < .5f ? -1.f : 1.f, x = sd * (6.7f + 9 * r() * r()), al = r() * 2;
                V3 o = q.p + flat * x + dir * al;
                int h = i;
                o.y = t.ground(o.x, o.z, h).height - .03f;
                const float H = .22f + .42f * r(), a0 = r() * 6.28f;
                const V3 col = r() < .3f ? V3{.26f, .19f, .07f} : V3{.105f, .125f, .036f};
                for (int b = 0; b < 4; ++b) {
                    const float a = a0 + 1.6f * float(b);
                    const V3 d{std::cos(a), 0, std::sin(a)}, s2{-d.z * .035f, 0, d.x * .035f},
                        base = o + d * .05f, tip = o + d * (.12f + .22f * H) + V3{0, H * (.75f + .5f * r()), 0};
                    const unsigned v = unsigned(p.v.size());
                    const V3 up{0, 1, 0};
                    p.v.push_back(vt(base - s2, up, col * .35f, .4f));
                    p.v.push_back(vt(base + s2, up, col * .35f, .4f));
                    p.v.push_back(vt(tip, up, col * 1.5f, .4f, .13f));
                    for (unsigned e : {0u, 1u, 2u, 0u, 2u, 1u})
                        p.i.push_back(v + e);
                }
            }
        }
        bin(out, chunks, p);
    }
}
