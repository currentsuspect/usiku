// Over the line: said once, over the road you are still driving.
#include "app/hud.hpp"
void Hud::finished(const Game& g) {
    const Game::Finish& f = g.finish;
    if (!f.event || f.since > 7 || g.race)
        return;
    static const char* order[] = {"First", "Second", "Third", "Fourth", "Fifth", "Sixth"};
    const bool judged = f.event->kind == Kind::Clock || f.event->kind == Kind::Drift;
    const std::string head = !f.home  ? "Out of time"
                             : judged ? (f.won ? "Done it" : "Not this time")
                                      : (f.won ? "You win" : order[std::clamp(f.place - 1, 0, 5)]);
    const float a = smooth(7, 6.3f, f.since), y = Y * .26f, up = smooth(.3f, 1.3f, f.since),
                in = arrive(3, f.since) * a;
    const float w = t.width(t.title, head);
    shade(X / 2, y + 34 * k, 420 * k, 120 * k, .80f * a);
    if (f.since < 6.4f)
        sign(X / 2 - w / 2 - 6 * k, y, head, f.won ? ink::Hot : ink::Paper, f.since);
    std::string under = f.event->name;
    if (f.home)
        under += "    " + clock(f.time) + (f.best ? "    Your best" : "");
    t.text(t.small, X / 2, y + 44 * k, under, ink::Paper.fade(in), .5f);
    t.text(t.mid, X / 2, y + 80 * k,
           "+KES " + money(long(float(f.money) * up)) + "    +" + std::to_string(int(float(f.rep) * up)) + " name",
           ink::Hot.fade(in), .5f);
    if (f.level)
        t.text(t.small, X / 2, y + 108 * k, "Level " + std::to_string(f.level) + ". New races are open.",
               ink::Teal.fade(in), .5f);
}
