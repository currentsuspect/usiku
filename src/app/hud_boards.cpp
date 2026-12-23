// Where things may stand on the screen. Every board hangs from an edge and asks its column for room, so two can never
// lie on top of each other; and news is told one piece at a time.
#include "app/hud.hpp"
#include "app/icons.hpp"

#include <utility>
namespace {
float settle(float t) {
    const float u = 1 - clamp01(t);
    return 1 - u * u * u;
}
} // namespace
Box Hud::board(Side side, const char* id, float w, float h, const Ink& accent, float solid) {
    const float gap = 10 * k, edge = 44 * k, lean = 14 * k;
    float& at = taken[size_t(side)];
    const bool down = side == Side::Left || side == Side::Right || side == Side::Top; // the way this column grows
    const float want = down ? at : at - h;
    at = down ? at + h + gap : at - h - gap;
    Seen& s = seen[id];
    if (s.frame < frame - 1)
        s.on = 0, s.y = want;
    s.frame = frame;
    s.on = std::min(1.f, s.on + step / .32f);
    // Into room that has come free it glides; out of somebody's way it goes at once
    const bool back = down ? want < s.y : want > s.y;
    s.y = back ? s.y + (want - s.y) * (1 - std::exp(-step * 14)) : want;
    const float in = settle(s.on), y = s.y;
    const Ink night = ink::Night.fade(.86f * solid);
    int which = 0;
    for (const char* c = id; *c; ++c)
        which = (which * 31 + *c) % 89;
    // One dab of colour down the end, drawn from the top: it starts above the board and runs dry below it
    auto dab = [&](float x, const Ink& c) {
        const float up = (2 + 3 * hash2(which, 3)) * k, by = (hash2(which, 5) - .5f) * 7 * k;
        stroke({x + by, y - up, 0}, {x - by, y + h + 4 * k, 0}, {x - 9 * k - by, y + h + 4 * k, 0},
               {x - 9 * k + by, y - up, 0}, c.fade(solid), Stuff::Paint, which);
    };
    if (side == Side::Left) {
        const float out = (in - 1) * (edge + w + 60 * k), end = edge + w + 14 * k + out;
        stroke({-90 * k, y, 0}, {end + 26 * k, y, 0}, {end + 18 * k, y + h, 0}, {-90 * k, y + h, 0}, night, Stuff::Wash,
               which);
        dab(end + 6 * k, accent);
        used.push_back({id, 0, want, edge + w + 28 * k + lean, h});
        return {edge + out, y, w, h, solid * in};
    }
    if (side == Side::Right || side == Side::Low) {
        const float out = (1 - in) * (edge + w + 60 * k), start = X - edge - w - 14 * k - lean + out;
        stroke({start - 20 * k, y, 0}, {X + 90 * k, y, 0}, {X + 90 * k, y + h, 0}, {start - 14 * k, y + h, 0}, night,
               Stuff::Wash, which);
        dab(start, accent);
        used.push_back({id, X - edge - w - 28 * k - lean, want, edge + w + 28 * k + lean, h});
        return {X - edge - w + out, y, w, h, solid * in};
    }
    const float x = X / 2 - w / 2, pad = 20 * k, off = (side == Side::Top ? -1.f : 1.f) * (1 - in) * (h + 30 * k);
    if (side == Side::Top) { // it hangs from the edge, narrower at its foot
        stroke({x - pad - lean, -12 * k, 0}, {x + w + pad + lean, -12 * k, 0}, {x + w + pad, y + h + off, 0},
               {x - pad, y + h + off, 0}, night, Stuff::Wash, which);
        slab(x - pad + 14 * k, y + h + off - 6 * k, w + 2 * pad - 28 * k, 6 * k, accent.fade(solid * in), which);
    } else {
        stroke({x - pad - 12 * k, y + off, 0}, {x + w + pad + 12 * k, y + off, 0},
               {x + w + pad + 12 * k, y + h + off, 0}, {x - pad - 12 * k, y + h + off, 0}, night.fade(in), Stuff::Wash,
               which);
        slab(x - pad + 16 * k, y + h + off - 4 * k, w + 2 * pad - 32 * k, 5 * k, accent.fade(solid * in), which);
    }
    used.push_back({id, x - pad - lean - 9 * k, want, w + 2 * (pad + lean) + 18 * k, h});
    return {x, y + off, w, h, solid * in};
}
/// A row of slats, filled from the left: the one gauge everything here is shown with.
void Hud::slats(float x, float y, float w, float h, int n, float share, const Ink& c, float solid) {
    const float each = w / float(n);
    for (int i = 0; i < n; ++i)
        slab(x + float(i) * each, y - 1.5f * k * hash2(i, 7), each - 2.4f * k, h + 2 * k * hash2(i, 9),
             (float(i) + .5f < share * float(n) ? c : ink::Faint).fade(solid), i + 1);
}
void Hud::tell(Notice n) {
    if (news.size() > 3)
        news.erase(news.begin() + 1);
    news.push_back(std::move(n));
}
/// Listens for anything worth saying. Each of these counts seconds since it happened, so a smaller number is news.
void Hud::listen(const Game& g) {
    auto fresh = [&](int which, float since) { return std::exchange(heard[size_t(which)], since) > since; };
    const Police& p = g.police;
    if (p.news != told) {
        told = p.news;
        if (told == Police::News::Spotted)
            tell({"Seen!", "Get out of their sight, and stay out of it.", "", ink::Red, 2.6f});
        else if (told == Police::News::Escaped)
            tell({"Lost them", "The whole town heard that.", p.prize ? "+" + std::to_string(p.prize) + " name" : "",
                  ink::Teal});
        else if (told == Police::News::Busted)
            tell({"Caught", "A long talk by the side of the road.", "-KES " + money(g.lost), ink::Red});
    }
    const Rivalry& r = g.rivalry;
    if (fresh(0, r.since) && r.last) {
        const auto had = g.me.rivals.find(r.last->id);
        const int wins = had == g.me.rivals.end() ? 0 : had->second;
        const std::string stake = "KES " + money(r.last->stake), name = r.last->name;
        auto quoted = [](const char* s) { return "\"" + std::string(s) + "\""; };
        if (r.news == Rivalry::News::Seen)
            tell({"", name + " is out tonight. Pull up beside them.", "", ink::Hot, 4, Icon::Duel});
        else if (r.news == Rivalry::News::Lost)
            tell({name + " wins",
                  quoted(r.last->gloats[size_t(std::max(1, g.me.said.contains("lost-" + std::string(r.last->id))
                                                               ? g.me.said.at("lost-" + std::string(r.last->id))
                                                               : 1) -
                                               1) %
                                        3]),
                  "-" + stake, ink::Paper, 5});
        else if (r.news == Rivalry::News::Won)
            tell({"You win", quoted(r.last->beaten[size_t(wins + 1) % 2]), "+" + stake, ink::Hot, 5, Icon::Duel, "",
                  wins});
        else if (r.news == Rivalry::News::Beaten)
            tell({"Beaten for good", quoted(r.last->respect), "+" + stake, ink::Hot, 6, Icon::Duel,
                  std::string(info(r.last->gift).name) + ", one step up"});
    }
    if (fresh(6, g.talk.over) && g.talk.left && !g.talk.chat.parting.empty())
        tell({"", g.talk.chat.who + ": \"" + g.talk.chat.parting + "\"", "", ink::Hot, 4});
    const Work& w = g.work;
    if (fresh(1, w.since) && w.last) {
        const std::string gift =
            w.last->gift == Arm::Fists || !g.me.jobs.contains(w.last->id) || g.me.jobs.at(w.last->id) != 1
                ? ""
                : std::string("And a ") + info(w.last->gift).name + ", with rounds for it";
        if (w.end == Work::End::Done)
            tell({"Done", g.first.on() ? "" : w.last->thanks, "+KES " + money(w.paid), ink::Hot, 5, Icon::Job, gift});
        else if (w.end == Work::End::Late)
            tell({"Too late", "It was needed sooner. They will ask you again.", "", ink::Red});
        else if (w.end == Work::End::Broken)
            tell({"Broken", "Nothing left worth carrying. Ask for another.", "", ink::Red});
        else if (w.end == Work::End::Beaten)
            tell({"Beaten", "You woke up at Nuru Clinic. Dr. Achieng says rest.", "", ink::Red});
    }
    const Tapes& all = g.tapes;
    if (fresh(2, all.since) && all.got) {
        const int have = all.found(g.me, all.got->region), of = all.count(all.got->region);
        std::string under = std::string(all.got->region) + ", " + std::to_string(have) + " of " + std::to_string(of);
        if (all.found(g.me) == all.count())
            under = "Every last one. All " + std::to_string(all.count());
        else if (have == of)
            under = std::string("All of ") + all.got->region;
        tell({all.got->title, under, "+KES " + money(all.paid), ink::Rose, 5, Icon::Tape});
    }
    if (fresh(3, all.toldAgo) && all.told)
        tell({"", "There is a tape: " + std::string(all.told->clue), "", ink::Rose, 5, Icon::Tape});
    if (fresh(7, g.leadSince) && g.lead) { // there is always somebody
        const Place* p = g.work.place(g.lead->from);
        tell({"", std::string(g.lead->who) + " at " + p->name + " is looking for somebody with a car.",
              g.guide.on() ? "Follow the line, or go wherever you like." : "", ink::Teal, 7, Icon::Job});
    }
    const Game::Finish& f = g.finish;
    const int level = g.me.level();
    if (fresh(4, f.since) && f.event) {
        static const char* order[] = {"First", "Second", "Third", "Fourth", "Fifth", "Sixth"};
        const bool judged = f.event->kind == Kind::Clock || f.event->kind == Kind::Drift;
        std::string under = f.event->name;
        if (f.home)
            under += "    " + clock(f.time) + (f.best ? "    Your best" : "");
        tell({!f.home  ? "Out of time"
              : judged ? (f.won ? "Done it" : "Not this time")
                       : (f.won ? "You win" : order[std::clamp(f.place - 1, 0, 5)]),
              under, "+KES " + money(f.money) + "    +" + std::to_string(f.rep) + " name",
              f.won ? ink::Hot : ink::Paper, 5.5f, iconOf(f.event->kind)});
    }
    if (fresh(5, g.dares.last.since) && g.dares.last.dare)
        dared(g);
    if (known && level > known)
        tell({"Level " + std::to_string(level), "People know the name. New races are open.", "", ink::Teal, 4});
    known = level;
}
/// The one piece of news being told, high in the middle, clear of both columns.
void Hud::notice() {
    if (news.empty())
        return;
    Notice& n = news.front();
    n.age += step;
    const float lasts = news.size() > 1 ? std::min(n.lasts, 3.f) : n.lasts;
    if (n.age >= lasts) {
        news.erase(news.begin());
        return;
    }
    const float most = 590 * k, out = smooth(lasts, lasts - .35f, n.age),
                top = std::max(taken[size_t(Side::Top)], 112 * k);
    const auto lines = wrapped(t.small, n.line, most - 70 * k);
    if (n.head.empty()) { // a word in passing
        const float w = t.width(t.small, lines[0]) + 34 * k, h = (22 + 22 * float(lines.size())) * k,
                    in = settle(n.age / .3f) * out, x = X / 2 - w / 2, y = top - (1 - in) * 20 * k;
        slab(x - 26 * k, y, w + 44 * k, h, ink::Night.fade(.82f * in));
        slab(x - 35 * k, y, 5 * k, h, n.board.fade(in));
        if (n.sign >= 0)
            icon(*this, Icon(n.sign), x + 6 * k, y + h / 2, 22 * k, n.board.fade(in));
        for (size_t i = 0; i < lines.size(); ++i)
            t.text(t.small, x + 34 * k, y + (27 + 22 * float(i)) * k, lines[i], ink::Paper.fade(in));
        used.push_back({"news", x - 35 * k, top, w + 62 * k, h});
        return;
    }
    const Font& big = t.width(t.title, n.head) < most - 60 * k ? t.title : t.mid;
    const float hw = t.width(big, n.head), up = smooth(.35f, .75f, n.age), in = settle((n.age - .16f) / .3f) * out;
    float wide = hw + 60 * k;
    for (auto& l : lines)
        wide = std::max(wide, t.width(t.small, l));
    wide = std::max(wide, t.width(t.mid, n.prize) + (n.pips >= 0 ? 90 * k : 0));
    const float body = (30 + 22 * float(lines.size()) + (n.prize.empty() ? 0 : 38) + (n.extra.empty() ? 0 : 24)) * k,
                y0 = top + 60 * k;
    slab(X / 2 - wide / 2 - 30 * k, y0, wide + 48 * k, body, ink::Night.fade(.84f * in));
    slab(X / 2 - wide / 2 - 18 * k, y0 + body - 5 * k, (wide + 24 * k) * in, 6 * k, n.board.fade(in), 6);
    if (n.age < lasts - .2f) {
        const float x = X / 2 - hw / 2 - 6 * k;
        if (&big == &t.title)
            sign(x, top + 57 * k, n.head, n.board, n.age);
        else
            slab(x - 18 * k, top + 18 * k, hw + 40 * k, 46 * k, n.board),
                t.text(t.mid, x + 6 * k, top + 51 * k, n.head, ink::Night);
    }
    float y = y0 + 36 * k;
    for (auto& l : lines)
        t.text(t.small, X / 2, y, l, ink::Paper.fade(in), .5f), y += 22 * k;
    if (!n.prize.empty()) {
        const float shift = n.pips >= 0 ? 38 * k : 0;
        y += 14 * k;
        t.text(t.mid, X / 2 - shift, y + (1 - up) * 8 * k, n.prize,
               (n.prize[0] == '-' ? ink::Red : ink::Hot).fade(up * out), .5f);
        for (int i = 0; n.pips >= 0 && i < Rivalry::kEnough; ++i) // three to a rival, filled as you beat them
            slab(X / 2 - shift + t.width(t.mid, n.prize) / 2 + (16 + float(i) * 22) * k, y - 17 * k, 16 * k, 13 * k,
                 (i < n.pips ? ink::Hot : ink::Faint.fade(1.6f)).fade(up * out));
        y += 24 * k;
    }
    if (!n.extra.empty())
        t.text(t.small, X / 2, y, n.extra, ink::Teal.fade(up * out), .5f);
    used.push_back({"news", X / 2 - wide / 2 - 30 * k, top, wide + 48 * k + body * kLean, 60 * k + body});
}
/// Three, two, one: over everything else that would like to speak.
void Hud::count(float left, const std::string& under) {
    const float f = left - std::floor(left), pop = 1 + .25f * smooth(.75f, 1, f), y = 150 * k, h = 128 * k * pop,
                w = 118 * k * pop, a = smooth(0, .2f, f);
    const int n = int(left) + 1; // every number gets a sign painted for it
    slab(X / 2 - w / 2 + 8 * k, y + 9 * k, w, h, ink::Teal.fade(a), n + 20);
    slab(X / 2 - w / 2, y, w, h, ink::Hot, n + 40);
    t.text(t.big, X / 2, y + h / 2 + 33 * k, std::to_string(n), ink::Night, .5f);
    if (!under.empty()) {
        const float tw = t.width(t.small, under);
        slab(X / 2 - tw / 2 - 20 * k, y + 176 * k, tw + 32 * k, 34 * k, ink::Night.fade(.8f));
        t.text(t.small, X / 2, y + 199 * k, under, ink::Paper, .5f);
    }
    used.push_back({"news", X / 2 - 160 * k, y, 320 * k, 212 * k});
}
std::vector<std::string> Hud::wrapped(const Font& f, const std::string& s, float width) const {
    std::vector<std::string> lines{""};
    size_t from = 0;
    while (from < s.size()) {
        const size_t to = std::min(s.find(' ', from), s.size());
        const std::string word = s.substr(from, to - from),
                          longer = lines.back().empty() ? word : lines.back() + " " + word;
        if (t.width(f, longer) > width && !lines.back().empty())
            lines.push_back(word);
        else
            lines.back() = longer;
        from = to + 1;
    }
    return lines;
}
/// One line of advice at the foot of the screen, as keys or as words.
void Hud::advice(const char* id, const Keycaps& all, const Ink& accent, float solid) {
    std::vector<Keycaps> rows{{}};
    for (auto& one : all) { // too long for the room between the map and the dial: the rest goes below
        rows.back().push_back(one);
        if (keysWide(rows.back()) > kFoot * k && rows.back().size() > 1)
            rows.back().pop_back(), rows.push_back({one});
    }
    float w = 0;
    for (auto& row : rows)
        w = std::max(w, keysWide(row));
    const Box b = board(Side::Foot, id, w, (10 + 32 * float(rows.size())) * k, accent, solid);
    for (size_t i = 0; i < rows.size(); ++i)
        keys(b.x + b.w / 2, b.y + (27 + 32 * float(i)) * k, rows[i], .5f, b.a);
}
void Hud::advice(const char* id, const std::string& words, const Ink& accent, float solid) {
    const Box b = board(Side::Foot, id, t.width(t.small, words), 38 * k, accent, solid);
    t.text(t.small, b.x, b.y + 25 * k, words, ink::Paper.fade(b.a));
}
