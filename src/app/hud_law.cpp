// How badly the police want you, and what to do about it.
#include "app/hud.hpp"
#include "app/icons.hpp"
void Hud::law(const Game& g) {
    const Police& p = g.police;
    throb += step;
    if (p.state == Police::State::Quiet)
        return;
    const bool search = p.state == Police::State::Search, beat = std::fmod(throb, .5f) < .25f;
    const Box b = board(Side::Right, "law", 176 * k, 70 * k,
                        search ? ink::Paper
                        : beat ? ink::Red
                               : Ink{{.35f, .52f, 1, 1}});
    for (int i = 0; i < 5; ++i) { // filled from the left; the one being earned grows
        const float x = b.x + (17 + float(i) * 35.5f) * k, y = b.y + 24 * k,
                    full = std::clamp(p.heat - float(i), 0.f, 1.f);
        icon(*this, Icon::Star, x, y, 24 * k, ink::Faint.fade(b.a));
        if (full > 0)
            icon(*this, Icon::Star, x, y, 26 * k * (.35f + .65f * full),
                 (search ? ink::Paper : ink::Red).fade(b.a * (search ? .5f + .4f * std::sin(throb * 5) : 1)));
    }
    t.text(t.small, b.x + b.w, b.y + 57 * k, "+" + std::to_string(long(p.pot)) + " name if you get away",
           ink::Dim.fade(b.a), 1);
    auto bar = [&](float share, const char* what, const Ink& c) {
        const Box q = board(Side::Foot, "chase", 300 * k, 56 * k, c);
        t.text(t.small, q.x + q.w / 2, q.y + 24 * k, what, ink::Paper.fade(q.a), .5f);
        slats(q.x, q.y + 34 * k, q.w, 11 * k, 24, share, c, q.a);
    };
    if (p.caught > .02f)
        bar(p.caught, g.foot.out() ? "Run!" : "Drive!", ink::Red);
    else if (search)
        bar(p.hidden / p.patience(), "Stay out of sight", ink::Teal);
}
