// Somebody beside you with something to say, and the race that comes of it. How it ended is news: hud_boards.cpp.
#include "app/hud.hpp"
#include "app/icons.hpp"
void Hud::rival(const Game& g) {
    const Rivalry& r = g.rivalry;
    if (const Driver* d = g.challenger(); d && !g.nearby() && r.since > 4) {
        const auto had = g.me.rivals.find(d->id);
        const int n = had == g.me.rivals.end() ? 0 : had->second;
        const bool can = g.me.money >= d->stake;
        const std::string say = std::string("\"") +
                                (n >= Rivalry::kEnough ? "For the joy of it, then." : d->hail[size_t(n)]) + "\"",
                          stake = "race for KES " + money(d->stake),
                          poor = "They race for KES " + money(d->stake) + ".";
        const float nw = t.width(t.mid, d->name),
                    w3 = can ? keysWide({{"Enter", stake.c_str()}}) : t.width(t.small, poor);
        const auto lines = wrapped(t.small, say, kFoot * k);
        const float more = 22 * k * float(lines.size() - 1);
        const Box b = board(Side::Foot, "rival", std::max({nw + 126 * k, t.width(t.small, lines[0]), w3}),
                            104 * k + more, ink::Hot);
        icon(*this, Icon::Duel, b.x + 11 * k, b.y + 24 * k, 24 * k, ink::Hot.fade(b.a));
        t.text(t.mid, b.x + 34 * k, b.y + 34 * k, d->name, ink::Paper.fade(b.a));
        for (int i = 0; i < Rivalry::kEnough; ++i) // three to a rival, filled as you beat them
            slab(b.x + nw + (52 + float(i) * 22) * k, b.y + 17 * k, 16 * k, 13 * k,
                 (i < n ? ink::Hot : ink::Faint.fade(1.6f)).fade(b.a));
        for (size_t i = 0; i < lines.size(); ++i)
            t.text(t.small, b.x, b.y + (59 + 22 * float(i)) * k, lines[i], ink::Dim.fade(1.4f * b.a));
        if (can)
            keys(b.x, b.y + 88 * k + more, {{"Enter", stake.c_str()}}, 0, b.a);
        else
            t.text(t.small, b.x, b.y + 88 * k + more, poor, ink::Hot.fade(b.a));
        return;
    }
    if (!r.on() || r.state == Rivalry::State::Count)
        return;
    const float gap = r.mine - r.theirs;
    const bool first = gap <= 0;
    const Box b = board(Side::Left, "duel", 250 * k, 88 * k, first ? ink::Hot : ink::Rose);
    slab(b.x - 6 * k, b.y + 11 * k, 56 * k, 66 * k, (first ? ink::Hot : ink::Paper).fade(b.a));
    t.text(t.title, b.x + 29 * k, b.y + 65 * k, first ? "1" : "2", ink::Night.fade(b.a), .5f);
    t.text(t.small, b.x + 80 * k, b.y + 38 * k, r.who->name, ink::Paper.fade(b.a));
    t.text(t.small, b.x + 80 * k, b.y + 63 * k,
           std::to_string(int(std::fabs(gap))) + (first ? " m behind you" : " m ahead"), ink::Dim.fade(b.a), 0, true);
}
