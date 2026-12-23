#include "world/landmarks.hpp"
#include "world/world.hpp"

#include <chrono>
#include <cstdio>
int main(int argc, char** argv) {
    using C = std::chrono::steady_clock;
    const auto t0 = C::now();
    static World w;
    const double ms = std::chrono::duration<double, std::milli>(C::now() - t0).count();
    int bad = 0;
    float km = 0, steep = 0, sharp = 0;
    for (auto& r : w.roads) {
        km += float(r.p.size()) * World::kStep / 1000;
        float g = 0, c = 0;
        int gi = 0;
        for (size_t i = 3; i + 3 < r.p.size(); ++i) {
            const V3 d = r.p[i].dir;
            const float s = std::fabs(d.y) / std::hypot(d.x, d.z);
            if (s > g)
                g = s, gi = int(i);
            c = std::max(c, std::fabs(r.p[i].curve));
        }
        steep = std::max(steep, g);
        sharp = std::max(sharp, c);
        if (g > .16f || c > 1 / 9.f || r.name.find(' ') == std::string::npos)
            printf("  %-24s %5.2f km, steepest %4.1f%% at %d (%.0f, %.0f), tightest %.0f m\n", r.name.c_str(),
                   double(r.p.size()) * .002, double(g * 100), gi, double(r.p[size_t(gi)].p.x),
                   double(r.p[size_t(gi)].p.z), double(1 / std::max(c, 1e-4f)));
        if (g > .24f)
            ++bad;
    }
    size_t things = 0;
    int per[32] = {};
    for (int j = 0; j < w.tilesAcross(); ++j)
        for (int i = 0; i < w.tilesAcross(); ++i)
            for (auto& t : w.things(i, j)) {
                ++things;
                ++per[int(t.kind)];
            }
    printf("made in %.0f ms: %zu roads, %.1f km, %zu junctions, %zu things\n", ms, w.roads.size(), double(km),
           w.junctions.size(), things);
    for (int i = 0; i < 23; ++i)
        printf("%d:%d ", i, per[i]);
    puts("");
    // The surface under a car must have no steps: walk every road, left, middle and right
    float jump = 0;
    V3 jp;
    for (auto& r : w.roads)
        for (float s : {-.8f, 0.f, .8f}) {
            float last = 0;
            for (size_t i = 0; i < r.p.size(); ++i)
                for (int h = 0; h < 2; ++h) {
                    const V3 p = mix(r.p[i].p, r.at(int(i) + 1).p, .5f * float(h)) + r.p[i].right * (s * r.half);
                    const float y = w.height(p.x, p.z), d = (i || h) ? std::fabs(y - last) : 0;
                    if (d > jump && i + 1 < r.p.size())
                        jump = d, jp = p;
                    last = y;
                }
        }
    printf("biggest step along any road %.2f m in 1 m, at %.0f, %.0f\n", double(jump), double(jp.x), double(jp.z));
    bad += jump > .45f;
    int blocked = 0;
    for (auto& r : w.roads)
        for (size_t i = 0; i < r.p.size(); i += 5)
            if (w.ground(r.p[i].p.x, r.p[i].p.z).water > .6f) {
                ++blocked;
                printf("  %s is under water at %.0f, %.0f (sample %zu)\n", r.name.c_str(), double(r.p[i].p.x),
                       double(r.p[i].p.z), i);
            }
    // What stands in the yards stays in the yards
    int yard = 0, inRoad = 0;
    for (int j = 0; j < w.tilesAcross(); ++j)
        for (int i = 0; i < w.tilesAcross(); ++i)
            for (auto& t : w.things(i, j)) {
                if (t.kind < ThingKind::Shed || t.kind == ThingKind::Landmark)
                    continue;
                ++yard;
                for (float x : {-t.w, 0.f, t.w})
                    for (float z : {-t.d, 0.f, t.d}) {
                        const float c = std::cos(t.face), n = std::sin(t.face);
                        inRoad += w.ground(t.o.x + x * c + z * n, t.o.z - x * n + z * c).road ? 1 : 0;
                    }
            }
    printf("%d things in the yards, corners of them in a road: %d\n", yard, inRoad);
    bad += inRoad > 0 || yard < 5000;
    // Every landmark found ground near its place, and nothing solid of it blocks a road
    int marks = 0, block = 0;
    std::vector<Solid> solid;
    for (int j = 0; j < w.tilesAcross(); ++j)
        for (int i = 0; i < w.tilesAcross(); ++i)
            for (auto& t : w.things(i, j))
                if (t.kind == ThingKind::Landmark) {
                    ++marks;
                    const Landmark& m = landmarks()[t.seed];
                    const float off = std::hypot(t.o.x - m.x, t.o.z - m.z);
                    if (off > 160) {
                        printf("  landmark %u stands %.0f m from its place\n", t.seed, double(off));
                        ++block;
                    }
                    w.solids(t.o, 40, solid);
                    for (const Solid& s : solid)
                        if (len(s.o - t.o) < 28 && s.w > 1)
                            for (float a : {-1.f, 1.f})
                                for (float c : {-1.f, 1.f}) {
                                    const V3 p = s.o + s.x * (a * s.w) + s.z * (c * s.d);
                                    block += w.ground(p.x, p.z).road ? 1 : 0;
                                }
                }
    printf("%d of %zu landmarks stand, %d in the way\n", marks, landmarks().size(), block);
    bad += marks != int(landmarks().size()) || block > 0;
    printf("road points under deep water: %d\n", blocked);
    bad += blocked > 0;
    int lost = 0;
    const Spot a{w.roadNamed("Uhuru Avenue"), 20, 0};
    for (size_t k = 0; k < w.roads.size(); ++k)
        if (w.path(a, {int(k), int(w.roads[k].p.size() / 2), 0}).empty()) {
            ++lost;
            printf("  cannot reach %s\n", w.roads[k].name.c_str());
        }
    bad += lost;
    const Spot to{w.roadNamed("Jangwa Road"), 900, 0};
    const auto t1 = C::now();
    const auto s = w.path(a, to);
    const Route r(w, s, false);
    printf("a drive to the desert: %.1f km, found in %.1f ms\n", double(r.length() / 1000),
           std::chrono::duration<double, std::milli>(C::now() - t1).count());
    const auto t2 = C::now();
    float sum = 0;
    for (int i = 0; i < 200000; ++i)
        sum += w.ground(-800 + .008f * float(i), 3 + .001f * float(i)).height;
    printf("one look at the ground: %.2f us (%.0f)\n",
           std::chrono::duration<double, std::micro>(C::now() - t2).count() / 200000, double(sum));
    if (argc > 1) {
        const int N = 1260;
        FILE* f = fopen(argv[1], "wb");
        fprintf(f, "P6\n%d %d\n255\n", N, N);
        std::vector<unsigned char> px(size_t(N) * N * 3);
        auto P = [&](float x) { return (x + World::kReach) / (2 * World::kReach) * N; };
        for (int j = 0; j < N; ++j)
            for (int i = 0; i < N; ++i) {
                const float x = (float(i) + .5f) / N * 2 * World::kReach - World::kReach,
                            z = (float(j) + .5f) / N * 2 * World::kReach - World::kReach, h = w.land(x, z),
                            hx = w.land(x + 10, z) - h, sh = std::clamp(.75f - hx * .06f, .35f, 1.2f);
                const V3 b = w.biome(x, z);
                V3 c = mix(V3{.42f, .46f, .24f}, V3{.72f, .54f, .34f}, b.y);
                c = mix(c, V3{.16f, .38f, .18f}, b.z);
                c = mix(c, V3{.45f, .42f, .42f}, b.x);
                if (h < 0)
                    c = {.12f, .3f, .4f};
                float lv;
                if ((x > 850 || x < -2850) && w.river(x, z, lv) < 0)
                    c = {.15f, .4f, .5f};
                if (w.clear(x, z) < 1)
                    c = V3{1, .9f, .7f} * 1.2f;
                unsigned char* o = &px[size_t(j * N + i) * 3];
                o[0] = (unsigned char)(255 * clamp01(c.x * sh));
                o[1] = (unsigned char)(255 * clamp01(c.y * sh));
                o[2] = (unsigned char)(255 * clamp01(c.z * sh));
            }
        for (int j = 0; j < w.tilesAcross(); ++j)
            for (int i = 0; i < w.tilesAcross(); ++i)
                for (auto& t : w.things(i, j))
                    if (t.w > 2) {
                        const int x = int(P(t.o.x)), z = int(P(t.o.z));
                        if (x >= 0 && z >= 0 && x < N && z < N) {
                            unsigned char* o = &px[size_t(z * N + x) * 3];
                            o[0] = 200;
                            o[1] = 60;
                            o[2] = 60;
                        }
                    }
        fwrite(px.data(), 1, px.size(), f);
        fclose(f);
    }
    printf(bad ? "PROBLEMS: %d\n" : "world is sound\n", bad);
    return bad != 0;
}
