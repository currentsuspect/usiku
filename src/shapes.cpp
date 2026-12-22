#include "shapes.hpp"
#include <array>
#include <cstdint>
namespace {
struct Rnd { uint32_t s; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s & 0xffffff) / 16777216.f; } };
Vtx vt(V3 p, V3 n, V3 c, float kind, float u = 0, float v = 0) { return {p, n, {c.x, c.y, c.z, kind}, u, v}; }
void quad(Shape& s, unsigned a, unsigned b, unsigned c, unsigned d) { for (unsigned k : {a, b, c, a, c, d}) s.i.push_back(k); }
/// Smooth normals for vertices added since `from`.
void soften(Shape& s, size_t from, size_t firstIndex) {
    for (size_t i = from; i < s.v.size(); ++i) s.v[i].n = {0, 0, 0};
    for (size_t i = firstIndex; i + 2 < s.i.size(); i += 3) { Vtx &a = s.v[s.i[i]], &b = s.v[s.i[i + 1]], &c = s.v[s.i[i + 2]]; const V3 n = cross(b.p - a.p, c.p - a.p); a.n += n; b.n += n; c.n += n; }
    for (size_t i = from; i < s.v.size(); ++i) s.v[i].n = norm(s.v[i].n);
}
template <size_t N, size_t M> std::array<float, M> along(const float (&t)[N][M], float z) { // smooth curve through a table's rows, by its first column
    size_t k = 0; while (k + 2 < N && t[k + 1][0] < z) ++k; const float w = t[k + 1][0] - t[k][0], x = clamp01((z - t[k][0]) / w); std::array<float, M> o{};
    for (size_t j = 0; j < M; ++j) { const float a = t[k][j], b = t[k + 1][j]; const float m0 = k ? (b - t[k - 1][j]) / (t[k + 1][0] - t[k - 1][0]) * w : b - a, m1 = k + 2 < N ? (t[k + 2][j] - a) / (t[k + 2][0] - t[k][0]) * w : b - a;
        const float x2 = x * x, x3 = x2 * x; o[j] = (2 * x3 - 3 * x2 + 1) * a + (x3 - 2 * x2 + x) * m0 + (3 * x2 - 2 * x3) * b + (x3 - x2) * m1; }
    return o;
}
void bin(Shape& all, std::vector<Chunk>& chunks, const Shape& part) { // one finished piece becomes one chunk
    if (part.i.empty()) return; Chunk c; c.first = unsigned(all.i.size()); c.count = unsigned(part.i.size()); const unsigned base = unsigned(all.v.size()); V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    for (auto& v : part.v) { lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)}; hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)}; all.v.push_back(v); }
    for (unsigned k : part.i) all.i.push_back(base + k); c.mid = (lo + hi) * 0.5f; c.r = len(hi - lo) * 0.5f; chunks.push_back(c);
}
}
Shape carBody() {
    //          z      half   floor  belt   top   (heights from the road)
    static const float B[][5] = {{-2.13f, .60f, .25f, .45f, .50f}, {-2.06f, .76f, .19f, .54f, .60f}, {-1.86f, .86f, .17f, .62f, .685f}, {-1.24f, .925f, .16f, .71f, .80f}, {-0.70f, .895f, .15f, .765f, .875f},
        {0.10f, .885f, .15f, .81f, .90f}, {0.85f, .905f, .15f, .845f, .92f}, {1.36f, .945f, .16f, .875f, .945f}, {1.80f, .915f, .21f, .885f, .965f}, {2.08f, .84f, .29f, .865f, .955f}, {2.17f, .76f, .36f, .80f, .90f}};
    //          z      foot   roof half  height
    static const float G[][4] = {{-0.92f, .60f, .50f, .845f}, {-0.60f, .70f, .53f, 1.00f}, {-0.05f, .755f, .555f, 1.235f}, {0.45f, .765f, .56f, 1.285f}, {0.95f, .765f, .545f, 1.245f}, {1.45f, .74f, .51f, 1.09f}, {1.95f, .66f, .47f, .945f}};
    const V3 paint{0.52f, 0.115f, 0.030f}, glass{0.010f, 0.012f, 0.016f}; Shape s; constexpr int NZ = 72, NP = 26;
    for (int side : {1, -1}) {
        const size_t v0 = s.v.size(), i0 = s.i.size();
        for (int i = 0; i <= NZ; ++i) { const float t = float(i) / NZ, z = mix(-2.13f, 2.17f, t); const auto r = along(B, z); const float w = r[1], lo = r[2], belt = r[3], top = r[4];
            const V3 c[] = {{0, lo, z}, {w * .86f, lo, z}, {w * .97f, lo + .06f, z}, {w, mix(lo, belt, .45f), z}, {w * .985f, mix(lo, belt, .72f), z}, {w * .955f, belt - .012f, z}, {w * .87f, mix(belt, top, .55f), z}, {w * .55f, top - .008f, z}, {0, top + .012f, z}};
            for (int j = 0; j <= NP; ++j) { const float f = float(j) / NP * 8; const int k = std::min(7, int(f)); V3 p = mix(c[k], c[k + 1], f - float(k)); p.x *= float(side); p.y -= .48f; s.v.push_back(vt(p, {}, paint, 0)); } }
        for (int i = 0; i < NZ; ++i) for (int j = 0; j < NP; ++j) { const unsigned a = unsigned(v0) + unsigned(i * (NP + 1) + j), b = a + NP + 1; if (side > 0) quad(s, a, a + 1, b + 1, b); else quad(s, a, b, b + 1, a + 1); }
        soften(s, v0, i0);
        for (int end : {0, NZ}) { // close the nose and the tail with a slightly bowed panel, ring by ring
            const float zs = end ? 1.f : -1.f; const size_t ring = v0 + size_t(end * (NP + 1)), c0 = s.v.size(), ci = s.i.size(); constexpr int RN = 5; const V3 base{0, s.v[ring].p.y * .5f + s.v[ring + NP].p.y * .5f, s.v[ring].p.z};
            for (int k = 0; k <= RN; ++k) for (int j = 0; j <= NP; ++j) { const float f = float(k) / RN; V3 p = mix(s.v[ring + size_t(j)].p, base, f); p.z += zs * .055f * (1 - (1 - f) * (1 - f)); s.v.push_back(vt(p, {}, paint, 0)); }
            for (int k = 0; k < RN; ++k) for (int j = 0; j < NP; ++j) { const unsigned a = unsigned(c0) + unsigned(k * (NP + 1) + j), b = a + NP + 1; if ((side > 0) == (end > 0)) quad(s, a, a + 1, b + 1, b); else quad(s, a, b, b + 1, a + 1); } soften(s, c0, ci); }
        const size_t v1 = s.v.size(), i1 = s.i.size(); constexpr int GZ = 44, GP = 12;
        for (int i = 0; i <= GZ; ++i) { const float z = mix(-0.92f, 1.95f, float(i) / GZ); const auto r = along(G, z); const float y0 = along(B, z)[3] - .01f; const float h = std::max(r[3], y0 + .01f); const V3 c[] = {{r[1] + .07f, y0, z}, {mix(r[1], r[2], .5f) + .035f, mix(y0, h, .55f), z}, {r[2] + .02f, h - .035f, z}, {r[2] * .62f, h, z}, {0, h + .014f, z}};
            for (int j = 0; j <= GP; ++j) { const float f = float(j) / GP * 4; const int k = std::min(3, int(f)); V3 p = mix(c[k], c[k + 1], f - float(k)); p.x *= float(side); p.y -= .48f; const float sill = mix(y0, h, .10f); const bool roof = j >= GP / 2 && z > -0.02f && z < 1.02f, pillar = j < GP / 2 + 1 && ((z > 0.60f && z < 0.72f) || z > 1.42f), frame = p.y + .48f < sill; (void)frame;
                s.v.push_back(roof || pillar ? vt(p, {}, paint, 0) : vt(p, {}, glass, .25f)); } }
        for (int i = 0; i < GZ; ++i) for (int j = 0; j < GP; ++j) { const unsigned a = unsigned(v1) + unsigned(i * (GP + 1) + j), b = a + GP + 1; if (side > 0) quad(s, a, a + 1, b + 1, b); else quad(s, a, b, b + 1, a + 1); }
        soften(s, v1, i1);
        for (size_t k = v0; k < s.v.size(); ++k) if (std::fabs(s.v[k].p.x) < 1e-4f) s.v[k].n = norm({0, s.v[k].n.y, s.v[k].n.z}); // the two halves meet without a seam
    }
    auto box = [&](V3 a, V3 b, V3 c, float kind) { for (int f = 0; f < 6; ++f) { const int ax = f / 2; const float sg = f & 1 ? 1.f : -1.f; const V3 n = ax == 0 ? V3{sg, 0, 0} : ax == 1 ? V3{0, sg, 0} : V3{0, 0, sg}; const unsigned v = unsigned(s.v.size());
        const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}; const V3 m = (a + b) * .5f, h = (b - a) * .5f; for (auto& k : q) { const V3 e = ax == 0 ? V3{sg, k[0] * sg, k[1]} : ax == 1 ? V3{k[1], sg, k[0] * sg} : V3{k[0] * sg, k[1], sg}; s.v.push_back(vt({m.x + e.x * h.x, m.y + e.y * h.y - .48f, m.z + e.z * h.z}, n, c, kind)); } quad(s, v, v + 1, v + 2, v + 3); } };
    const V3 black{.012f, .012f, .013f}; box({-.80f, .13f, -2.16f}, {.80f, .155f, -1.80f}, black, .75f); box({-.72f, 1.02f, 1.98f}, {.72f, 1.045f, 2.24f}, black, .75f); // splitter and wing
    for (float x : {-.52f, .52f}) box({x - .015f, .93f, 2.02f}, {x + .015f, 1.025f, 2.14f}, black, .75f); for (float x : {-1.f, 1.f}) { box({x * .90f - .095f, .925f, -.47f}, {x * .90f + .095f, 1.02f, -.39f}, paint * .8f, .75f); box({x * .80f - .05f, .89f, -.45f}, {x * .80f + .05f, .94f, -.41f}, black, .75f); }; for (float x : {-.42f, .42f}) box({x - .05f, .27f, 2.10f}, {x + .05f, .35f, 2.23f}, {.05f, .046f, .042f}, .75f);
    return s;
}
Shape carWheel(const CarSpec& sp) { // axle along x, outer face at +x
    Shape s; constexpr int N = 36; const float R = sp.radius, W = .125f, prof[][2] = {{-W, R * .70f}, {-W, R * .93f}, {-W * .8f, R}, {W * .8f, R}, {W, R * .93f}, {W * .92f, R * .73f}, {W * .62f, R * .68f}, {W * .50f, 0}};
    for (int i = 0; i <= N; ++i) { const float a = 2 * 3.14159265f * float(i) / N; for (auto& p : prof) s.v.push_back(vt({p[0], p[1] * std::cos(a), p[1] * std::sin(a)}, {}, {.02f, .02f, .02f}, .5f)); }
    for (unsigned i = 0; i < N; ++i) for (unsigned j = 0; j < 7; ++j) { const unsigned a = i * 8 + j, b = a + 8; quad(s, a, b, b + 1, a + 1); }
    soften(s, 0, 0); for (auto& v : s.v) if (v.p.x > W * .6f && std::hypot(v.p.y, v.p.z) < R * .75f) v.n = norm(v.n + V3{1.5f, 0, 0}); return s;
}
void buildLand(const Track& t, Shape& out, std::vector<Chunk>& chunks) {
    constexpr int C = 28; auto H = [&](int i, int j) { i = std::clamp(i, 0, t.gw - 1); j = std::clamp(j, 0, t.gh - 1); const size_t k = size_t(j * t.gw + i); return t.g[k] - smooth(24, 15, t.gd[k]) * 0.9f; };
    for (int cj = 0; cj + 1 < t.gh; cj += C) for (int ci = 0; ci + 1 < t.gw; ci += C) { Shape p; const int w = std::min(C, t.gw - 1 - ci), h = std::min(C, t.gh - 1 - cj);
        for (int j = 0; j <= h; ++j) for (int i = 0; i <= w; ++i) { const int gi = ci + i, gj = cj + j; const float x = t.minX + float(gi) * Track::kCell, z = t.minZ + float(gj) * Track::kCell, y = H(gi, gj); const V3 n = norm({H(gi - 1, gj) - H(gi + 1, gj), 2 * Track::kCell, H(gi, gj - 1) - H(gi, gj + 1)});
            const float steep = smooth(.90f, .74f, n.y), dry = smooth(10, 34, hills(x * 1.7f + 900, z * 1.7f)), tea = smooth(30, 46, y) * (1 - steep) * smooth(18, 30, t.gd[size_t(gj * t.gw + gi)]); V3 c = mix(V3{.085f, .120f, .035f}, V3{.215f, .165f, .062f}, dry * .8f); c = mix(c, V3{.060f, .150f, .035f}, tea); c = mix(c, V3{.185f, .085f, .045f}, steep);
            p.v.push_back(vt({x, y, z}, n, c, tea * .099f)); }
        for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) { const unsigned a = unsigned(j * (w + 1) + i), b = a + unsigned(w) + 1; quad(p, a, b, b + 1, a + 1); } bin(out, chunks, p); }
}
void buildRoad(const Track& t, Shape& out, std::vector<Chunk>& chunks) {
    static const float X[] = {-19.5f, -14, -10.5f, -8.2f, -6.8f, -6, -4.6f, -2.3f, 0, 2.3f, 4.6f, 6, 6.8f, 8.2f, 10.5f, 14, 19.5f}; constexpr int K = int(std::size(X)); const int n = int(t.pts.size()); constexpr int L = 40;
    for (int c = 0; c < n; c += L) { Shape p; const int m = std::min(L, n - c); for (int i = 0; i <= m; ++i) { const RoadPoint& r = t.at(c + i); for (float x : X) { const V3 flat = norm(V3{r.right.x, 0, r.right.z}); const float e = std::clamp(x, -6.f, 6.f), hx = r.p.x + flat.x * x, hz = r.p.z + flat.z * x; const float y = t.land(hx, hz, std::fabs(x), r.p.y - e * r.bank) - (std::fabs(x) > 19 ? .5f : 0); p.v.push_back(vt({hx, y, hz}, {}, {.125f, .125f, .040f}, 1, x, float(c + i) * Track::kStep)); } }
        for (int i = 0; i < m; ++i) for (int j = 0; j + 1 < K; ++j) { const unsigned a = unsigned(i * K + j), b = a + unsigned(K); quad(p, a, a + 1, b + 1, b); } soften(p, 0, 0); bin(out, chunks, p); }
}
void buildProps(const Track& t, Shape& out, std::vector<Chunk>& chunks) {
    Rnd r{77777}; const int n = int(t.pts.size()); constexpr int L = 60;
    auto tube = [&](Shape& s, V3 a, V3 b, float ra, float rb, V3 col, int N) { const V3 d = norm(b - a), x = norm(cross(d, std::fabs(d.y) > .9f ? V3{1, 0, 0} : V3{0, 1, 0})), y = cross(d, x); const unsigned v = unsigned(s.v.size()); for (int i = 0; i <= N; ++i) { const float q = 6.2831853f * float(i) / float(N); const V3 o = x * std::cos(q) + y * std::sin(q); s.v.push_back(vt(a + o * ra, o, col, .4f)); s.v.push_back(vt(b + o * rb, o, col, .4f)); } for (unsigned i = 0; i < unsigned(N); ++i) quad(s, v + i * 2, v + i * 2 + 2, v + i * 2 + 3, v + i * 2 + 1); };
    auto crown = [&](Shape& s, V3 c, float rx, float ry, V3 col) { constexpr int A = 16, B = 6; const unsigned v = unsigned(s.v.size()); for (int j = 0; j <= B; ++j) for (int i = 0; i <= A; ++i) { const float th = 6.2831853f * float(i % A) / A, ph = 3.14159265f * float(j) / B; const float k = 1 + .22f * std::sin(th * 3 + c.x) + .13f * std::sin(th * 5 + c.z); V3 o{std::sin(ph) * std::cos(th) * k, std::cos(ph), std::sin(ph) * std::sin(th) * k}; if (o.y < 0) o.y *= .35f; const V3 e = col * (.45f + .55f * smooth(-.35f, 1, o.y)); s.v.push_back(vt(c + V3{o.x * rx, o.y * ry, o.z * rx}, norm({o.x, o.y * 2.2f + .1f, o.z}), e, .4f)); }
        for (unsigned j = 0; j < B; ++j) for (unsigned i = 0; i < A; ++i) { const unsigned a = v + j * (A + 1) + i, b = a + A + 1; quad(s, a, a + 1, b + 1, b); } };
    for (int c = 0; c < n; c += L) { Shape p; const int m = std::min(L, n - c);
        for (int i = c; i < c + m; ++i) { const RoadPoint& q = t.at(i); const V3 flat = norm(V3{q.right.x, 0, q.right.z});
            if (i % 7 == 0) for (float sd : {-1.f, 1.f}) { const bool outer = std::fabs(q.curve) > 1 / 160.f && q.curve * sd < 0; if (!outer && i % 21) continue; const float x = sd * 6.9f; const V3 o{q.p.x + flat.x * x, 0, q.p.z + flat.z * x}; int h = i; const float y = t.ground(o.x, o.z, h).height; // whitewashed posts, black at the foot
                tube(p, {o.x, y - .2f, o.z}, {o.x, y + .28f, o.z}, .085f, .085f, {.02f, .02f, .02f}, 6); tube(p, {o.x, y + .28f, o.z}, {o.x, y + .82f, o.z}, .085f, .07f, {.72f, .70f, .64f}, 6); }
            for (int k = 0; k < 2; ++k) if (r() < .30f) { const float sd = r() < .5f ? -1.f : 1.f, x = sd * (13 + 120 * r() * r()); const V3 o{q.p.x + flat.x * x, 0, q.p.z + flat.z * x}; int h = -1; const Ground g = t.ground(o.x, o.z, h); if (std::fabs(g.lateral) < 12.5f || g.normal.y < .8f) continue; const float y = g.height;
                if (r() < .55f) { const float H = 5.5f + 4 * r(), R0 = 3.2f + 2.6f * r(); const V3 bark{.075f, .055f, .040f}, fork{o.x + r() - .5f, y + H * .55f, o.z + r() - .5f}; tube(p, {o.x, y - .4f, o.z}, fork, .24f, .17f, bark, 6); for (int b = 0; b < 3; ++b) { const float a = 2.1f * float(b) + r(); tube(p, fork, {fork.x + std::cos(a) * R0 * .55f, y + H * .97f, fork.z + std::sin(a) * R0 * .55f}, .12f, .05f, bark, 4); } crown(p, {fork.x, y + H, fork.z}, R0, 1.35f, {.060f, .085f, .030f}); crown(p, {fork.x + R0 * .4f, y + H + .5f, fork.z - R0 * .25f}, R0 * .6f, 1.0f, {.075f, .10f, .035f}); }
                else { const float R0 = .7f + 1.1f * r(); crown(p, {o.x, y + R0 * .35f, o.z}, R0, R0 * .8f, {.055f, .080f, .028f}); } } }
        bin(out, chunks, p); }
}
