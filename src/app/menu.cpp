#include "app/menu.hpp"
void Menu::show(Page p) {
    if (p == Page::Races || (p == Page::Yard && page != Page::Garage) || p == Page::Settings || p == Page::Tapes ||
        p == Page::Dares)
        before = page;
    page = p;
    pick = 0;
    age = 0;
    said = 9;
}
std::vector<std::string> Menu::lines(const Game& g) const {
    switch (page) {
    case Page::Main:
        if (g.me.fresh()) // it begins there, and everything else comes after it
            return {"First night", "Settings", "Leave"};
        return {"Drive", "First night", "The first tape", "Races", "Dares", "Tapes", "Garage", "Settings", "Leave"};
    case Page::Pause:
        return g.race     ? std::vector<std::string>{"Keep going", "Start again", "Settings", "Main menu"}
               : g.busy() ? std::vector<std::string>{"Keep going", "Settings", "Main menu"} // finish what you started
                          : std::vector<std::string>{"Keep driving", "Races",    "Dares",    "Tapes",
                                                     "Garage",       "Settings", "Main menu"};
    default:
        return {};
    }
}
std::vector<const char*> Menu::regions(const Game& g) {
    std::vector<const char*> all;
    for (const Tape& p : g.tapes.all)
        if (all.empty() || strcmp(all.back(), p.region))
            all.push_back(p.region);
    return all;
}
int Menu::count(const Game& g) const {
    return page == Page::Races      ? int(events().size())
           : page == Page::Garage   ? kParts + 2
           : page == Page::Yard     ? int(repairs(g.me.mine()).size()) + 2
           : page == Page::Settings ? 4
           : page == Page::Dares    ? 3
           : page == Page::Tapes    ? int(regions(g).size())
                                    : int(lines(g).size());
}
Menu::Ask Menu::inYard(Key k, Game& g) {
    const std::vector<Repair> jobs = repairs(g.me.mine());
    if (pick == 0) { // the next car, either way
        const size_t n = g.me.cars.size();
        if (n < 2) {
            tell("It is the only one you have.");
            return Ask::Nothing;
        }
        g.take((g.me.driving + (k == Key::Left ? n - 1 : 1)) % n);
        return Ask::Changed;
    }
    if (k != Key::Enter)
        return Ask::Nothing;
    if (size_t(pick) > jobs.size()) {
        show(Page::Garage);
        return Ask::Nothing;
    }
    const Repair job = jobs[size_t(pick) - 1];
    if (!g.repair(job)) {
        tell("KES " + Hud::money(job.cost - g.me.money) + " short.");
        return Ask::Nothing;
    }
    tell(job.night ? "Ready in the morning. It is morning." : "Done.");
    pick = std::min(pick, count(g) - 1);
    return Ask::Changed;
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
        if (page != Page::Main)
            show(page == Page::Garage ? Page::Yard : before);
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
    if (page == Page::Yard)
        return inYard(k, g);
    if (page == Page::Garage) {
        if (pick == kParts) {
            g.me.mine().hue = std::fmod(g.me.mine().hue + float(way) * .2617994f + 6.2831853f, 6.2831853f);
            return Ask::Changed;
        }
        if (pick == kParts + 1) {
            if (g.dares.stars(g.me) < Dares::kNeon) {
                tell("Six stars from the dares, and it is yours.");
                return Ask::Nothing;
            }
            g.me.neon = (g.me.neon + way + 5) % 5;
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
    if (page == Page::Main || page == Page::Pause) { // by what the line says, so lines can come and go
        const std::string at = lines(g)[size_t(p)];
        for (auto& [name, to] : {std::pair{"Races", Page::Races},
                                 {"Dares", Page::Dares},
                                 {"Tapes", Page::Tapes},
                                 {"Garage", Page::Yard},
                                 {"Settings", Page::Settings}})
            if (at == name) {
                show(to);
                return Ask::Nothing;
            }
        if (at == "Leave")
            return Ask::Quit;
        if (at == "Main menu") {
            show(Page::Main);
            return Ask::Home;
        }
        if (at == "First night" || at == "The first tape") {
            show(Page::None);
            return at == "First night" ? Ask::First : Ask::Tape;
        }
        const bool pause = page == Page::Pause;
        show(Page::None);
        return at == "Start again" ? Ask::Again : pause ? Ask::Nothing : Ask::Drive;
    }
    return Ask::Nothing;
}
