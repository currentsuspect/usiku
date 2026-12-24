// Every line of the menu does what it says, and Esc always leads back to where you came from. No window needed.
#include "app/menu.hpp"

#include <cstdio>
using Page = Menu::Page;
using Ask = Menu::Ask;
using Key = Menu::Key;
int bad = 0;
void want(bool ok, const char* what) {
    if (!ok) {
        ++bad;
        printf("FAIL  %s\n", what);
    }
}
Ask choose(Menu& m, Game& g, Page from, int line) {
    m.show(from);
    for (int i = 0; i < line; ++i)
        m.key(Key::Down, g);
    return m.key(Key::Enter, g);
}
int main() {
    static World w;
    Game g(w);
    Menu m;
    struct Line {
        Page from;
        int line;
        Page to;
        Ask ask;
    };
    const Line idle[] = {{Page::Main, 0, Page::None, Ask::Drive},        {Page::Main, 1, Page::None, Ask::First},
                         {Page::Main, 2, Page::None, Ask::Tape},         {Page::Main, 3, Page::Races, Ask::Nothing},
                         {Page::Main, 4, Page::Dares, Ask::Nothing},     {Page::Main, 5, Page::Tapes, Ask::Nothing},
                         {Page::Main, 6, Page::Yard, Ask::Nothing},      {Page::Main, 7, Page::Settings, Ask::Nothing},
                         {Page::Main, 8, Page::Main, Ask::Quit},         {Page::Pause, 0, Page::None, Ask::Nothing},
                         {Page::Pause, 1, Page::Races, Ask::Nothing},    {Page::Pause, 2, Page::Dares, Ask::Nothing},
                         {Page::Pause, 3, Page::Tapes, Ask::Nothing},    {Page::Pause, 4, Page::Yard, Ask::Nothing},
                         {Page::Pause, 5, Page::Settings, Ask::Nothing}, {Page::Pause, 6, Page::Main, Ask::Home}};
    const Line racing[] = {{Page::Pause, 0, Page::None, Ask::Nothing},
                           {Page::Pause, 1, Page::None, Ask::Again},
                           {Page::Pause, 2, Page::Settings, Ask::Nothing},
                           {Page::Pause, 3, Page::Main, Ask::Home}};
    const Line working[] = {{Page::Pause, 0, Page::None, Ask::Nothing},
                            {Page::Pause, 1, Page::Settings, Ask::Nothing},
                            {Page::Pause, 2, Page::Main, Ask::Home}};
    auto walk = [&](const Line& l) {
        const Ask a = choose(m, g, l.from, l.line);
        const bool ok = a == l.ask && m.page == l.to;
        if (!ok)
            printf("  page %d line %d: went to %d asking %d, wanted %d asking %d\n", int(l.from), l.line, int(m.page),
                   int(a), int(l.to), int(l.ask));
        want(ok, "a line goes where it says");
        const bool sub = m.page != Page::None && m.page != Page::Main;
        if (sub) {
            m.key(Key::Back, g);
            want(m.page == l.from, "Esc leads back to where you were");
        }
    };
    const Line fresh[] = {{Page::Main, 0, Page::None, Ask::First},
                          {Page::Main, 1, Page::Settings, Ask::Nothing},
                          {Page::Main, 2, Page::Main, Ask::Quit}};
    for (const Line& l : fresh)
        walk(l);
    g.me.rep = 1;
    for (const Line& l : idle)
        walk(l);
    g.drive();
    g.work.offer = &jobs()[0];
    g.accept(true); // on a job there are no other races to look at, and no way out but through
    want(g.busy(), "a job keeps you busy");
    for (const Line& l : working)
        walk(l);
    g.home();
    want(!g.busy(), "at home you are free");
    // Buying takes the money once, and never on credit
    g.me.money = g.me.price(Part::Engine);
    want(choose(m, g, Page::Garage, 0) == Ask::Changed && g.me.money == 0 && g.me.mine().parts[0] == 1,
         "a part can be bought");
    want(m.key(Key::Enter, g) == Ask::Nothing && g.me.mine().parts[0] == 1 && g.me.money == 0,
         "nothing is sold on credit");
    // The yard: another car, a repair that is paid for once, and the way on to the parts
    want(choose(m, g, Page::Yard, 1) == Ask::Nothing && m.page == Page::Garage, "a sound car has nothing to mend");
    want(m.key(Key::Back, g) == Ask::Nothing && m.page == Page::Yard, "Esc leads from the parts back to the yard");
    want(choose(m, g, Page::Yard, 0) == Ask::Nothing, "one car is one car");
    g.me.cars.push_back({.model = Model::Kifaru});
    want(choose(m, g, Page::Yard, 0) == Ask::Changed && g.me.mine().model == Model::Kifaru && g.car.s.mass > 1300,
         "you can take the other car");
    g.me.mine().wear.bend = .5f;
    g.refit();
    g.me.money = 0;
    want(choose(m, g, Page::Yard, 1) == Ask::Nothing && g.me.mine().wear.bend > 0, "nobody mends for nothing");
    const long cost = repairs(g.me.mine())[0].cost;
    g.me.money = cost;
    want(choose(m, g, Page::Yard, 1) == Ask::Changed && g.me.money == 0 && g.me.mine().wear.bend == 0 &&
             g.car.s.pull == 0 && g.me.mine().book.back().what == ::Line::What::Mended,
         "a repair is paid, done and written down");
    // Neon is earned, not bought
    want(choose(m, g, Page::Garage, kParts + 1) == Ask::Nothing && !g.me.neon, "no neon without the stars");
    for (int i = 0; i < 2; ++i)
        g.me.dares[g.dares.all[size_t(i)].id] = 999;
    want(choose(m, g, Page::Garage, kParts + 1) == Ask::Changed && g.me.neon == 1, "with them it lights up");
    // A closed race stays closed, an open one starts
    want(choose(m, g, Page::Races, 0) == Ask::Race && m.chosen == &events()[0], "an open race starts");
    want(choose(m, g, Page::Races, int(events().size()) - 1) == Ask::Nothing && m.page == Page::Races,
         "a closed race does not");
    // Every page can be run through in both directions without falling off
    for (Page p :
         {Page::Main, Page::Races, Page::Garage, Page::Settings, Page::Pause, Page::Tapes, Page::Dares, Page::Yard}) {
        m.show(p);
        for (int i = 0; i < 40; ++i)
            m.key(i % 3 ? Key::Down : Key::Up, g);
        want(m.page == p, "moving about does not leave the page");
    }
    g.enter(events()[0]);
    for (const Line& l : racing)
        walk(l);
    puts(bad ? "the menu is lost" : "the menu knows its way");
    return bad != 0;
}
