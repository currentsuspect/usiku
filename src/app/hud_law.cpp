// How badly the police want you, and what to do about it.
#include "app/hud.hpp"
#include "app/icons.hpp"
void Hud::law(const Game& g, float dt) {
    const Police& p = g.police;
    throb += dt;
    toldAge += dt;
    auto say = [&](const char* a, std::string b) {
        word = a;
        under = std::move(b);
        toldAge = 0;
    };
    if (p.news != told) { // each piece of news is shown once
        told = p.news;
        if (told == Police::News::Spotted)
            say("They have seen you", "Get out of their sight, and stay out of it.");
        else if (told == Police::News::Escaped)
            say("You lost them", p.prize ? "+" + std::to_string(p.prize) + " reputation" : "");
        else if (told == Police::News::Busted)
            say("Caught", "KES " + money(g.lost) + " in fines.");
    }
    if (toldAge < 3.4f) {
        const float a = std::min(1.f, toldAge / .12f) * smooth(3.4f, 2.8f, toldAge), y = Y * .30f;
        shade(X / 2, y + 2 * k, 330 * k, 56 * k, .74f * a);
        const Ink c = told == Police::News::Escaped ? ink::Teal : ink::Red;
        t.text(t.title, X / 2 - 14 * k * (1 - std::min(1.f, toldAge / .12f)), y, word, c.fade(a), .5f);
        t.text(t.small, X / 2, y + 28 * k, under, ink::Paper.fade(a), .5f);
    }
    if (p.state == Police::State::Quiet)
        return;
    const float right = X - 48 * k, y = 112 * k, size = 19 * k;
    const bool search = p.state == Police::State::Search;
    shade(right - 70 * k, y + 14 * k, 190 * k, 48 * k, .66f);
    for (int i = 0; i < 5; ++i) { // filled from the left; the one being earned grows
        const float x = right - float(4 - i) * 25 * k - size * .5f, full = std::clamp(p.heat - float(i), 0.f, 1.f);
        icon(*this, Icon::Star, x, y, size, Ink{{0, 0, .02f, .5f}});
        icon(*this, Icon::Star, x, y, size * .86f, ink::Faint);
        if (full > 0)
            icon(*this, Icon::Star, x, y, size * (.35f + .65f * full),
                 (search ? ink::Paper : ink::Red).fade(search ? .5f + .4f * std::sin(throb * 5) : 1));
    }
    t.text(t.small, right, y + 32 * k, "+" + std::to_string(long(p.pot)) + " if you get away", ink::Paper, 1);
    auto bar = [&](float share, const char* what, const Ink& c) { // the same slats as the rev counter
        constexpr int N = 30;
        const float w = 210 * k, step = w / N, x0 = X / 2 - w / 2, y0 = Y - 92 * k;
        shade(X / 2, y0 - 6 * k, 190 * k, 34 * k, .7f);
        t.text(t.small, X / 2, y0 - 12 * k, what, ink::Paper, .5f);
        for (int i = 0; i < N; ++i)
            t.rect(std::floor(x0 + float(i) * step), y0, std::floor(step - 2 * k), 7 * k,
                   (float(i) + .5f) / N < share ? c : ink::Faint);
    };
    if (p.caught > .02f)
        bar(p.caught, g.foot.out() ? "Run!" : "Drive!", ink::Red);
    else if (search)
        bar(p.hidden / p.patience(), "Stay out of sight", ink::Teal);
}
