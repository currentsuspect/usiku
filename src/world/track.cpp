#include "world/track.hpp"
namespace {
float hash(int x, int z) {
    unsigned h = unsigned(x) * 374761393u + unsigned(z) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xffff) / 65535.f;
}
float vnoise(float x, float z) {
    const float fx = std::floor(x), fz = std::floor(z);
    const int ix = int(fx), iz = int(fz);
    float u = x - fx, v = z - fz;
    u = u * u * (3 - 2 * u);
    v = v * v * (3 - 2 * v);
    return mix(mix(hash(ix, iz), hash(ix + 1, iz), u), mix(hash(ix, iz + 1), hash(ix + 1, iz + 1), u), v);
}
// x, z, height. A highland loop: long straight, fast sweepers, a climb of hairpins, a downhill run home.
const V3 kCtl[] = {{0, 6, 0},       {0, 4, -160},    {0, 3, -330},    {14, 4, -500},   {80, 7, -640},   {210, 12, -700},
                   {340, 17, -650}, {420, 21, -540}, {520, 25, -470}, {650, 28, -480}, {740, 32, -560}, {860, 37, -590},
                   {960, 41, -520}, {975, 45, -400}, {900, 48, -335}, {780, 51, -330}, {700, 54, -318}, {672, 56, -290},
                   {690, 58, -262}, {760, 60, -248}, {880, 62, -240}, {950, 64, -222}, {972, 65, -192}, {950, 67, -164},
                   {870, 69, -150}, {770, 70, -138}, {660, 69, -110}, {600, 66, -40},  {640, 62, 50},   {740, 57, 110},
                   {780, 51, 210},  {710, 46, 300},  {580, 41, 310},  {470, 36, 250},  {370, 30, 260},  {310, 25, 350},
                   {210, 19, 410},  {90, 13, 380},   {20, 9, 270},    {0, 7, 140}};
} // namespace
float hills(float x, float z) {
    return 60 * (vnoise(x / 420 + 7, z / 420 + 3) - 0.35f) + 16 * (vnoise(x / 110, z / 110) - 0.5f) +
           2.2f * (vnoise(x / 24, z / 24) - 0.5f);
}
Track::Track() {
    const int n = int(std::size(kCtl));
    std::vector<V3> fine; // centripetal enough: the points are evenly spread
    for (int i = 0; i < n; ++i) {
        const V3 a = kCtl[(i + n - 1) % n], b = kCtl[i], c = kCtl[(i + 1) % n], d = kCtl[(i + 2) % n];
        for (int k = 0; k < 64; ++k) {
            const float t = float(k) / 64, t2 = t * t, t3 = t2 * t;
            fine.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * t2 + (b * 3 - a - c * 3 + d) * t3) *
                           0.5f);
        }
    }
    float total = 0;
    for (size_t i = 0; i < fine.size(); ++i)
        total += len(fine[(i + 1) % fine.size()] - fine[i]);
    const int m = int(total / kStep);
    const float step = total / float(m);
    std::vector<V3> p;
    float acc = 0, want = 0;
    for (size_t i = 0; i < fine.size() && int(p.size()) < m; ++i) {
        const V3 a = fine[i], b = fine[(i + 1) % fine.size()];
        const float l = len(b - a);
        while (want < acc + l && int(p.size()) < m) {
            p.push_back(mix(a, b, (want - acc) / l));
            want += step;
        }
        acc += l;
    }
    for (int pass = 0; pass < 60; ++pass) {
        auto q = p;
        for (int i = 0; i < m; ++i)
            q[size_t(i)] = p[size_t((i + m - 1) % m)] * 0.25f + p[size_t(i)] * 0.5f + p[size_t((i + 1) % m)] * 0.25f;
        p = q;
    }
    pts.resize(size_t(m));
    auto P = [&](int i) { return p[size_t(((i % m) + m) % m)]; };
    for (int i = 0; i < m; ++i) {
        RoadPoint& r = pts[size_t(i)];
        r.p = P(i);
        r.dir = norm(P(i + 1) - P(i - 1));
        const V3 a = norm(P(i) - P(i - 4)), b = norm(P(i + 4) - P(i));
        r.curve = -(cross(a, b).y) / (4 * step);
    }
    for (int i = 0; i < m; ++i) { // bank into the corner, eased over 40 m
        float s = 0;
        for (int k = -10; k <= 10; ++k)
            s += at(i + k).curve;
        pts[size_t(i)].bank = std::clamp(s / 21 * 4.5f, -0.085f, 0.085f);
    }
    minX = minZ = 1e9f;
    maxX = maxZ = -1e9f;
    for (auto& r : pts) {
        const V3 flat = norm(cross(r.dir, {0, 1, 0}));
        r.right = norm(flat - V3{0, 1, 0} * r.bank); // right edge drops when turning right
        minX = std::min(minX, r.p.x);
        maxX = std::max(maxX, r.p.x);
        minZ = std::min(minZ, r.p.z);
        maxZ = std::max(maxZ, r.p.z);
    }
    bake();
    rail.assign(pts.size(), 0);
    village.assign(pts.size(), 0);
    for (int i = 0; i < m; ++i) { // steel on the outside of every tight corner, starting before it and ending after
        float worst = 0;
        for (int k = -9; k <= 9; ++k)
            if (std::fabs(at(i + k).curve) > std::fabs(worst))
                worst = at(i + k).curve;
        if (std::fabs(worst) > 1 / 75.f)
            rail[size_t(i)] = worst > 0 ? 1 : 2;
        const float d = float(i) * kStep;
        village[size_t(i)] =
            std::max(smooth(60, 110, d) * smooth(330, 280, d), smooth(3310, 3350, d) * smooth(3480, 3440, d));
    }
}
void Track::bake() {
    minX -= kMargin;
    minZ -= kMargin;
    maxX += kMargin;
    maxZ += kMargin;
    gw = int((maxX - minX) / kCell) + 2;
    gh = int((maxZ - minZ) / kCell) + 2;
    g.resize(size_t(gw) * size_t(gh));
    gd.resize(g.size());
    for (int j = 0; j < gh; ++j)
        for (int i = 0; i < gw; ++i) {
            const float x = minX + float(i) * kCell, z = minZ + float(j) * kCell;
            float sw = 0, sh = 0, best = 1e18f;
            for (size_t k = 0; k < pts.size();
                 k += 3) { // every nearby stretch pulls the land to its own height, so two hairpin legs meet gently
                const V3 p = pts[k].p;
                const float d2 = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) + 4, w = 1 / (d2 * d2);
                sw += w;
                sh += w * p.y;
                best = std::min(best, d2);
            }
            const float d = std::sqrt(best);
            gd[size_t(j * gw + i)] = d;
            const float wild = 14 + hills(x, z) + 0.25f * std::max(0.f, d - 200);
            g[size_t(j * gw + i)] = mix(sh / sw - 0.4f, wild, smooth(10, 130, d)) +
                                    smooth(12, 40, d) * 0.9f * (vnoise(x / 9, z / 9) - 0.5f);
        }
}
int Track::nearest(float x, float z, int hint, float& lateral, float& frac) const {
    const int n = int(pts.size());
    int best = 0;
    float bd = 1e18f;
    auto tryAt = [&](int i) {
        const RoadPoint& r = at(i);
        const float dx = r.p.x - x, dz = r.p.z - z, d = dx * dx + dz * dz;
        if (d < bd) {
            bd = d;
            best = i;
        }
    };
    if (hint >= 0) {
        for (int k = -12; k <= 12; ++k)
            tryAt(hint + k);
        if (bd > 400)
            hint = -1;
    }
    if (hint < 0) {
        bd = 1e18f;
        for (int i = 0; i < n; i += 4)
            tryAt(i);
        const int c = best;
        for (int k = -4; k <= 4; ++k)
            tryAt(c + k);
    }
    best = ((best % n) + n) % n;
    const RoadPoint& r = at(best);
    const V3 d{x - r.p.x, 0, z - r.p.z};
    frac = std::clamp(dot(d, r.dir) / kStep, -1.f, 1.f);
    const V3 flat = norm(V3{r.right.x, 0, r.right.z});
    const RoadPoint& o = at(best + (frac >= 0 ? 1 : -1));
    const V3 c = mix(r.p, o.p, std::fabs(frac)); // distance from the line, not the point
    lateral = dot(V3{x - c.x, 0, z - c.z}, flat);
    return best;
}
float Track::grid(float x, float z) const {
    const float u = std::clamp((x - minX) / kCell, 0.f, float(gw) - 1.01f),
                v = std::clamp((z - minZ) / kCell, 0.f, float(gh) - 1.01f);
    const int i = int(u), j = int(v);
    const float a = u - float(i), b = v - float(j);
    const float* p = &g[size_t(j * gw + i)];
    return mix(mix(p[0], p[1], a), mix(p[gw], p[gw + 1], a), b);
}
float Track::land(float x, float z, float dist, float roadH) const {
    const float edge = kHalf + kShoulder;
    if (dist <= edge)
        return roadH;
    const float ditch = roadH - 0.4f * (1 - std::exp(-(dist - edge) * 0.5f));
    return mix(ditch, grid(x, z), smooth(edge, edge + 12, dist));
}
Ground Track::ground(float x, float z, int& hint) const {
    float lat, f;
    const int i = nearest(x, z, hint, lat, f);
    hint = i;
    const RoadPoint &a = at(i), &b = at(i + (f >= 0 ? 1 : -1));
    const float t = std::fabs(f);
    auto height = [&](float px, float pz, float l, float along) {
        const float u = std::clamp(l, -(kHalf + kShoulder), kHalf + kShoulder);
        const float h = mix(a.p.y, b.p.y, clamp01(along)) - u * mix(a.bank, b.bank, clamp01(along));
        return land(px, pz, std::fabs(l), h);
    };
    Ground g;
    g.lateral = lat;
    g.along = float(i) + f;
    g.height = height(x, z, lat, t);
    g.road = std::fabs(lat) < kHalf + 0.3f;
    g.grip = g.road ? 1.f : 0.62f;
    const V3 r = norm(V3{a.right.x, 0, a.right.z}), d = norm(V3{a.dir.x, 0, a.dir.z});
    const float e = 0.5f;
    const float side = height(x + r.x * e, z + r.z * e, lat + e, t) - height(x - r.x * e, z - r.z * e, lat - e, t);
    float ahead = a.dir.y / std::max(0.2f, std::hypot(a.dir.x, a.dir.z));
    if (!g.road) {
        const float w = smooth(kHalf + kShoulder, kHalf + kShoulder + 12, std::fabs(lat));
        ahead = mix(ahead, (grid(x + d.x, z + d.z) - grid(x - d.x, z - d.z)) / 2, w);
    }
    g.normal = norm(V3{0, 1, 0} - r * (side / (2 * e)) - d * ahead);
    return g;
}
