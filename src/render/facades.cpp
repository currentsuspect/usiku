#include "render/facades.hpp"

#include "render/paint.hpp"
namespace {
using namespace face;
constexpr Col kInk{.030f, .026f, .040f}, kCream{.86f, .76f, .56f}, kGlass{.022f, .030f, .048f},
    kFrame{.09f, .085f, .09f}, kWall{.46f, .42f, .37f};
constexpr float S = kSize, C = S / 4; // one bay, one floor
Col times(Col c, float f) {
    return {c.r * f, c.g * f, c.b * f};
}
struct Dice {
    uint32_t s;
    float operator()() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(s & 0xffffff) / 16777216.f;
    }
};
void fill(Paint& p, Col c) {
    p.box(0, 0, S, S, c);
    p.shine(0, 0, S, S, 0);
}
/// Rain streaks, patches and grain, so no wall is a flat colour.
void weather(Paint& p, Dice& r, float strength) {
    for (int i = 0; i < 90; ++i) {
        const float x = r() * S, y = r() * S, w = 1 + 5 * r(), h = 20 + 120 * r();
        p.poly({{x, y, 0}, {x + w, y, 0}, {x + w * .6f, y + h, 0}, {x + w * .3f, y + h, 0}}, kInk,
               .10f * strength * r());
    }
    for (int i = 0; i < 40; ++i)
        p.box(r() * S, r() * S, 10 + 60 * r(), 8 + 40 * r(), r() < .5f ? kInk : kCream, .05f * strength);
}
void pane(Paint& p, float x, float y, float w, float h, int across, int down, Col frame) {
    p.box(x - 3, y - 3, w + 6, h + 6, frame);
    p.box(x, y, w, h, kGlass);
    p.poly({{x, y + h * .7f, 0}, {x + w * .7f, y, 0}, {x + w, y, 0}, {x, y + h, 0}}, {.05f, .06f, .09f}, .5f);
    p.shine(x, y, w, h, 1);
    for (int i = 1; i < across; ++i) {
        const float u = x + w * float(i) / float(across);
        p.box(u - 1.5f, y, 3, h, frame);
        p.shine(u - 1, y, 3, h, 0);
    }
    for (int i = 1; i < down; ++i) {
        const float v = y + h * float(i) / float(down);
        p.box(x, v - 1.5f, w, 3, frame);
        p.shine(x, v - 1, w, 3, 0);
    }
}
void concrete(Paint& p, Dice& r) {
    fill(p, kWall);
    weather(p, r, 1);
    for (int j = 0; j < 4; ++j) {
        const float y = float(j) * C;
        p.box(0, y, S, 9, times(kWall, 1.25f));
        p.box(0, y + 9, S, 4, times(kWall, .45f));
        for (int i = 0; i < 4; ++i) {
            const float x = float(i) * C;
            p.box(x, y, 7, C, times(kWall, .8f));
            pane(p, x + 24, y + 34, 80, 58, 3, 1, kFrame);
            p.box(x + 20, y + 95, 88, 5, times(kWall, 1.3f));
            if (r() < .45f) { // a cooler under the window, with its stain
                p.box(x + 62, y + 102, 34, 20, times(kWall, 1.1f));
                p.disc(x + 74, y + 112, 7, kFrame);
                p.box(x + 70, y + 122, 5, 6, kInk, .4f);
            }
        }
    }
}
void balconies(Paint& p, Dice& r) {
    fill(p, times(kWall, .55f));
    weather(p, r, .6f);
    const Col cloth[] = {
        {.62f, .10f, .06f}, {.06f, .32f, .36f}, {.70f, .44f, .06f}, {.62f, .56f, .46f}, {.26f, .08f, .30f}};
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i) {
            const float x = float(i) * C, y = float(j) * C;
            p.box(x, y, C, 8, times(kWall, 1.35f));
            p.box(x, y + 8, C, 14, times(kWall, .22f)); // shadow of the slab above
            pane(p, x + 14, y + 26, 42, 86, 1, 1, kFrame);
            pane(p, x + 72, y + 34, 42, 46, 2, 1, kFrame);
            if (r() < .55f) // washing on the line
                for (int k = 0; k < 4; ++k) {
                    const float h = 18 + 18 * r();
                    p.box(x + 18 + 25 * float(k), y + 58, 19, h, cloth[size_t(r() * 4.99f)]);
                    p.shine(x + 18 + 25 * float(k), y + 58, 19, h, 0);
                }
            p.box(x, y + 80, C, 5, kFrame);
            p.shine(x, y + 80, C, 5, 0);
            for (int k = 0; k < 12; ++k) {
                p.box(x + 4 + 10.6f * float(k), y + 84, 3, 44, kFrame);
                p.shine(x + 4 + 10.6f * float(k), y + 84, 3, 44, 0);
            }
            p.box(x, y, 8, C, times(kWall, 1.05f));
        }
}
void curtain(Paint& p, Dice& r) {
    fill(p, kFrame);
    for (int j = 0; j < 8; ++j)
        for (int i = 0; i < 8; ++i) {
            const float x = float(i) * C / 2 + 2, y = float(j) * C / 2 + 2, w = C / 2 - 4,
                        h = (j & 1) ? C / 2 - 4 : C / 2 - 4;
            const float t = .6f + .8f * r();
            p.box(x, y, w, h, {.020f * t, .040f * t, .058f * t});
            p.poly({{x, y + h, 0}, {x + w, y, 0}, {x + w, y + h * .4f, 0}, {x + w * .5f, y + h, 0}}, {.06f, .09f, .13f},
                   .35f);
            if (!(j & 1))
                p.shine(x, y, w, h, 1);
        }
}
void ribbon(Paint& p, Dice& r) {
    fill(p, times(kWall, 1.15f));
    weather(p, r, .7f);
    for (int j = 0; j < 4; ++j) {
        const float y = float(j) * C;
        pane(p, -4, y + 40, S + 8, 56, 16, 1, kFrame);
        p.box(0, y + 30, S, 6, times(kWall, .4f));
        p.box(0, y + 99, S, 5, times(kWall, 1.5f));
    }
}
void arch(Paint& p, float x, float y, float w, float h, Col c, float glow) {
    P q{{x, y + h, 0}, {x, y + w * .6f, 0}};
    for (int k = 0; k <= 10; ++k) { // a pointed arch
        const float t = float(k) / 10, u = std::fabs(t - .5f) * 2;
        q.push_back({x + w * t, y + w * .6f * std::pow(u, 1.7f), 0});
    }
    q.push_back({x + w, y + h, 0});
    p.poly(q, c);
    p.shine(x + 2, y + w * .3f, w - 4, h - w * .3f, glow);
}
void coral(Paint& p, Dice& r) {
    const Col lime{.66f, .60f, .49f};
    fill(p, lime);
    weather(p, r, 1.5f);
    for (int i = 0; i < 26; ++i) { // where the lime has fallen, coral stone shows
        const float x = r() * S, y = r() * S;
        P q;
        for (int k = 0; k < 9; ++k)
            q.push_back(
                {x + (12 + 20 * r()) * std::cos(.7f * float(k)), y + (8 + 14 * r()) * std::sin(.7f * float(k)), 0});
        p.poly(q, {.42f, .33f, .24f}, .55f);
    }
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i) {
            const float x = float(i) * C, y = float(j) * C;
            const Col wood = (i + j) & 1 ? Col{.16f, .075f, .035f} : Col{.045f, .16f, .17f};
            p.box(x + 30, y + 14, 68, 100, times(lime, 1.3f));
            arch(p, x + 36, y + 20, 56, 90, times(wood, .5f), 1);
            for (int k = 0; k < 2; ++k) { // shutters standing open
                const float sx = x + (k ? 92.f : 14.f);
                p.box(sx, y + 42, 22, 68, wood);
                for (int l = 0; l < 8; ++l)
                    p.box(sx + 3, y + 47 + 8 * float(l), 16, 3, times(wood, .45f));
            }
            p.box(x + 62, y + 34, 4, 76, times(wood, .8f));
            p.shine(x + 62, y + 34, 4, 76, 0);
            p.box(x + 26, y + 111, 76, 6, times(wood, .9f)); // the little balcony
        }
}
void shutters(Paint& p, Dice& r) {
    fill(p, times(kWall, 1.05f));
    weather(p, r, 1.2f);
    for (int j = 0; j < 4; ++j) {
        const float y = float(j) * C;
        p.box(0, y, S, 5, times(kWall, .6f));
        for (int i = 0; i < 8; ++i) {
            const float x = float(i) * C / 2 + 14;
            const bool shut = r() < .3f;
            pane(p, x, y + 28, 36, 66, 1, 2, times(kWall, 1.5f));
            if (shut) {
                p.box(x, y + 28, 36, 66, {.05f, .13f, .11f});
                p.shine(x, y + 28, 36, 66, 0);
                for (int l = 0; l < 12; ++l)
                    p.box(x + 2, y + 31 + 5.3f * float(l), 32, 2, {.02f, .06f, .05f});
            }
        }
    }
}
/// Street level: four shop fronts across, the whole layer is one storey of 4 m.
void shops(Paint& p, Dice& r, bool open) {
    fill(p, times(kWall, .5f));
    const Col paint[] = {{.50f, .07f, .05f}, {.04f, .28f, .30f}, {.60f, .36f, .05f}, {.12f, .13f, .34f}};
    const char* names[] = {"M-DUKA", "KINYOZI", "SIMU", "CHAKULA", "VIATU", "DAWA", "MITUMBA", "BIASHARA"};
    for (int i = 0; i < 4; ++i) {
        const float x = float(i) * C;
        const Col c = paint[size_t(i + (open ? 1 : 0)) % 4];
        p.box(x, 0, C, S, c);
        p.box(x, 0, C, 110, times(c, .6f));
        const std::string t = names[i + (open ? 4 : 0)];
        const float w = p.text(t, 0, 0, 30, kCream, 0, 0, false);
        p.text(t, x + C / 2 - w * std::min(1.f, 112 / w) / 2, 70, 30 * std::min(1.f, 112 / w), kCream, 0);
        p.shine(x, 0, C, 110, .45f);
        if (open) {
            p.box(x + 8, 124, C - 16, 380, {.75f, .50f, .24f});
            p.shine(x + 8, 124, C - 16, 380, 1);
            for (int s = 0; s < 6; ++s) { // shelves full of things
                const float y = 176 + 56 * float(s);
                for (float u = x + 12; u < x + C - 20;) {
                    const float gw = 6 + 12 * r(), gh = 14 + 26 * r();
                    p.box(u, y - gh, gw, gh, times(paint[size_t(r() * 3.99f)], 1.3f), .9f);
                    u += gw + 2;
                }
                p.box(x + 8, y, C - 16, 5, times(kInk, 2));
            }
            p.box(x + 8, 430, C - 16, 74, times(c, .7f)); // the counter
            p.shine(x + 8, 430, C - 16, 74, .2f);
        } else {
            const Col steel{.20f, .19f, .19f};
            p.box(x + 8, 124, C - 16, 380, steel);
            for (int l = 0; l < 24; ++l)
                p.box(x + 8, 126 + 15.6f * float(l), C - 16, 5, times(steel, .55f));
            // a tag sprayed across it
            const Col spray = paint[size_t(i * 3 + 1) % 4];
            const char* tag[] = {"NURU", "254", "JIJI", "SAFI"};
            p.text(tag[i], x + 16, 360, 44, kInk, .25f);
            p.text(tag[i], x + 13, 356, 44, times(spray, 2.2f), .25f);
        }
        p.box(x, 0, 6, S, times(kWall, .3f));
    }
}
void deco(Paint& p, Dice& r) {
    const Col cream{.68f, .58f, .42f};
    fill(p, cream);
    weather(p, r, .9f);
    for (int i = 0; i < 4; ++i) {
        const float x = float(i) * C;
        for (int k = 0; k < 3; ++k)
            p.box(x + 4 + 7 * float(k), 0, 3, S, times(cream, .6f));
        for (int j = 0; j < 4; ++j) {
            const float y = float(j) * C;
            pane(p, x + 40, y + 26, 74, 74, 3, 3, {.10f, .19f, .18f});
            p.box(x + 34, y + 12, 86, 7, {.05f, .27f, .27f});
            p.box(x + 34, y + 104, 86, 4, times(cream, .45f));
        }
    }
}
void kanga(Paint& p, Dice&) { // a printed cloth as a whole wall
    const Col a{.52f, .055f, .045f}, b{.82f, .60f, .22f}, c{.03f, .035f, .06f};
    fill(p, a);
    for (int j = 0; j < 8; ++j)
        for (int i = 0; i < 8; ++i) {
            const float x = (float(i) + (j & 1 ? .5f : 0)) * S / 8, y = (float(j) + .5f) * S / 8;
            P q;
            for (int k = 0; k < 24; ++k) {
                const float t = 6.2831853f * float(k) / 24, rr = 17 + 9 * std::cos(6 * t);
                q.push_back({x + rr * std::cos(t), y + rr * std::sin(t), 0});
            }
            p.poly(q, (i + j) & 1 ? b : c);
            p.disc(x, y, 6, (i + j) & 1 ? c : b);
        }
}
void iron(Paint& p, Dice& r) {
    const Col tin{.30f, .24f, .20f};
    fill(p, tin);
    for (int i = 0; i < 64; ++i)
        p.box(float(i) * 8, 0, 4, S, times(tin, .62f));
    for (int j = 0; j < 4; ++j)
        p.box(0, float(j) * C, S, 3, times(tin, .4f));
    for (int i = 0; i < 40; ++i)
        p.box(r() * S, r() * S, 14 + 70 * r(), 20 + 80 * r(), {.32f, .13f, .05f}, .30f * r());
}
void louvres(Paint& p, Dice& r) {
    fill(p, times(kWall, 1.2f));
    weather(p, r, .8f);
    for (int j = 0; j < 8; ++j)
        for (int i = 0; i < 8; ++i) { // an egg crate that keeps the sun off
            const float x = float(i) * 64, y = float(j) * 64;
            p.box(x + 8, y + 8, 52, 52, times(kWall, .28f));
            p.poly({{x + 8, y + 8, 0}, {x + 60, y + 8, 0}, {x + 44, y + 24, 0}, {x + 24, y + 24, 0}},
                   times(kWall, .16f));
            p.box(x + 24, y + 24, 26, 30, kGlass);
            p.shine(x + 24, y + 24, 26, 30, 1);
        }
}
void roof(Paint& p, Dice& r) {
    fill(p, {.13f, .12f, .12f});
    weather(p, r, 1.4f);
    for (int k = 0; k < 9; ++k)
        p.box(0, float(k) * 60, S, 2, {.05f, .05f, .055f});
}
void pavers(Paint& p, Dice& r) {
    fill(p, {.16f, .14f, .13f});
    for (int j = 0; j < 16; ++j)
        for (int i = 0; i < 16; ++i) {
            const float t = .8f + .5f * r(), x = float(i) * 32 + (j & 1 ? 16.f : 0.f), y = float(j) * 32;
            const Col c = r() < .16f ? Col{.27f, .13f, .08f} : Col{.21f, .19f, .175f};
            p.box(x + 1.5f, y + 1.5f, 29, 29, times(c, t));
            if (x > S - 32)
                p.box(x + 1.5f - S, y + 1.5f, 29, 29, times(c, t));
        }
}
void thatch(Paint& p, Dice& r) {
    fill(p, {.17f, .115f, .06f});
    for (int i = 0; i < 2600; ++i) {
        const float x = r() * S, y = r() * S, t = .5f + 1.1f * r();
        p.box(x, y, 2.5f, 26 + 30 * r(), times({.21f, .145f, .075f}, t), .7f);
    }
    for (int j = 0; j < 8; ++j)
        p.box(0, float(j) * 64, S, 6, kInk, .45f);
}
void rubble(Paint& p, Dice& r) {
    fill(p, {.20f, .17f, .13f});
    for (int j = 0; j < 14; ++j)
        for (int i = 0; i < 10; ++i) {
            const float x = (float(i) + .5f + .35f * (r() - .5f) + (j & 1 ? .5f : 0)) * 51.2f,
                        y = (float(j) + .5f) * 36.6f, t = .7f + .6f * r();
            P q;
            for (int k = 0; k < 8; ++k)
                q.push_back({x + (21 + 5 * r()) * std::cos(.785f * float(k)),
                             y + (15 + 4 * r()) * std::sin(.785f * float(k)), 0});
            p.poly(q, times({.46f, .39f, .29f}, t));
        }
}
/// Glass tubes bent into letters, on a dark board: a soft halo, the coloured tube, a white-hot middle.
void neonBoard(Paint& p, float x, float y, float w, float h, Col c) {
    p.box(x, y, w, h, times(c, .06f));
    p.shine(x, y, w, h, .5f);
    p.box(x + 5, y + 5, w - 10, 3, c);
    p.box(x + 5, y + h - 8, w - 10, 3, c);
    p.box(x + 5, y + 5, 3, h - 10, c);
    p.box(x + w - 8, y + 5, 3, h - 10, c);
}
void neonTall(Paint& p) { // eight upright signs, 64 by 512, read from the top down
    const char* word[] = {"HOTELI", "BAA", "NYAMA", "MUZIKI", "KAHAWA", "DISKO", "SAMAKI", "USIKU"};
    const Col tube[] = {{1, .16f, .30f}, {.10f, .85f, 1}, {1, .42f, .06f}, {.75f, .22f, 1},
                        {1, .72f, .16f}, {.16f, 1, .55f}, {.20f, .55f, 1}, {1, .20f, .10f}};
    for (int i = 0; i < 8; ++i) {
        const float x = float(i) * 64;
        neonBoard(p, x + 2, 2, 60, 508, tube[i]);
        const std::string t = word[i];
        const float step = std::min(82.f, 440.f / float(t.size())), size = std::min(56.f, step * .82f),
                    y0 = 256 - step * float(t.size()) / 2;
        for (size_t k = 0; k < t.size(); ++k) {
            const std::string ch(1, t[k]);
            const float w = p.text(ch, 0, 0, size, tube[i], 0, 0, false), cx = x + 32 - w / 2,
                        cy = y0 + step * (float(k) + .84f);
            p.text(ch, cx, cy, size, tube[i], 0);
            p.shine(x + 8, y0 + step * float(k), 48, step, 1);
        }
    }
}
void neonWide(Paint& p) { // eight boards, 256 by 128
    const char* word[] = {"KARIBU", "24 SAA", "CHIPSI", "MATATU FM", "GARI SAFI", "LALA SALAMA", "KUKU", "JIJI USIKU"};
    const Col tube[] = {{1, .30f, .08f}, {.12f, .9f, .85f}, {1, .75f, .12f}, {.9f, .18f, .75f},
                        {.25f, .6f, 1},  {.65f, .35f, 1},   {1, .2f, .12f},  {.2f, 1, .5f}};
    for (int i = 0; i < 8; ++i) {
        const float x = float(i & 1) * 256, y = float(i / 2) * 128;
        neonBoard(p, x + 2, y + 2, 252, 124, tube[i]);
        float size = 72, w = p.text(word[i], 0, 0, size, tube[i], 0, 1, false);
        size *= std::min(1.f, 222 / w);
        w = p.text(word[i], 0, 0, size, tube[i], 0, 1, false);
        p.text(word[i], x + 128 - w / 2, y + 64 + size * .345f, size, tube[i], 0, 1);
        p.shine(x + 10, y + 22, 236, 84, 1);
    }
}
void murals(Paint& p) { // one great face looking over the city, sun behind
    fill(p, {.035f, .20f, .22f});
    for (int i = 0; i < 28; ++i) {
        const float a = 6.2831853f * float(i) / 28;
        p.poly({{256, 230, 0},
                {256 + 420 * std::cos(a), 230 + 420 * std::sin(a), 0},
                {256 + 420 * std::cos(a + .11f), 230 + 420 * std::sin(a + .11f), 0}},
               i & 1 ? Col{.75f, .30f, .05f} : Col{.62f, .10f, .05f});
    }
    p.disc(256, 220, 158, {.85f, .55f, .13f});
    const Col skin{.13f, .058f, .032f}, light{.34f, .15f, .07f};
    p.poly({{176, 512, 0}, {206, 380, 0}, {306, 380, 0}, {336, 512, 0}}, times(skin, .8f)); // neck
    P head;
    for (int k = 0; k < 40; ++k) {
        const float a = 6.2831853f * float(k) / 40, down = std::sin(a);
        head.push_back({256 + (88 - 26 * std::max(0.f, down)) * std::cos(a), 268 + 122 * down, 0});
    }
    p.poly(head, skin);
    P lit;
    for (int k = 0; k < 40; ++k) {
        const float a = 6.2831853f * float(k) / 40, down = std::sin(a);
        lit.push_back({238 + (54 - 18 * std::max(0.f, down)) * std::cos(a), 268 + 102 * down, 0});
    }
    p.poly(lit, light, .55f);
    for (int k = 0; k < 9; ++k) { // a wrapped scarf, fold over fold
        const float t = float(k) / 8;
        p.poly({{150 + 12 * t, 214 - 118 * t, 0},
                {256, 172 - 130 * t, 0},
                {362 - 12 * t, 214 - 118 * t, 0},
                {356 - 12 * t, 184 - 118 * t, 0},
                {256, 134 - 126 * t, 0},
                {156 + 12 * t, 184 - 118 * t, 0}},
               k % 3 == 0   ? Col{.70f, .09f, .06f}
               : k % 3 == 1 ? Col{.80f, .50f, .08f}
                            : Col{.04f, .32f, .33f});
    }
    for (float s : {-1.f, 1.f}) {
        const float x = 256 + 38 * s;
        p.poly({{x - 26, 262, 0}, {x, 248, 0}, {x + 26, 262, 0}, {x, 273, 0}}, {.80f, .74f, .62f});
        p.disc(x + 2, 260, 10, {.02f, .012f, .010f});
        p.disc(x + 5, 257, 3, {1, 1, 1});
        p.poly({{x - 32, 238, 0}, {x, 226, 0}, {x + 32, 236, 0}, {x, 234, 0}}, {.02f, .012f, .010f});
        p.disc(256 + 92 * s, 312, 15, {.85f, .58f, .12f});
        p.disc(256 + 92 * s, 312, 7, kInk);
    }
    p.poly({{247, 262, 0}, {240, 308, 0}, {256, 318, 0}, {274, 308, 0}, {262, 262, 0}}, light, .7f);
    p.poly({{222, 342, 0}, {244, 332, 0}, {256, 337, 0}, {268, 332, 0}, {290, 342, 0}, {256, 362, 0}},
           {.42f, .055f, .06f});
    for (int k = 0; k < 9; ++k)
        p.disc(192 + 16 * float(k), 420 + 14 * std::sin(float(k) * .39f), 8,
               k & 1 ? Col{.85f, .55f, .10f} : Col{.65f, .08f, .06f});
    p.shine(0, 0, S, S, .12f);
}
void posters(Paint& p) { // two lit hoardings, 512 by 256
    fill(p, kInk);
    p.box(0, 0, S, 254, {.80f, .20f, .05f});
    p.disc(400, 130, 96, {.92f, .60f, .12f});
    for (int i = 0; i < 6; ++i)
        p.poly({{float(i) * 100 - 80, 254, 0},
                {float(i) * 100, 150 + 30 * float(i & 1), 0},
                {float(i) * 100 + 90, 254, 0}},
               {.10f + .03f * float(i), .035f, .06f});
    p.text("SODA YA", 26, 86, 54, kCream, 0);
    p.text("TANGAWIZI", 26, 148, 54, kCream, 0);
    p.text("Moto. Baridi. Yote.", 28, 188, 24, kCream, 0);
    p.box(0, 256, S, 256, {.03f, .16f, .20f});
    for (int i = 0; i < 9; ++i)
        p.box(0, 262 + 28 * float(i), S, 8, {.05f, .30f, .33f}, .5f);
    p.text("MATATU FM", 26, 356, 78, {.95f, .70f, .16f}, .12f);
    p.text("98.7", 318, 470, 76, kCream, .12f);
    p.text("Sauti ya usiku", 30, 420, 34, kCream, 0);
    p.shine(0, 0, S, S, .75f);
}
/// Four bays of wall with nobody's shop in it. The lowest four metres are where people get at it: 40 pixels a metre.
void plaster(Paint& p, Dice& r, bool sprayed) {
    const Col wall{.44f, .39f, .33f};
    fill(p, wall);
    weather(p, r, 1.5f);
    for (int k = 0; k < 14; ++k) { // the render has come off, and there are blocks underneath
        const float x = r() * S, y = 40 + r() * 420, w = 18 + 50 * r(), h = 12 + 34 * r();
        P q;
        for (int i = 0; i < 9; ++i) {
            const float a = .698f * float(i), n = .7f + .5f * r();
            q.push_back({x + w * n * std::cos(a), y + h * n * std::sin(a), 0});
        }
        p.poly(q, times(wall, .62f), .8f);
        for (float line = std::floor((y - h * .6f) / 9) * 9; line < y + h * .6f; line += 9)
            p.box(x - w * .6f, line, w * 1.2f, 1.2f, times(wall, .4f), .5f);
    }
    for (float x : {118.f, 372.f}) { // down pipes
        p.box(x, 0, 6, S, times(wall, .45f));
        p.box(x + 1, 0, 2, S, times(wall, .75f));
        for (int j = 0; j < 5; ++j)
            p.box(x - 3, 30 + 100 * float(j), 12, 4, times(wall, .3f));
    }
    p.box(0, 452, S, 60, {.055f, .15f, .16f}, .85f); // a painted foot, scuffed by everything that leans on it
    for (int k = 0; k < 70; ++k)
        p.box(r() * S, 446 + 62 * r(), 4 + 30 * r(), 2 + 7 * r(), r() < .5f ? times(wall, .8f) : kInk, .35f);
    auto poster = [&](float x, float y, float w, float h, Col c, const char* a, const char* b, Col ink) {
        p.box(x + 2, y + 3, w, h, kInk, .4f);
        p.box(x, y, w, h, c);
        const float s = std::min(h * .34f, w * .30f);
        p.text(a, x + 4, y + h * .42f, s, ink, 0);
        p.text(b, x + 4, y + h * .82f, s * .62f, ink, 0);
        p.poly({{x + w, y, 0}, {x + w - 9 * r(), y, 0}, {x + w, y + 12 * r(), 0}}, times(wall, .7f)); // a corner lifts
    };
    if (!sprayed) {
        poster(22, 366, 40, 54, {.80f, .66f, .20f}, "MOTO", "Ijumaa", kInk);
        poster(64, 371, 40, 54, {.80f, .66f, .20f}, "MOTO", "Ijumaa", kInk);
        poster(262, 368, 58, 44, {.62f, .09f, .06f}, "NGOMA", "Usiku kucha", kCream);
        p.text("USIBANDIKE", 400, 440, 17, {.40f, .05f, .04f}, 0); // stick no bills, says the one wall that has them
        return;
    }
    // Each as wide as a bay, so that a panel of fence can borrow one
    const char* tag[] = {"NDOTO", "JIJI", "SAUTI", "USIKU"};
    const Col spray[] = {{.95f, .30f, .08f}, {.10f, .72f, .70f}, {.92f, .62f, .10f}, {.78f, .16f, .42f}};
    for (int i = 0; i < 4; ++i) {
        const float x = float(i) * C + 7;
        float size = 46;
        const float w = p.text(tag[i], 0, 0, size, kInk, 0, .25f, false);
        size *= std::min(1.35f, 112 / w);
        for (int k = 5; k >= 1; --k)
            p.text(tag[i], x + float(k), 484 + float(k), size, times(spray[i], .22f), .25f);
        p.text(tag[i], x - 1.5f, 483, size, kCream, .25f);
        p.text(tag[i], x, 484, size, spray[i], .25f);
        for (int k = 0; k < 4; ++k) // where the can was held too long
            p.box(x + 10 + 100 * r(), 478, 1.8f, 8 + 18 * r(), spray[i], .8f);
    }
    // One face among the words, looking along the street
    p.disc(322, 392, 40, {.92f, .62f, .10f});
    p.disc(322, 396, 27, {.10f, .045f, .025f});
    p.poly({{293, 388, 0}, {300, 362, 0}, {322, 352, 0}, {344, 362, 0}, {351, 388, 0}, {322, 380, 0}},
           {.10f, .50f, .50f});
    for (float side : {-10.f, 10.f})
        p.disc(322 + side, 394, 3.4f, kCream);
    p.poly({{312, 410, 0}, {322, 407, 0}, {332, 410, 0}, {322, 415, 0}}, {.70f, .12f, .10f});
    poster(150, 372, 44, 52, {.72f, .68f, .58f}, "FUNDI", "wa radio", kInk);
    poster(420, 376, 44, 50, {.06f, .30f, .32f}, "MBIO", "za usiku", kCream);
}
void hers(Paint& p, Dice& r) { // four boards, one under the other, painted by hand and not all on the same day
    const Col ground{.045f, .16f, .17f}, yellow{.86f, .55f, .08f}, red{.55f, .07f, .04f};
    fill(p, ground);
    auto board = [&](const char* t, float y, float h, float size, Col c, Col under, float wide) {
        const float w = p.text(t, 0, 0, size, c, .06f, 2, false), s = size * std::min(1.f, wide / w),
                    x = (S - p.text(t, 0, 0, s, c, .06f, 2, false)) / 2, at = y + h * .5f + s * .36f;
        for (int k = 6; k > 0; --k)
            p.text(t, x + float(k), at + float(k), s, under, .06f, 2);
        p.text(t, x, at, s, c, .06f, 2);
    };
    board("MAMA", 0, 150, 176, yellow, red, 400);
    for (float side : {34.f, 478.f}) { // a wheel at each end of her name
        p.disc(side, 76, 27, kInk);
        p.disc(side, 76, 17, kCream);
        p.disc(side, 76, 6, red);
    }
    board("WANJIRU", 150, 150, 190, yellow, red, 490);
    p.box(0, 300, S, 90, red);
    board("GARI LIKILALA, LETE HAPA", 300, 90, 64, kCream, kInk, 480);
    p.box(0, 390, S, 122, kCream);
    board("CHAI IPO", 390, 122, 92, red, times(kCream, .6f), 330);
    weather(p, r, .9f);
    p.shine(0, 0, S, S, 0);
}
} // namespace
std::vector<unsigned char> paintFacades(const char* font) {
    Paint p(kSize, kSize * Count, font);
    for (int i = 0; i < Count; ++i) {
        p.window(0, i * kSize, kSize, kSize);
        Dice r{uint32_t(9001 + i * 77)};
        switch (Layer(i)) {
        case Concrete:
            concrete(p, r);
            break;
        case Balconies:
            balconies(p, r);
            break;
        case Curtain:
            curtain(p, r);
            break;
        case Ribbon:
            ribbon(p, r);
            break;
        case Coral:
            coral(p, r);
            break;
        case Shutters:
            shutters(p, r);
            break;
        case ShopsRolled:
            shops(p, r, false);
            break;
        case ShopsOpen:
            shops(p, r, true);
            break;
        case Deco:
            deco(p, r);
            break;
        case Kanga:
            kanga(p, r);
            break;
        case Iron:
            iron(p, r);
            break;
        case Louvres:
            louvres(p, r);
            break;
        case Roof:
            roof(p, r);
            break;
        case Pavers:
            pavers(p, r);
            break;
        case Thatch:
            thatch(p, r);
            break;
        case Rubble:
            rubble(p, r);
            break;
        case NeonTall:
            neonTall(p);
            break;
        case NeonWide:
            neonWide(p);
            break;
        case Murals:
            murals(p);
            break;
        case Posters:
            posters(p);
            break;
        case Plaster:
            plaster(p, r, false);
            break;
        case Sprayed:
            plaster(p, r, true);
            break;
        case Hers:
            hers(p, r);
            break;
        case Count:
            break;
        }
    }
    return std::move(p.px);
}
