// Dares: the one coming up on this road, and the chain of people you have only just missed.
#include "app/hud.hpp"
#include "app/icons.hpp"
void Hud::stars(float x, float y, float size, int have, int of, const Ink& c, float solid) {
    for (int i = 0; i < of; ++i)
        icon(*this, Icon::Star, x + float(i) * size * 1.15f, y, size,
             (i < have ? c : ink::Faint.fade(1.6f)).fade(solid));
}
void Hud::dares(const Game& g) {
    const Dares& all = g.dares;
    if (all.close || all.closeEnded < 1.5f) {
        const bool on = all.close > 0;
        const long pay = on ? Dares::worth(all.close) : all.closePaid;
        const Box b = board(Side::Low, "close", 214 * k, 58 * k, on ? ink::Teal : ink::Hot,
                            on ? 1 : smooth(1.5f, 1.1f, all.closeEnded));
        const float pop = 1 + .3f * smooth(.25f, 0, all.closeSince);
        t.text(t.small, b.x, b.y + 25 * k, on ? "So close" : "Clean", ink::Paper.fade(b.a));
        t.text(t.small, b.x, b.y + 46 * k, on ? std::to_string(all.close) + " in a row" : "All yours",
               ink::Dim.fade(b.a));
        t.text(t.mid, b.x + b.w, b.y + (28 + 7 * pop) * k, "+" + money(pay), ink::Hot.fade(b.a), 1, true);
        if (on)
            t.rect(b.x, b.y + b.h - 4 * k, b.w * clamp01(all.closeFor / 5), 3 * k, ink::Teal.fade(b.a));
    }
    const Dare* d = all.ahead;
    if (!d || g.rivalry.on() || g.police.state != Police::State::Quiet || (!all.doing && all.metres > 300))
        return;
    const int have = all.stars(*d, g.me);
    const auto had = g.me.dares.find(d->id);
    const int best = had == g.me.dares.end() ? 0 : had->second, next = d->need[size_t(std::min(have, 2))];
    const char* unit = d->kind == Dare::Fast ? " km/h" : " points";
    const Box b = board(Side::Left, "dare", 250 * k, 104 * k, ink::Teal);
    icon(*this, d->kind == Dare::Fast ? Icon::Clock : Icon::Slide, b.x + 9 * k, b.y + 20 * k, 19 * k,
         ink::Teal.fade(b.a));
    t.text(t.small, b.x + 28 * k, b.y + 26 * k, d->name, ink::Paper.fade(b.a));
    if (all.doing)
        t.text(t.mid, b.x, b.y + 62 * k, std::to_string(int(all.points)),
               (all.points >= float(next) ? ink::Hot : ink::Paper).fade(b.a), 0, true);
    else
        t.text(t.mid, b.x, b.y + 62 * k, std::to_string(int(all.metres / 10) * 10) + " m", ink::Paper.fade(b.a), 0,
               true);
    stars(b.x + b.w - 62 * k, b.y + 54 * k, 22 * k, have, 3, ink::Hot, b.a);
    t.text(t.small, b.x, b.y + 88 * k,
           have < 3 ? "Next star at " + std::to_string(next) + unit : "Your best: " + std::to_string(best) + unit,
           ink::Dim.fade(b.a));
}
/// How the last one went, and what enough stars do to the car.
void Hud::dared(const Game& g) {
    const Dares::Outcome& o = g.dares.last;
    const Dare& d = *o.dare;
    const std::string prize = "+KES " + money(o.paid),
                      what = std::to_string(o.score) + (d.kind == Dare::Fast ? " km/h" : " points");
    if (d.kind == Dare::Sight) {
        int seen = 0, of = 0;
        for (const Dare& s : g.dares.all)
            if (s.kind == Dare::Sight)
                ++of, seen += g.dares.stars(s, g.me);
        tell({d.name, d.about, prize, ink::Teal, 5, Icon::Find,
              std::to_string(seen) + " of " + std::to_string(of) + " sights seen"});
    } else if (o.now > o.had)
        tell({what, std::string(d.name) + (o.now == 3 ? ". Nobody does it better." : ""), prize, ink::Teal, 5,
              Icon::Star, "", o.now});
    else if (o.score * 10 >= d.need[0] * 7)
        tell({"",
              o.now == 3 ? what + (o.best ? ". Your best yet." : ".")
                         : what + ". Next star at " + std::to_string(d.need[size_t(o.now)]) + ".",
              "", ink::Teal, 3, Icon::Star});
    const int before = o.total - (o.now - o.had);
    const std::pair<int, Notice> kit[] = {
        {Dares::kNeon,
         {"Neon", "Six stars. Choose the light under your car in the garage.", "", ink::Rose, 6, Icon::Garage}},
        {Dares::kWheels,
         {"Lit wheels", "Eighteen stars. They burn in the colour of your neon.", "", ink::Hot, 6, Icon::Garage}},
        {Dares::kFire, {"Blue fire", "Thirty four stars. The exhaust burns blue.", "", ink::Teal, 6, Icon::Garage}},
        {g.dares.most(),
         {"Every star", "There is nothing left on the road to dare you.", "+KES " + money(Dares::kAllPay), ink::Hot, 7,
          Icon::Star}}};
    for (auto& [at, say] : kit)
        if (before < at && o.total >= at)
            tell(say);
}
