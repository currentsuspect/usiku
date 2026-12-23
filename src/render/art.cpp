#include "render/art.hpp"

#include "render/paint.hpp"

#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
namespace {
float h1(int i) {
    uint32_t v = uint32_t(i) * 2654435761u;
    v ^= v >> 15;
    v *= 2246822519u;
    v ^= v >> 13;
    return float(v & 0xffff) / 65535.f;
}
/// Rays with a slight curl, like a sun drawn with a brush.
void sun(Paint& p, float x, float y, float r, float reach, int n, float from, float to) {
    for (int i = 0; i < n; ++i) {
        const float a = mix(from, to, (float(i) + .5f) / float(n)), hw = (to - from) / float(n) * .27f,
                    R = reach * (i & 1 ? .78f : 1.f);
        P q;
        for (int k = 0; k <= 10; ++k) {
            const float f = float(k) / 10, rr = mix(r * 1.14f, R, f), aa = a - hw * (1 - f * .9f) + .10f * f * f;
            q.push_back({x + std::cos(aa) * rr, y + std::sin(aa) * rr, 0});
        }
        for (int k = 10; k >= 0; --k) {
            const float f = float(k) / 10, rr = mix(r * 1.14f, R, f), aa = a + hw * (1 - f * .9f) + .10f * f * f;
            q.push_back({x + std::cos(aa) * rr, y + std::sin(aa) * rr, 0});
        }
        p.poly(q, i & 1 ? kWheels : kCream);
    }
    p.disc(x, y, r * 1.06f, kInk);
    p.disc(x, y, r, kWheels);
    p.disc(x, y, r * .80f, kFlame);
    p.disc(x - r * .05f, y + r * .05f, r * .58f, kRed);
}
void acacia(Paint& p, float x, float y, float s, Col c) {
    p.poly({{x - s * .035f, y, 0},
            {x - s * .02f, y - s * .5f, 0},
            {x - s * .34f, y - s * .82f, 0},
            {x - s * .27f, y - s * .82f, 0},
            {x, y - s * .55f, 0},
            {x + s * .26f, y - s * .84f, 0},
            {x + s * .33f, y - s * .84f, 0},
            {x + s * .03f, y - s * .47f, 0},
            {x + s * .045f, y, 0}},
           c);
    P q;
    for (int i = 0; i <= 26; ++i) {
        const float f = float(i) / 26, a = 3.14159265f * (1 + f);
        q.push_back(
            {x + std::cos(a) * s * .66f, y - s * .78f + std::sin(a) * s * (.23f + .035f * std::sin(f * 21)), 0});
    }
    q.push_back({x + s * .4f, y - s * .74f, 0});
    q.push_back({x - s * .4f, y - s * .74f, 0});
    p.poly(q, c);
}
/// A crowned crane in flight, made of a few long strokes.
void crane(Paint& p, float x, float y, float s, float dir, Col body, Col wing) {
    auto t = [&](std::initializer_list<V3> l) {
        P q;
        for (V3 v : l)
            q.push_back({x + v.x * s * dir, y + v.y * s, 0});
        return q;
    };
    p.poly(t({{-1.15f, .10f, 0},
              {-.35f, .015f, 0},
              {.1f, -.06f, 0},
              {.42f, -.10f, 0},
              {.72f, -.21f, 0},
              {.93f, -.235f, 0},
              {1.10f, -.20f, 0},
              {.93f, -.185f, 0},
              {.74f, -.15f, 0},
              {.45f, -.02f, 0},
              {.15f, .10f, 0},
              {-.3f, .09f, 0},
              {-1.15f, .14f, 0}}),
           body);
    for (int i = 0; i < 6; ++i) {
        const float f = float(i) / 5;
        p.poly(t({{.22f - f * .32f, -.04f, 0},
                  {-.02f - f * .62f, -.88f + f * .50f, 0},
                  {-.10f - f * .60f, -.80f + f * .50f, 0},
                  {.10f - f * .34f, .02f, 0}}),
               i & 1 ? wing : body);
    }
    for (int i = 0; i < 5; ++i) {
        const float f = float(i) / 4;
        p.poly(t({{.84f, -.23f, 0},
                  {.72f - f * .06f + f * .10f, -.40f - .03f * std::sin(f * 3), 0},
                  {.735f - f * .06f + f * .10f, -.40f - .03f * std::sin(f * 3), 0},
                  {.87f, -.23f, 0}}),
               kWheels);
    }
    p.disc(x + .90f * s * dir, y - .212f * s, s * .042f, kRed);
}
void kanga(Paint& p, float y, float hh, float from, float to) { // a printed border: diamonds between two lines
    p.box(from, y, to - from, hh, kInk);
    const float n = std::round((to - from) / (hh * 1.05f)), st = (to - from) / n;
    for (int i = 0; i < int(n); ++i) {
        const float x = from + (float(i) + .5f) * st, m = y + hh / 2, a = hh * .36f;
        p.poly({{x - a, m, 0}, {x, m - a, 0}, {x + a, m, 0}, {x, m + a, 0}}, i % 3 == 1   ? kFlame
                                                                             : i % 3 == 2 ? kTeal
                                                                                          : kCream);
        p.disc(x, m, a * .30f, kInk);
        p.disc(x + st / 2, y + hh * .18f, hh * .055f, kWheels);
        p.disc(x + st / 2, y + hh * .82f, hh * .055f, kWheels);
    }
}
void side(Paint& p, int row, bool flip) {
    p.window(0, row, 2048, 512);
    const float M = 2048 / 4.4f;
    auto X = [&](float z) {
        const float u = (z + 2.2f) * M;
        return flip ? 2048 - u : u;
    };
    auto Y = [&](float y) { return 512 - y * M; };
    const float d = flip ? -1.f : 1.f;
    // Teal at the nose burning to orange behind the door, along a torn brush edge
    p.box(0, 0, 2048, 512, kFlame);
    P q{{X(-2.3f), -5, 0}};
    for (int i = 0; i <= 40; ++i) {
        const float f = float(i) / 40;
        q.push_back({X(-.36f + .62f * (1 - f) + .16f * (h1(i) - .5f) * (i & 1 ? 1.f : .2f)), f * 520 - 4, 0});
    }
    q.push_back({X(-2.3f), 520, 0});
    P q2 = q;
    for (auto& v : q2)
        if (std::fabs(v.x - X(-2.3f)) > 1)
            v.x += d * 26;
    p.poly(q2, kCream);
    p.poly(q, kTeal);
    P low{{X(-2.3f), Y(.40f), 0},
          {X(-1.0f), Y(.47f), 0},
          {X(-.25f), Y(.30f), 0},
          {X(-.3f), Y(0), 0},
          {X(-2.3f), Y(0), 0}};
    p.poly(low, kDeep);
    // The sun comes up behind the rear wheel
    sun(p, X(1.36f), Y(.45f), M * .53f, M * 1.5f, 26, 3.14159265f, 6.2831853f);
    for (int i = 0; i < 90; ++i) {
        const float z = -2.05f + 1.45f * h1(i * 3 + 1), y = .44f + .36f * h1(i * 3 + 2),
                    r = 3.2f + 4.2f * h1(i * 3 + 3) * smooth(-2.1f, -.8f, z);
        p.disc(X(z), Y(y), r, kCream, .92f);
    } // guinea-fowl spots
    P hill{{X(-.42f), Y(.225f), 0}};
    for (int i = 0; i <= 50; ++i) {
        const float f = float(i) / 50;
        hill.push_back({X(-.42f + 1.45f * f), Y(.33f + .085f * std::sin(f * 5.2f) + .025f * std::sin(f * 14)), 0});
    }
    hill.push_back({X(1.03f), Y(.2f), 0});
    p.poly(hill, kPlum);
    acacia(p, X(-.27f), Y(.345f), M * .17f, kInk);
    acacia(p, X(.70f), Y(.30f), M * .20f, kInk);
    crane(p, X(-.28f), Y(.665f), M * .40f, -d, kCream, kInk);
    crane(p, X(.52f), Y(.76f), M * .18f, -d, kInk, kPlum);
    kanga(p, Y(.262f), .072f * M, 0, 2048);
    const float w = p.text("USIKU", 0, 0, 122, kCream, .22f, 2, false),
                tx = X(-1.02f) - (flip ? 0 : w) + (flip ? 24.f : -14.f);
    (void)tx;
    const float at = flip ? X(.62f) - 40 : X(-.02f);
    for (int k = 9; k > 0; k -= 2)
        p.text("USIKU", at + float(k), Y(.492f) + float(k), 122, kInk, .22f, 2);
    p.text("USIKU", at, Y(.492f), 122, kCream, .22f, 2);
    p.text("07", flip ? X(1.98f) - 40 : X(1.90f), Y(.70f), 64, kInk, .15f, 0);
    p.text("NURU YA NJIANI", flip ? X(-.88f) : X(-1.62f) - 90 + 40, Y(.318f), 26, kWheels, .12f, 3);
}
void top(Paint& p) {
    p.window(0, 1024, 2048, 896);
    const float M = 2048 / 4.4f;
    auto X = [&](float z) { return (z + 2.2f) * M; };
    const float c = 448;
    p.box(0, 0, 2048, 896, kTeal);
    P q{{X(.1f), -5, 0}};
    for (int i = 0; i <= 50; ++i) {
        const float f = float(i) / 50;
        q.push_back(
            {X(-.20f + .9f * std::fabs(f - .5f) + .15f * (h1(i + 60) - .5f) * (i & 1 ? 1.f : .2f)), f * 906 - 5, 0});
    }
    q.push_back({2060, 905, 0});
    q.push_back({2060, -5, 0});
    P e = q;
    for (auto& v : e)
        if (v.x < 2050)
            v.x -= 26;
    p.poly(e, kCream);
    p.poly(q, kFlame);
    // The bonnet: a black panel cut to a point, with the half sun rising towards the driver
    p.poly({{X(-2.0f), c - 210, 0},
            {X(-1.02f), c - 300, 0},
            {X(-.80f), c - 262, 0},
            {X(-.80f), c + 262, 0},
            {X(-1.02f), c + 300, 0},
            {X(-2.0f), c + 210, 0},
            {X(-2.12f), c, 0}},
           kInk);
    sun(p, X(-.90f), c, 118, 420, 21, 1.62f, 4.66f);
    for (int i = 0; i < 70; ++i) {
        const float z = -2.1f + 1.1f * h1(i * 5 + 7), s = h1(i * 5 + 8) < .5f ? -1.f : 1.f,
                    y = c + s * (300 + 120 * h1(i * 5 + 9));
        p.disc(X(z), y, 3 + 5 * h1(i * 5 + 10), kCream, .9f);
    }
    for (float s : {-1.f, 1.f}) {
        p.poly(
            {{X(-.1f), c + s * 60, 0}, {X(1.1f), c + s * 60, 0}, {X(1.1f), c + s * 118, 0}, {X(-.1f), c + s * 118, 0}},
            kInk);
        p.poly({{X(-.1f), c + s * 128, 0},
                {X(1.1f), c + s * 128, 0},
                {X(1.1f), c + s * 140, 0},
                {X(-.1f), c + s * 140, 0}},
               kCream);
    }
    crane(p, X(.50f), c + 14, 100, -1, kCream, kWheels);
}
void signs(Paint& p) {
    const char* word[8] = {"DUKA", "CHAI", "HOTELI", "TYRES", "KINYOZI", "NYAMA", "SPARES", "MAZIWA"};
    const Col bg[8] = {kRed, kTeal, kWheels, kInk, kFlame, kCream, kDeep, kPlum};
    for (int i = 0; i < 8; ++i) {
        p.window(i * 256, 1920, 256, 128);
        p.box(0, 0, 256, 128, bg[i]);
        const bool dark = i == 2 || i == 5;
        const Col c = dark ? kInk : kCream;
        p.box(8, 8, 240, 4, c);
        p.box(8, 116, 240, 4, c);
        float size = 66;
        float w = p.text(word[i], 0, 0, size, c, 0, 1, false);
        if (w > 224) {
            size *= 224 / w;
            w = p.text(word[i], 0, 0, size, c, 0, 1, false);
        }
        p.text(word[i], 128 - w / 2, 64 + size * .345f, size, c, 0, 1);
    }
}
} // namespace
std::vector<unsigned char> paintArt(const char* font) {
    Paint p(kArt, kArt, font);
    side(p, 0, false);
    side(p, 512, true);
    top(p);
    signs(p);
    return p.px;
}
