// Films one whole stride from the side and from the front, eight pictures a row, and prints the angles of the joints.
// film out.ppm <metres a second> ...            every phase of a stride, from the side and from the front
// film out.ppm turn <metres a second> <degrees>  a second of play: straight on, then the keys ask for another way
// film out.ppm near <metres a second>            large, from behind, the side and the front, to look at the joints
// film out.ppm idle                              what people do with themselves while they stand about
#include "game/foot.hpp"
#include "render/figure.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace {
constexpr int kW = 190, kH = 260, kPhases = 8;
struct Sheet {
    int w, h;
    std::vector<V3> c;
    std::vector<float> z;
    Sheet(int a, int b) : w(a), h(b), c(size_t(a) * size_t(b), {.80f, .80f, .78f}), z(c.size(), -1e9f) {}
    void triangle(const V3 (&p)[3], const V3 (&hue)[3]) { // x, y in pixels, z towards the eye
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
                    z[at] = d, c[at] = hue[0] * k[0] + hue[1] * k[1] + hue[2] * k[2];
            }
    }
};
float deg(float r) {
    return r * 57.29578f;
}
/// The body as seen from `from` (radians: 0 from behind, a quarter turn from its left), feet at (ox, oy), `k` pixels
/// to the metre.
void picture(Sheet& sheet, const Shape& shape, float from, float ox, float oy, float k, bool dimFar) {
    const float c = std::cos(from), n = std::sin(from);
    const V3 lamp = norm(V3{-.5f, .75f, .7f});
    for (size_t t = 0; t + 2 < shape.i.size(); t += 3) {
        V3 p[3], hue[3];
        for (int q = 0; q < 3; ++q) {
            const Vtx& v = shape.v[shape.i[t + size_t(q)]];
            auto turned = [&](V3 a) { return V3{a.x * c + a.z * n, a.y, a.z * c - a.x * n}; };
            const V3 a = turned(v.p);
            p[q] = {ox + a.x * k, oy - a.y * k, a.z};
            const float light = .5f + .5f * std::max(0.f, dot(norm(turned(v.n)), lamp)),
                        far = dimFar && a.z < -.06f ? .5f : 1;
            hue[q] = V3{std::sqrt(v.c[0]), std::sqrt(v.c[1]), std::sqrt(v.c[2])} * (light * far * 1.25f);
        }
        sheet.triangle(p, hue);
    }
}
bool save(const Sheet& sheet, const char* name) {
    FILE* f = fopen(name, "wb");
    if (!f)
        return false;
    fprintf(f, "P6\n%d %d\n255\n", sheet.w, sheet.h);
    for (const V3& c : sheet.c)
        for (float x : {c.x, c.y, c.z})
            fputc(int(255 * std::clamp(x, 0.f, 1.f)), f);
    fclose(f);
    return true;
}
constexpr float kQuarter = 1.5707963f;
/// One second as it is played, a picture every tenth: the eye stays behind where the walk began.
Sheet turning(float pace, float degrees) {
    static const World world;
    Folk folk(world);
    folk.me().pos = world.at(world.nearest(0, 200)).p;
    Body& b = folk.me();
    b.face = 0;
    Figures figures;
    Sheet sheet(kW * 10, kH * 2);
    int shot = 0;
    for (int i = 0; i < 200; ++i) {
        const float a = i >= 90 ? degrees / 57.29578f : 0;
        b.wish.move = {std::sin(a), 0, -std::cos(a)};
        b.wish.look = {0, 0, -1};
        b.wish.run = pace > 3;
        folk.step(.01f);
        folk.news.clear();
        if (i % 2)
            continue;
        Shape shape;
        figures.draw(shape, folk, b.pos + V3{0, 1.5f, 3}, float(i) * .01f, .02f, 0, 0);
        if (i >= 84 && (i - 84) % 10 == 0 && shot < 10) {
            for (Vtx& v : shape.v)
                v.p = v.p - b.pos;
            for (int row = 0; row < 2; ++row)
                picture(sheet, shape, row ? kQuarter : 0, kW * (float(shot) + .5f), float(kH * (row + 1) - 14), 125,
                        false);
            printf("%.2f s: faces %4.0f, goes %4.0f, pushed %5.1f sideways\n", float(i - 90) * .01f,
                   double(deg(-b.face)), double(deg(std::atan2(b.vel.x, -b.vel.z))), double(b.push.x));
            ++shot;
        }
    }
    return sheet;
}
Sheet close(float pace) {
    Sheet sheet(460 * 4, 900);
    for (int i = 0; i < 4; ++i) {
        Body b;
        b.pace = pace;
        b.vel = {0, 0, -pace};
        b.wish.look = {0, 0, -1};
        b.stride = .12f + float(i) * .01f;
        Shape shape;
        drawFigure(shape, {}, 0, stanceOf(b, 0, 0, 0), lookOf(0), Close::Near);
        picture(sheet, shape, std::array<float, 4>{0, .8f, kQuarter, 3.6f}[size_t(i)], 460 * (float(i) + .5f), 880, 460,
                false);
    }
    return sheet;
}
} // namespace
int main(int argc, char** argv) {
    if (argc < 3) {
        puts("film out.ppm <metres a second> ...");
        return 1;
    }
    if (!strcmp(argv[2], "turn") && argc > 4)
        return !save(turning(float(atof(argv[3])), float(atof(argv[4]))), argv[1]);
    if (!strcmp(argv[2], "near") && argc > 3)
        return !save(close(float(atof(argv[3]))), argv[1]);
    if (!strcmp(argv[2], "idle")) { // what people do with themselves: one habit a row, and last a child waving
        Sheet sheet(kW * kPhases, kH * (kHabits + 1));
        for (int r = 0; r <= kHabits; ++r)
            for (int i = 0; i < kPhases; ++i) {
                const Body b;
                Shape shape;
                const float T = 1.7f * float(i) + (r == kHabits ? .05f : 0);
                drawFigure(shape, {}, 0, idly(.2f * float(r) + .05f, Idle::Stands, T, b, 0, 0, r == kHabits),
                           lookOf(11 + r), Close::Near);
                picture(sheet, shape, i & 1 ? 1.3f * kQuarter : 2 * kQuarter, kW * (float(i) + .5f),
                        float(kH * (r + 1) - 14), 125, false);
            }
        return !save(sheet, argv[1]);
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
            for (int x = kW * i; x < kW * (i + 1) - 6; ++x)
                sheet.c[size_t((kH * (r + 1) - 14) * sheet.w + x)] = {.25f, .25f, .28f};
            picture(sheet, shape, front ? 2 * kQuarter : kQuarter, kW * (float(i) + .5f), float(kH * (r + 1) - 14), 125,
                    !front);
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
    return !save(sheet, argv[1]);
}
