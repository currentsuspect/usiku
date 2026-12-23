// The one look every page shares: a leaning wall of night with a bus's stripes down its edge and a woven border on the
// left, titles painted as signs, and a strip of paper under whatever is chosen.
#include "app/hud.hpp"
#include "app/icons.hpp"
namespace {
constexpr float kLean = .22f; // the slope of every slab in the game
float settle(float t) {       // arrives quickly, lands softly
    const float u = 1 - clamp01(t);
    return 1 - u * u * u;
}
} // namespace
void Hud::wall(float age, bool whole) {
    const float in = settle(age / .32f), foot = mix(-240 * k, 492 * k, in), lean = Y * kLean;
    if (whole)
        t.rect(0, 0, X, Y, ink::Night.fade(.80f * in));
    auto strip = [&](float from, float wide, const Ink& c) {
        quad({from + lean, 0, 0}, {from + wide + lean, 0, 0}, {from + wide, Y, 0}, {from, Y, 0}, c);
    };
    strip(-lean - 4 * k, foot + lean + 4 * k, ink::Night.fade(whole ? .55f : .90f));
    // The stripes come after the wall, each a moment behind the last
    float x = foot + 9 * k;
    const std::pair<float, Ink> stripes[] = {{13, ink::Hot}, {7, ink::Rose}, {4, ink::Teal}};
    float wait = .06f;
    for (auto& [wide, c] : stripes) {
        const float s = settle((age - wait) / .34f);
        strip(mix(-300 * k, x, s), wide * k, whole ? c.fade(.55f) : c);
        x += (wide + 6) * k;
        wait += .05f;
    }
    // Kanga down the left side: diamonds inside diamonds, three colours in turn
    const float w = 24 * k, step = 32 * k, slide = (1 - in) * -w;
    const Ink dye[] = {ink::Hot, ink::Teal, ink::Rose};
    for (int i = 0; float(i) * step < Y + step; ++i) {
        const float cy = (float(i) + .5f) * step, cx = w * .5f + slide;
        const float on = settle((age - .10f - .012f * float(i)) / .25f);
        auto diamond = [&](float a, float b, const Ink& c) {
            quad({cx, cy - b, 0}, {cx + a, cy, 0}, {cx, cy + b, 0}, {cx - a, cy, 0}, c);
        };
        const Ink& c = dye[i % 3];
        diamond(w * .5f * on, step * .5f * on, c.fade(.85f));
        diamond(w * .30f * on, step * .30f * on, ink::Night);
        diamond(w * .13f * on, step * .13f * on, ink::Paper);
    }
}
float Hud::sign(float x, float y, const std::string& what, const Ink& board, float age) {
    const float in = settle((age - .05f) / .30f), h = 72 * k, w = t.width(t.title, what) + 44 * k,
                left = x - 22 * k - (1 - in) * 90 * k, top = y - 57 * k;
    slab(left + 9 * k, top + 8 * k, w * in, h, ink::Teal.fade(in)); // its shadow is paint too
    slab(left, top, w * in, h, board);
    if (in > .55f)
        t.text(t.title, x + 6 * k - (1 - in) * 90 * k, y - 1 * k, what, ink::Night.fade(smooth(.55f, 1, in)));
    return left + w + h * kLean;
}
void Hud::paper(float x, float y, float w, float h, float age) {
    slab(x - 18 * k, y, w * settle((age - .10f) / .28f), h, ink::Paper);
}
float Hud::arrive(int row, float age) const {
    return settle((age - .08f - .022f * float(row)) / .26f);
}
void Hud::keys(float x, float y, std::initializer_list<std::pair<const char*, const char*>> all, float align,
               float solid) {
    auto after = [&](const char* does) {
        return (*does ? 24 : 5) * k;
    }; // a key with nothing to say belongs to the next
    float w = 0;
    for (auto& [cap, does] : all)
        w += std::max(24 * k, t.width(t.small, cap) + 14 * k) + (*does ? 14 * k + t.width(t.small, does) : 5.3f * k) +
             after(does);
    x -= (w - 24 * k) * align;
    for (auto& [cap, does] : all)
        x += key(x, y, cap, does, solid) + after(does);
}
void Hud::stat(float x, float y, const char* name, const std::string& value, const Ink& c, float a) {
    t.text(t.small, x, y, name, ink::Dim.fade(a));
    t.text(t.mid, x, y + 30 * k, value, c.fade(a), 0);
}
void Hud::purse(const Career& me, float age) {
    const float a = arrive(2, age), right = X - 48 * k, y = 58 * k;
    const std::string money = "KES " + Hud::money(me.money);
    shade(right - 90 * k, y + 8 * k, 260 * k, 70 * k, .80f * a);
    t.text(t.mid, right, y, money, ink::Paper.fade(a), 1);
    // The name you have made, and how far it is to the next step of it
    const int level = me.level();
    const float share =
        float(me.rep - Career::repFor(level)) / float(Career::repFor(level + 1) - Career::repFor(level));
    constexpr int N = 12;
    for (int i = 0; i < N; ++i)
        slab(right - (float(N - i) * 11 + 1) * k, y + 17 * k, 8 * k, 9 * k,
             ((float(i) + .5f) / N < share * a ? ink::Hot : ink::Faint).fade(a));
    t.text(t.small, right - (float(N) * 11 + 10) * k, y + 27 * k, "Level " + std::to_string(level), ink::Dim.fade(a),
           1);
}
