#include "app/menu.hpp"
void Menu::show(Page p) {
    if (p == Page::Races || p == Page::Garage || p == Page::Settings)
        before = page;
    page = p;
    pick = 0;
    age = 0;
    said = 9;
}
std::vector<std::string> Menu::lines(const Game& g) const {
    switch (page) {
    case Page::Main:
        return {"Drive", "Races", "Garage", "Settings", "Leave"};
    case Page::Pause:
        return g.race ? std::vector<std::string>{"Keep going", "Start again", "Drop out", "Settings", "Main menu"}
                      : std::vector<std::string>{"Keep driving", "Races", "Garage", "Settings", "Main menu"};
    case Page::Result:
        return {"Back to the road", "Race again", "Garage"};
    default:
        return {};
    }
}
int Menu::count(const Game& g) const {
    return page == Page::Races      ? int(events().size())
           : page == Page::Garage   ? kParts + 1
           : page == Page::Settings ? 4
                                    : int(lines(g).size());
}
Menu::Ask Menu::key(Key k, Game& g) {
    const int n = std::max(1, count(g));
    if (k == Key::Up || k == Key::Down) {
        pick = (pick + (k == Key::Down ? 1 : n - 1)) % n;
        return Ask::Nothing;
    }
    if (k == Key::Back) {
        if (page == Page::Pause) {
            show(Page::None);
            return Ask::Nothing;
        }
        if (page == Page::Result) {
            show(Page::None);
            return Ask::Leave;
        }
        if (page != Page::Main)
            show(before);
        return Ask::Nothing;
    }
    const int way = k == Key::Left ? -1 : 1;
    if (page == Page::Settings) {
        Career& c = g.me;
        if (pick == 0)
            c.quality = std::clamp(c.quality + way, 0, 2);
        else if (pick == 1)
            c.volume = std::clamp(c.volume + way, 0, 10);
        else if (pick == 2)
            g.hands.automatic = c.automatic = !c.automatic;
        else
            c.fullscreen = !c.fullscreen;
        return Ask::Changed;
    }
    if (page == Page::Garage) {
        if (pick == kParts) {
            g.me.hue = std::fmod(g.me.hue + float(way) * .2617994f + 6.2831853f, 6.2831853f);
            return Ask::Changed;
        }
        if (k != Key::Enter)
            return Ask::Nothing;
        const Part p = Part(pick);
        if (!g.me.price(p))
            tell("That is as good as it gets.");
        else if (g.me.buy(p)) {
            g.refit();
            tell("Fitted.");
            return Ask::Changed;
        } else
            tell("KES " + Hud::money(g.me.price(p) - g.me.money) + " short.");
        return Ask::Nothing;
    }
    if (k != Key::Enter)
        return Ask::Nothing;
    if (page == Page::Races) {
        const Event& e = events()[size_t(pick)];
        if (!g.open(e)) {
            tell("Opens at level " + std::to_string(e.level) + ".");
            return Ask::Nothing;
        }
        chosen = &e;
        show(Page::None);
        return Ask::Race;
    }
    const int p = pick;
    if (page == Page::Main) {
        if (p == 0) {
            show(Page::None);
            return Ask::Drive;
        }
        if (p == 4)
            return Ask::Quit;
        show(p == 1 ? Page::Races : p == 2 ? Page::Garage : Page::Settings);
        return Ask::Nothing;
    }
    if (page == Page::Pause) {
        if (p == 3)
            show(Page::Settings);
        else if (p == 4) {
            show(Page::Main);
            return Ask::Home;
        } else if (p == 0)
            show(Page::None);
        else if (g.race) {
            show(Page::None);
            return p == 1 ? Ask::Again : Ask::Leave;
        } else
            show(p == 1 ? Page::Races : Page::Garage);
        return Ask::Nothing;
    }
    if (page == Page::Result) {
        if (p == 2) {
            show(Page::Main);
            show(Page::Garage);
            return Ask::Home;
        }
        show(Page::None);
        return p == 1 ? Ask::Again : Ask::Leave;
    }
    return Ask::Nothing;
}
void Menu::draw(Hud& h, const Game& g, float dt) {
    age += dt;
    said += dt;
    slide += (float(pick) - slide) * (1 - std::exp(-dt * 18));
    if (page == Page::None)
        return;
    const float k = h.k, in = smooth(0, .25f, age);
    Text& t = h.t;
    // Words need a quiet ground: the picture stays bright on the right and falls into night on the left
    const float wide = page == Page::Races || page == Page::Result ? h.X : h.X * .62f;
    const bool page2 = page == Page::Races || page == Page::Result;
    const float dark = (page == Page::Races ? .86f : page == Page::Result ? .70f : .88f) * in;
    auto put = [&](float x, float y, float a) {
        t.s.v.push_back({x, y, -1, -1, {ink::Night.c[0], ink::Night.c[1], ink::Night.c[2], a}});
    };
    for (int b = 0; b < 8; ++b) {
        const float a0 = float(b) / 8, a1 = float(b + 1) / 8, d0 = dark * (page2 ? 1 : 1 - a0 * a0 * (3 - 2 * a0)),
                    d1 = dark * (page2 ? 1 : 1 - a1 * a1 * (3 - 2 * a1));
        put(wide * a0, 0, d0);
        put(wide * a1, 0, d1);
        put(wide * a1, h.Y, d1);
        put(wide * a0, 0, d0);
        put(wide * a1, h.Y, d1);
        put(wide * a0, h.Y, d0);
    }
    const float x = 72 * k;
    if (page == Page::Races)
        races(h, g);
    else if (page == Page::Garage)
        garage(h, g);
    else if (page == Page::Settings)
        settings(h, g);
    else {
        const auto all = lines(g);
        float y = h.Y * .46f;
        if (page == Page::Main) {
            t.text(t.big, x, h.Y * .27f, "", ink::Paper);
            t.text(t.title, x, h.Y * .25f, "Usiku", ink::Paper);
            t.text(t.small, x, h.Y * .25f + 30 * k,
                   "KES " + Hud::money(g.me.money) + "    Level " + std::to_string(g.me.level()) + "    " +
                       Hud::money(long(g.me.km)) + " km",
                   ink::Dim);
        } else if (page == Page::Pause) {
            t.text(t.title, x, h.Y * .25f, "Paused", ink::Paper);
            if (g.race)
                t.text(t.small, x, h.Y * .25f + 30 * k, g.race->event.name, ink::Dim);
        } else {
            result(h, g);
            y = h.Y * .72f;
        }
        const float row = 44 * k;
        h.slab(x - 26 * k, y - 25 * k + slide * row, 9 * k, 28 * k, ink::Hot.fade(in));
        for (size_t i = 0; i < all.size(); ++i)
            t.text(t.mid, x, y + float(i) * row, all[i], int(i) == pick ? ink::Paper : ink::Dim);
    }
    if (said < 2.5f)
        t.text(t.small, x, h.Y - 66 * k, say, ink::Hot.fade(1 - smooth(1.8f, 2.5f, said)));
    t.text(t.small, x, h.Y - 36 * k,
           page == Page::Garage || page == Page::Settings
               ? "Arrows to choose and change. Enter to accept. Esc to go back."
               : "Arrows to choose. Enter to accept. Esc to go back.",
           ink::Dim.fade(.7f));
}
void Menu::races(Hud& h, const Game& g) {
    const float k = h.k, x = 72 * k, row = 38 * k, top = h.Y * .24f;
    Text& t = h.t;
    t.text(t.title, x, h.Y * .14f, "Races", ink::Paper);
    const int n = int(events().size());
    h.slab(x - 26 * k, top - 20 * k + slide * row, 8 * k, 24 * k, ink::Hot);
    for (int i = 0; i < n; ++i) {
        const Event& e = events()[size_t(i)];
        const bool open = g.open(e);
        const float y = top + float(i) * row;
        t.text(t.mid, x, y, e.name, i == pick ? (open ? ink::Paper : ink::Dim) : open ? ink::Dim : ink::Faint);
        const auto had = g.me.results.find(e.id);
        const std::string note = !open                       ? "Level " + std::to_string(e.level)
                                 : had == g.me.results.end() ? ""
                                 : had->second.place == 1    ? "Won"
                                                             : "Done";
        t.text(t.small, x + 400 * k, y, note, note == "Won" ? ink::Teal : ink::Dim, 1);
    }
    const Event& e = events()[size_t(pick)];
    if (routed != pick) { // worked out once per race looked at
        route = raceRoute(g.world, e);
        routed = pick;
    }
    const float rx = x + 470 * k, wide = h.X - rx - 60 * k, tall = h.Y * .46f;
    h.chart(g.world, route, rx, 60 * k, wide, tall);
    float y = 60 * k + tall + 50 * k;
    t.text(t.mid, rx, y, e.name, ink::Paper);
    t.text(t.small, rx, y += 28 * k, e.tale, ink::Dim);
    char b[96];
    const float km = route.length() * float(route.loop ? e.laps : 1) / 1000;
    snprintf(b, sizeof b, "%s    %.1f km%s", kindName(e.kind), double(km),
             e.rivals ? (e.rivals == 1 ? "    1 rival" : ("    " + std::to_string(e.rivals) + " rivals").c_str()) : "");
    t.text(t.small, rx, y += 34 * k, b, ink::Paper);
    t.text(t.small, rx, y += 26 * k, "Winner takes KES " + Hud::money(e.prize), ink::Hot);
    const auto had = g.me.results.find(e.id);
    if (had != g.me.results.end() && had->second.time > 0)
        t.text(t.small, rx, y += 26 * k, "Your best: " + h.clock(had->second.time), ink::Dim);
}
void Menu::garage(Hud& h, const Game& g) {
    const float k = h.k, x = 72 * k, row = 52 * k, top = h.Y * .28f;
    Text& t = h.t;
    t.text(t.title, x, h.Y * .14f, "Garage", ink::Paper);
    t.text(t.small, x, h.Y * .14f + 30 * k,
           "KES " + Hud::money(g.me.money) + "    Rating " + std::to_string(int(g.me.rating())), ink::Dim);
    h.slab(x - 26 * k, top - 20 * k + slide * row, 8 * k, 30 * k, ink::Hot);
    for (int i = 0; i <= kParts; ++i) {
        const float y = top + float(i) * row;
        const Ink c = i == pick ? ink::Paper : ink::Dim;
        if (i == kParts) {
            t.text(t.mid, x, y, "Paint", c);
            t.text(t.small, x + 200 * k, y, i == pick ? "Left and right to change it" : "", ink::Dim);
            continue;
        }
        const PartInfo& p = info(Part(i));
        t.text(t.mid, x, y, p.name, c);
        for (int s = 0; s < kTop; ++s)
            h.slab(x + 200 * k + float(s) * 21 * k, y - 15 * k, 15 * k, 13 * k,
                   s < g.me.parts[size_t(i)] ? ink::Hot : ink::Faint);
        const long cost = g.me.price(Part(i));
        t.text(t.small, x + 350 * k, y, cost ? "KES " + Hud::money(cost) : "Done",
               cost && cost <= g.me.money ? ink::Paper : ink::Dim);
        if (i == pick)
            t.text(t.small, x, y + 19 * k, p.does, ink::Dim);
    }
}
void Menu::settings(Hud& h, const Game& g) {
    const float k = h.k, x = 72 * k, row = 48 * k, top = h.Y * .32f;
    Text& t = h.t;
    const Career& c = g.me;
    t.text(t.title, x, h.Y * .20f, "Settings", ink::Paper);
    const char* pic[] = {"Light", "Balanced", "Rich"};
    const std::pair<std::string, std::string> all[] = {{"Picture", pic[c.quality]},
                                                       {"Sound", std::to_string(c.volume * 10) + "%"},
                                                       {"Gears", c.automatic ? "Automatic" : "By hand"},
                                                       {"Screen", c.fullscreen ? "Whole screen" : "Window"}};
    h.slab(x - 26 * k, top - 20 * k + slide * row, 8 * k, 24 * k, ink::Hot);
    for (int i = 0; i < 4; ++i) {
        t.text(t.mid, x, top + float(i) * row, all[i].first, i == pick ? ink::Paper : ink::Dim);
        t.text(t.mid, x + 200 * k, top + float(i) * row, all[i].second, i == pick ? ink::Hot : ink::Dim);
    }
    if (pick == 0)
        t.text(t.small, x, top + 4 * row, "Rich smooths edges better, from the next time the game starts.", ink::Dim);
}
void Menu::result(Hud& h, const Game& g) {
    if (!g.race)
        return;
    const Race& r = *g.race;
    const float k = h.k, x = 72 * k;
    Text& t = h.t;
    const bool home = r.all[0].time > 0;
    static const char* order[] = {"First", "Second", "Third", "Fourth", "Fifth", "Sixth"};
    const Kind kind = r.event.kind;
    const std::string head = !home                                        ? "Out of time"
                             : kind == Kind::Clock || kind == Kind::Drift ? (r.won() ? "Done it" : "Not this time")
                                                                          : order[std::clamp(r.place() - 1, 0, 5)];
    t.text(t.small, x, h.Y * .16f, r.event.name, ink::Dim);
    t.text(t.title, x, h.Y * .16f + 62 * k, head, r.won() ? ink::Hot : ink::Paper);
    float y = h.Y * .16f + 104 * k;
    auto say2 = [&](const std::string& a, const std::string& b, const Ink& c) {
        t.text(t.small, x, y, a, ink::Dim);
        t.text(t.small, x + 220 * k, y, b, c, 1);
        y += 26 * k;
    };
    if (home)
        say2(kind == Kind::Clock ? "Time, against " + h.clock(r.target) : "Time", h.clock(r.all[0].time), ink::Paper);
    if (kind == Kind::Drift)
        say2("Points, of " + std::to_string(int(r.target)), std::to_string(int(r.score)), ink::Paper);
    // Money counts up, because it should feel like money
    const float up = smooth(.3f, 1.5f, age);
    say2("Money", "KES " + Hud::money(long(float(g.won) * up)), ink::Paper);
    say2("Name", "+" + std::to_string(int(float(g.wonRep) * up)), ink::Paper);
    if (g.me.level() > g.levelBefore)
        t.text(t.small, x, y + 6 * k, "Level " + std::to_string(g.me.level()) + ". New races are open.", ink::Teal);
    else if (g.best)
        t.text(t.small, x, y + 6 * k, "Your best so far.", ink::Teal);
    if (r.rivals.empty())
        return;
    std::vector<std::pair<float, std::string>> board; // home first, then whoever is furthest along
    for (size_t n = 0; n < r.all.size(); ++n)
        board.push_back({r.all[n].time > 0 ? r.all[n].time : 1e6f - r.all[n].done, n ? r.rivals[n - 1]->name : "You"});
    std::sort(board.begin(), board.end());
    const float bx = h.X * .56f;
    float by = h.Y * .16f + 62 * k;
    for (size_t n = 0; n < board.size(); ++n, by += 34 * k) {
        const Ink c = board[n].second == "You" ? ink::Hot : ink::Paper;
        t.text(t.mid, bx, by, std::to_string(n + 1), ink::Dim);
        t.text(t.mid, bx + 44 * k, by, board[n].second, c);
        t.text(t.small, bx + 380 * k, by, board[n].first < 9e5f ? h.clock(board[n].first) : "still out there", ink::Dim,
               1);
    }
}
