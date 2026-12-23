// Two people talking, and the picture made narrow for it: ink above, ink below, and the words in it.
#include "app/hud.hpp"
#include "app/icons.hpp"
void Hud::curtains(const Game& g, float in, float dt) {
    said = g.talk.on() ? said + dt : 0;
    if (in <= 0)
        return;
    const float top = 58 * k * in, low = 74 * k * in;
    stroke({-60 * k, -30 * k, 0}, {X + 60 * k, -30 * k, 0}, {X + 60 * k, top, 0}, {-60 * k, top, 0}, ink::Night,
           Stuff::Wash, 21);
    if (!g.talk.on())
        stroke({-60 * k, Y - low, 0}, {X + 60 * k, Y - low, 0}, {X + 60 * k, Y + 30 * k, 0}, {-60 * k, Y + 30 * k, 0},
               ink::Night, Stuff::Wash, 34);
}
/// Before anything can be done: where this is, and that it can be skipped.
void Hud::arriving(const Game& g) {
    const float t = g.first.age, on = smooth(1.2f, 1.9f, t) * smooth(5.1f, 4.6f, t);
    if (on > 0) {
        sign(64 * k, Y - 112 * k, "Jiji", ink::Hot, t - 1.2f);
        this->t.text(this->t.words, 66 * k, Y - 34 * k, "The first evening of the rains", ink::Paper.fade(on));
    }
    const Keycaps skip{{"F", "skip"}};
    keys(X - 48 * k, Y - 30 * k, skip, 1, smooth(1.5f, 2.5f, t) * .8f);
}
/// The same from car to car: small, low, and out of the way of the road.
void Hud::shouted(const Game& g) {
    const Talk& talk = g.talk;
    const auto lines = wrapped(t.words, talk.words(), 560 * k);
    const auto& replies = talk.now().replies;
    const bool asks = talk.asks();
    const std::string who = talk.mine() ? "You" : talk.chat.who;
    const float rows = replies.empty() ? 0.f : 34 * float(replies.size()) + 6;
    const Box b = board(Side::Foot, "shouted", 590 * k, (48 + 28 * float(lines.size()) + rows) * k,
                        talk.mine() ? ink::Teal : ink::Hot);
    t.text(t.small, b.x, b.y + 22 * k, who, (talk.mine() ? ink::Teal : ink::Hot).fade(b.a));
    float y = b.y + 52 * k;
    size_t more = talk.shown();
    for (const std::string& s : lines) {
        const size_t n = std::min(more, s.size());
        more -= n;
        if (more)
            --more;
        t.text(t.words, b.x, y, s.substr(0, n), ink::Paper.fade(b.a));
        y += 28 * k;
    }
    static const char* const digit[] = {"1", "2", "3"};
    for (size_t i = 0; asks && i < std::min<size_t>(3, replies.size()); ++i) {
        const Keycaps one{{digit[i], replies[i].words.c_str()}};
        keys(b.x, y + (6 + 34 * float(i)) * k, one, 0, b.a);
    }
}
/// What is being said, by whom, and what you could say to it.
void Hud::talking(const Game& g) {
    const Talk& talk = g.talk;
    if (!talk.on())
        return;
    if (talk.chat.rolling)
        return shouted(g);
    const float in = smooth(0, .30f, said), left = X * .5f - 400 * k, wide = 800 * k;
    const auto lines = wrapped(t.words, talk.words(), wide);
    const auto& replies = talk.now().replies;
    const bool asks = talk.asks();
    // Room for the answers is there from the start, so nothing jumps when they come
    const float rows = replies.empty() ? 0.f : float(replies.size()) * 34 + 12,
                tall = (86 + 29 * float(lines.size()) + rows) * k;
    talkTall = talkTall <= 0 ? tall : talkTall + (tall - talkTall) * (1 - std::exp(-step * 14));
    const float top = Y - talkTall * in;
    stroke({-60 * k, top, 0}, {X + 60 * k, top, 0}, {X + 60 * k, Y + 40 * k, 0}, {-60 * k, Y + 40 * k, 0}, ink::Night,
           Stuff::Wash, 34);
    // Whose words they are: a name painted on a scrap of board, on their side of it
    const std::string who = talk.mine() ? "You" : talk.chat.who;
    const float nw = t.width(t.words, who) + 30 * k;
    slab(left - 15 * k, top - 15 * k, nw, 33 * k, (talk.mine() ? ink::Teal : ink::Hot).fade(in), talk.mine() ? 12 : 17);
    t.text(t.words, left, top + 9 * k, who, ink::Night.fade(in));
    float y = top + 52 * k;
    size_t more = talk.shown();
    for (const std::string& s : lines) { // as it is said, not all at once
        const size_t n = std::min(more, s.size());
        more -= n;
        if (more)
            --more; // the space the line was broken at
        t.text(t.words, left, y, s.substr(0, n), ink::Paper.fade(in));
        y += 29 * k;
    }
    asked = asks ? asked + step : 0;
    for (size_t i = 0; asks && i < replies.size(); ++i) {
        const float on = smooth(.05f * float(i), .05f * float(i) + .18f, asked), ry = y + (8 + 34 * float(i)) * k;
        const bool mine = int(i) == talk.pick;
        if (mine)
            slab(left - 14 * k, ry - 21 * k, (t.width(t.words, replies[i].words) + 30 * k) * on, 31 * k, ink::Paper,
                 int(i) + 50);
        t.text(t.words, left + (1 - on) * -14 * k, ry, replies[i].words, (mine ? ink::Night : ink::Paper).fade(on));
    }
    const float foot = Y - 20 * k;
    if (!talk.chat.about.empty())
        t.text(t.small, left, foot, talk.chat.about, ink::Hot.fade(in));
    keys(left + wide, foot,
         asks ? Keycaps{{"Up", ""}, {"Down", "choose"}, {"F", "say it"}, {"Esc", "walk off"}}
              : Keycaps{{"F", talk.said() ? "go on" : "the rest"}, {"Esc", "walk off"}},
         1, .85f * in);
    used.push_back({"talk", 0, top - 15 * k, X, Y - top + 15 * k});
}
