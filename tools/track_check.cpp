// Prints the road's shape and writes an SVG map: tightest corner, steepest climb, and whether two parts come too close.
#include "world/track.hpp"

#include <cstdio>
int main(int c, char** v) {
    Track t;
    float tight = 0, steep = 0, close = 1e9f;
    int n = int(t.pts.size()), tightAt = 0, closeAt = 0;
    int hair = 0, sharp = 0;
    for (int i = 0; i < n; ++i) {
        const auto& a = t.pts[size_t(i)];
        if (std::fabs(a.curve) > tight) {
            tight = std::fabs(a.curve);
            tightAt = i;
        }
        steep = std::max(steep, std::fabs(a.dir.y));
        hair += std::fabs(a.curve) > 1 / 35.f;
        sharp += std::fabs(a.curve) > 1 / 90.f;
        for (int j = i + 60; j < n && j < i + n - 60; j += 2) {
            const V3 d = t.pts[size_t(j)].p - a.p;
            const float l = std::hypot(d.x, d.z);
            if (l < close) {
                close = l;
                closeAt = i;
            }
        }
    }
    printf("length %.0f m, tightest %.0f m radius at %d m, steepest %.0f%%, closest two parts %.0f m at %d m, in "
           "hairpins %d m, in corners %d m\n",
           t.length(), 1 / tight, tightAt * 2, steep * 100, close, closeAt * 2, hair * 2, sharp * 2);
    float worst = 0;
    int h = -1;
    for (int i = 0; i < n; ++i) {
        const auto& r = t.pts[size_t(i)];
        const Ground g = t.ground(r.p.x, r.p.z, h);
        worst = std::max(worst, std::fabs(g.height - r.p.y));
    }
    printf("worst height error on the centre line %.3f m\n", worst);
    if (c > 1) {
        FILE* f = fopen(v[1], "w");
        fprintf(
            f,
            "<svg xmlns='http://www.w3.org/2000/svg' viewBox='-60 -760 1100 1230' width='800'><rect x='-60' y='-760' "
            "width='1100' height='1230' fill='#1b1a18'/><path fill='none' stroke='#eee' stroke-width='9' d='M");
        for (auto& p : t.pts)
            fprintf(f, "%.1f %.1f ", p.p.x, p.p.z);
        fprintf(f, "Z'/><circle r='12' fill='#ff8a4c'/></svg>");
        fclose(f);
    }
}
