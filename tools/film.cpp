// Films one whole stride from the side and from the front, eight pictures a row, and prints the angles of the joints.
// film out.ppm <metres a second> ...
#include "render/figure.hpp"

#include <cstdio>
#include <cstdlib>
namespace {
constexpr int kW = 190, kH = 260, kPhases = 8;
struct Sheet {
    int w, h;
    std::vector<V3> c;
    std::vector<float> z;
    Sheet(int a, int b) : w(a), h(b), c(size_t(a) * size_t(b), {.80f, .80f, .78f}), z(c.size(), -1e9f) {}
    void triangle(const V3 (&p)[3], V3 colour) { // x, y in pixels, z towards the eye
        const float area = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y);
        if (std::fabs(area) < 1e-6f)
            return;
        const int x0 = std::max(0, int(std::min({p[0].x, p[1].x, p[2].x}))),
                  x1 = std::min(w - 1, int(std::max({p[0].x, p[1].x, p[2].x})) + 1),
                  y0 = std::max(0, int(std::min({p[0].y, p[1].y, p[2].y}))),
                  y1 = std::min(h - 1, int(std::max({p[0].y, p[1].y, p[2].y})) + 1);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float X = float(x) + .5f, Y = float(y) + .5f;
                float k[3];
                for (int i = 0; i < 3; ++i) {
                    const V3 &a = p[(i + 1) % 3], &b = p[(i + 2) % 3];
                    k[i] = ((b.x - a.x) * (Y - a.y) - (X - a.x) * (b.y - a.y)) / area;
                }
                if (k[0] < 0 || k[1] < 0 || k[2] < 0)
                    continue;
                const float d = k[0] * p[0].z + k[1] * p[1].z + k[2] * p[2].z;
                const size_t at = size_t(y) * size_t(w) + size_t(x);
                if (d > z[at])
                    z[at] = d, c[at] = colour;
            }
    }
};
float deg(float r) {
    return r * 57.29578f;
}
} // namespace
int main(int argc, char** argv) {
    if (argc < 3) {
        puts("film out.ppm <metres a second> ...");
        return 1;
    }
    const int rows = (argc - 2) * 2;
    Sheet sheet(kW * kPhases, kH * rows);
    for (int r = 0; r < rows; ++r) {
        Body b;
        b.pace = float(atof(argv[2 + r / 2]));
        b.vel = {0, 0, -b.pace};
        b.wish.look = {0, 0, -1};
        const bool front = r & 1;
        if (!front)
            printf("%.1f m/s   phase   hip  knee   (left leg; hip + ahead of the body, knee 0 = straight)\n",
                   double(b.pace));
        for (int i = 0; i < kPhases; ++i) {
            b.stride = float(i) / kPhases;
            const Stance s = stanceOf(b, 0, 0, 0);
            Shape shape;
            drawFigure(shape, {}, 0, s, lookOf(0), Close::Near);
            const float ox = kW * (float(i) + .5f), oy = kH * float(r + 1) - 14.f, k = 125;
            for (int x = kW * i; x < kW * (i + 1) - 6; ++x)
                sheet.c[size_t(int(oy) * sheet.w + x)] = {.25f, .25f, .28f};
            for (size_t t = 0; t + 2 < shape.i.size(); t += 3) {
                V3 p[3], n{};
                V3 c{};
                for (int q = 0; q < 3; ++q) {
                    const Vtx& v = shape.v[shape.i[t + size_t(q)]];
                    // from the side they go to the right; from the front they come at you
                    p[q] = front ? V3{ox - v.p.x * k, oy - v.p.y * k, -v.p.z}
                                 : V3{ox - v.p.z * k, oy - v.p.y * k, v.p.x * -1};
                    n += v.n * (1 / 3.f);
                    c += V3{v.c[0], v.c[1], v.c[2]} * (1 / 3.f);
                }
                // the far arm and leg are drawn darker, so it can be told which is which
                const float x = (shape.v[shape.i[t]].p.x + shape.v[shape.i[t + 1]].p.x) * .5f;
                const float light =
                    .55f + .45f * std::max(0.f, dot(norm(n), norm(front ? V3{-.3f, .7f, -.8f} : V3{-.8f, .7f, -.4f})));
                const float side = !front && x > .06f ? .45f : 1;
                sheet.triangle(p, V3{std::sqrt(c.x), std::sqrt(c.y), std::sqrt(c.z)} * (light * side * 1.25f));
            }
            if (!front) {
                const V3 hip = s.pelvis + swung({-.088f, -.045f, 0}, s.hips);
                V3 ankle = s.foot[0];
                const V3 knee = bend(hip, ankle, kThigh, kShin, {0, .12f, -1});
                const V3 up = hip - knee, low = knee - ankle;
                printf("          %5.0f%% %5.0f %5.0f\n", 100.0 * i / kPhases, double(deg(std::atan2(up.z, up.y))),
                       double(deg(std::acos(std::clamp(dot(norm(up), norm(low)), -1.f, 1.f)))));
            }
        }
    }
    FILE* f = fopen(argv[1], "wb");
    if (!f)
        return 1;
    fprintf(f, "P6\n%d %d\n255\n", sheet.w, sheet.h);
    for (const V3& c : sheet.c)
        for (float x : {c.x, c.y, c.z})
            fputc(int(255 * std::clamp(x, 0.f, 1.f)), f);
    fclose(f);
}
