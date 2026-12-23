// Somebody beside you with something to say, the race that comes of it, and how it ended.
#include "app/hud.hpp"
#include "app/icons.hpp"
void Hud::rival(const Game& g) {
    const Rivalry& r = g.rivalry;
    auto wins = [&](const Driver& d) {
        const auto had = g.me.rivals.find(d.id);
        return had == g.me.rivals.end() ? 0 : had->second;
    };
    auto pips = [&](float x, float y, int n, float a) { // three to a rival, filled as you beat them
        for (int i = 0; i < Rivalry::kEnough; ++i)
            slab(x + float(i) * 22 * k, y, 16 * k, 12 * k, (i < n ? ink::Hot : ink::Faint.fade(1.6f)).fade(a));
    };
    if (r.news == Rivalry::News::Seen && r.since < 4.5f && r.last) {
        const float a = smooth(0, .3f, r.since) * smooth(4.5f, 3.8f, r.since), y = Y * .30f;
        const std::string say = std::string(r.last->name) + " is out tonight";
        const float w = t.width(t.mid, say);
        shade(X / 2, y, w * .5f + 150 * k, 46 * k, .74f * a);
        icon(*this, Icon::Duel, X / 2 - w / 2 - 24 * k, y - 10 * k, 24 * k, ink::Hot.fade(a));
        t.text(t.mid, X / 2, y, say, ink::Paper.fade(a), .5f);
        t.text(t.small, X / 2, y + 26 * k, "Find them, and pull up beside them.", ink::Dim.fade(a), .5f);
    } else if (r.since < 6 && r.last && r.news != Rivalry::News::Seen && r.news != Rivalry::News::None) {
        const bool lost = r.news == Rivalry::News::Lost, all = r.news == Rivalry::News::Beaten;
        const float a = smooth(6, 5.4f, r.since), y = Y * .30f;
        const std::string head = lost  ? std::string(r.last->name) + " wins"
                                 : all ? "Beaten for good"
                                       : "You win",
                          quote = std::string("\"") +
                                  (lost  ? r.last->gloats
                                   : all ? r.last->respect
                                         : r.last->beaten) +
                                  "\"";
        const float w = t.width(t.title, head);
        shade(X / 2, y + 52 * k, 440 * k, 150 * k, .86f * a);
        if (r.since < 5.4f)
            sign(X / 2 - w / 2 - 6 * k, y, head, lost ? ink::Paper : ink::Hot, r.since);
        const float in = arrive(4, r.since) * a;
        t.text(t.small, X / 2, y + 48 * k, quote, ink::Paper.fade(in), .5f);
        t.text(t.mid, X / 2, y + 84 * k, (lost ? "-KES " : "+KES ") + money(r.last->stake),
               (lost ? ink::Red : ink::Teal).fade(in), .5f);
        if (all)
            t.text(t.small, X / 2, y + 110 * k, std::string(info(r.last->gift).name) + ", one step up",
                   ink::Hot.fade(in), .5f);
        else
            pips(X / 2 - 33 * k, y + 98 * k, wins(*r.last), in);
    }
    const bool telling = r.since < 6 && r.news != Rivalry::News::Seen; // one thing at a time
    if (const Driver* d = g.challenger(); d && !g.nearby() && !telling) {
        const float y = Y - 176 * k;
        const int n = wins(*d);
        shade(X / 2, y + 26 * k, 400 * k, 92 * k, .84f);
        const float w = t.width(t.mid, d->name);
        t.text(t.mid, X / 2 - 38 * k, y, d->name, ink::Paper, .5f);
        pips(X / 2 - 38 * k + w / 2 + 16 * k, y - 16 * k, n, 1);
        t.text(t.small, X / 2, y + 28 * k,
               std::string("\"") + (n >= Rivalry::kEnough ? "For the joy of it, then." : d->hail[size_t(n)]) + "\"",
               ink::Dim.fade(1.4f), .5f);
        if (g.me.money >= d->stake)
            keys(X / 2, y + 62 * k, {{"Enter", ("race for KES " + money(d->stake)).c_str()}}, .5f);
        else
            t.text(t.small, X / 2, y + 62 * k, "They race for KES " + money(d->stake) + ". You do not have it.",
                   ink::Hot, .5f);
        return;
    }
    if (!r.on())
        return;
    if (r.state == Rivalry::State::Count) {
        const float f = r.left - std::floor(r.left);
        shade(X / 2, Y * .36f + 8 * k, 330 * k, 84 * k, .8f);
        t.text(t.big, X / 2, Y * .36f, std::to_string(int(r.left) + 1), ink::Paper.fade(smooth(0, .25f, f)), .5f);
        t.text(t.small, X / 2, Y * .36f + 34 * k, std::string("To ") + r.goal + ", first one there", ink::Hot, .5f);
        return;
    }
    const float left = 44 * k, gap = r.mine - r.theirs;
    const std::string place = gap <= 0 ? "1" : "2";
    shade(left + 70 * k, 124 * k, 230 * k, 62 * k, .66f);
    t.text(t.title, left, 146 * k, place, gap <= 0 ? ink::Hot : ink::Paper);
    t.text(t.small, left + t.width(t.title, place) + 10 * k, 126 * k, r.who->name, ink::Paper);
    t.text(t.small, left + t.width(t.title, place) + 10 * k, 146 * k,
           std::to_string(int(std::fabs(gap))) + (gap <= 0 ? " m behind you" : " m ahead"), ink::Dim.fade(1.4f), 0,
           true);
}
