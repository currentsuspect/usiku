#include "app/icons.hpp"
Icon iconOf(Kind k) {
    return k == Kind::Duel ? Icon::Duel : k == Kind::Drift ? Icon::Slide : k == Kind::Clock ? Icon::Clock : Icon::Race;
}
void icon(Hud& h, Icon which, float x, float y, float size, const Ink& c) {
    const float s = size / 20; // drawn on a grid of 20, y down, 0,0 in the middle
    auto at = [&](float a, float b) { return V3{x + a * s, y + b * s, 0}; };
    auto box = [&](float a, float b, float w, float t, float lean = 0) {
        h.quad(at(a + lean, b), at(a + w + lean, b), at(a + w, b + t), at(a, b + t), c);
    };
    auto four = [&](V3 a, V3 b, V3 d, V3 e) { h.quad(at(a.x, a.y), at(b.x, b.y), at(d.x, d.y), at(e.x, e.y), c); };
    auto line = [&](float a, float b, float d, float e, float w = 1.1f) { h.line(at(a, b), at(d, e), w * s, c); };
    auto ring = [&](float a, float b, float r, float w, float from = 0, float to = 6.2831853f) {
        constexpr int N = 20;
        for (int i = 0; i < N; ++i) {
            const float p = mix(from, to, float(i) / N), q = mix(from, to, float(i + 1) / N);
            line(a + std::cos(p) * r, b + std::sin(p) * r, a + std::cos(q) * r, b + std::sin(q) * r, w);
        }
    };
    switch (which) {
    case Icon::Race: // a flag, half its squares filled
        line(-7, -9, -7, 9);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 3; ++j)
                if ((i + j) % 2 == 0)
                    box(-6 + float(i) * 3.4f, -8.5f + float(j) * 3.4f, 3.4f, 3.4f);
        break;
    case Icon::Duel: // two blades of light side by side
        box(-7.5f, -8, 5, 16, 3.5f);
        box(.5f, -8, 5, 16, 3.5f);
        break;
    case Icon::Slide: // tyre marks through a bend
        ring(8, 8, 15, 1.2f, 3.2f, 4.6f);
        ring(8, 8, 9.5f, 1.2f, 3.2f, 4.6f);
        break;
    case Icon::Clock:
        ring(0, 1, 7.6f, 1.1f);
        line(0, 1, 0, -3.8f);
        line(0, 1, 3, 2.8f);
        box(-2, -10, 4, 2);
        break;
    case Icon::Garage:
        four({0, -9}, {9.5f, -2}, {-9.5f, -2}, {-9.5f, -2});
        box(-8, -1, 2.4f, 9.5f);
        box(5.6f, -1, 2.4f, 9.5f);
        for (int i = 0; i < 3; ++i)
            box(-4.4f, .4f + float(i) * 3, 8.8f, 1.7f);
        break;
    case Icon::Spot:
        ring(0, -2.5f, 5, 1.5f);
        four({-5.4f, 1.2f}, {5.4f, 1.2f}, {0, 9.5f}, {0, 9.5f});
        break;
    case Icon::Fuel:
        box(-7, -8, 8.5f, 16.5f);
        line(3.5f, -4, 6.6f, -1.6f);
        line(6.6f, -1.6f, 6.6f, 5);
        line(6.6f, 5, 3, 5);
        break;
    case Icon::Job: // a parcel, tied
        four({-8, -5}, {-.8f, -2.4f}, {-.8f, 8.6f}, {-8, 5.4f});
        four({8, -5}, {.8f, -2.4f}, {.8f, 8.6f}, {8, 5.4f});
        four({0, -9.4f}, {7.6f, -6.6f}, {0, -3.8f}, {-7.6f, -6.6f});
        break;
    case Icon::Tape:
        line(-8.6f, -5.6f, 8.6f, -5.6f, 1.6f);
        line(-8.6f, 5.6f, 8.6f, 5.6f, 1.6f);
        line(-8.6f, -5.6f, -8.6f, 5.6f, 1.6f);
        line(8.6f, -5.6f, 8.6f, 5.6f, 1.6f);
        h.disc(at(-3.6f, 0), 2.3f * s, c);
        h.disc(at(3.6f, 0), 2.3f * s, c);
        line(-3.6f, 2.2f, 3.6f, 2.2f, 1.1f);
        break;
    case Icon::Find: // a cut stone
        four({-4.6f, -7}, {4.6f, -7}, {8.6f, -2.4f}, {-8.6f, -2.4f});
        four({-8, -1}, {8, -1}, {0, 8.6f}, {0, 8.6f});
        break;
    case Icon::Goal:
        ring(0, 0, 8, 1.2f);
        h.disc(at(0, 0), 3.4f * s, c);
        break;
    case Icon::Left:
    case Icon::Right: {
        const float m = which == Icon::Left ? -1.f : 1.f;
        line(-4.5f * m, 9, -4.5f * m, -.5f, 1.7f);
        line(-4.5f * m, -.5f, 3 * m, -3.4f, 1.7f);
        four({2 * m, -8.6f}, {9.4f * m, -5.4f}, {4.6f * m, 1.4f}, {4.6f * m, 1.4f});
        break;
    }
    case Icon::Ahead:
        line(0, 9, 0, -3, 1.7f);
        four({0, -9.5f}, {6, -1.5f}, {-6, -1.5f}, {-6, -1.5f});
        break;
    case Icon::Back:
        ring(0, -2, 5, 1.7f, 3.14159f, 6.2831853f);
        line(5, -2, 5, 8.6f, 1.7f);
        line(-5, -2, -5, 2, 1.7f);
        four({-9.6f, 1.4f}, {-.4f, 1.4f}, {-5, 8.6f}, {-5, 8.6f});
        break;
    case Icon::Lock:
        box(-6.5f, -1, 13, 10);
        ring(0, -2, 4.2f, 1.2f, 3.14159f, 6.2831853f);
        break;
    case Icon::Heart:
        h.disc(at(-3.7f, -3), 4.5f * s, c);
        h.disc(at(3.7f, -3), 4.5f * s, c);
        four({-7.7f, -.8f}, {7.7f, -.8f}, {0, 8.6f}, {0, 8.6f});
        break;
    case Icon::Fist:
        for (int i = 0; i < 4; ++i)
            box(-8 + float(i) * 3.9f, -7 + (i == 0 || i == 3 ? 1.f : 0.f), 3.3f, 7);
        box(-8, 1, 15, 4.6f);
        box(-5.5f, 6.4f, 11, 2.6f);
        break;
    case Icon::Gun:
        box(-9, -6, 18, 5);
        box(-8, -.4f, 5.2f, 8.4f, 1.6f);
        line(-1.4f, 0, -1.4f, 2.8f, .8f);
        line(-1.4f, 2.8f, -4, 2.8f, .8f);
        break;
    case Icon::Star:
        for (int i = 0; i < 5; ++i) {
            const float a = -1.5707963f + float(i) * 1.2566371f, p = a - .6283185f, q = a + .6283185f;
            four({std::cos(a) * 9.6f, std::sin(a) * 9.6f}, {std::cos(q) * 4, std::sin(q) * 4}, {0, 0},
                 {std::cos(p) * 4, std::sin(p) * 4});
        }
        break;
    case Icon::Coin:
        ring(0, 0, 8, 1.2f);
        box(-1.1f, -4.6f, 2.2f, 9.2f);
        break;
    }
}
