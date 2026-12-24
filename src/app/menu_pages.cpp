// What each page of the menu looks like. What the keys do is in menu.cpp.
#include "app/icons.hpp"
#include "app/menu.hpp"
namespace {
const Ink kOnPaper{{.03f, .025f, .04f, 1}}, kQuiet{{.03f, .025f, .04f, .62f}};
Ink body(int hue) { // cassette shells, one colour to a region
    static const Ink all[] = {ink::Rose, ink::Hot, ink::Teal, {{.98f, .77f, .28f, 1}}, {{.62f, .50f, .98f, 1}}};
    return all[hue % 5];
}
const char* ordinal(int place) {
    static const char* all[] = {"1st", "2nd", "3rd", "4th", "5th", "6th"};
    return all[std::clamp(place - 1, 0, 5)];
}
/// The hue the car's paint is turned by, applied to one colour, the same sum the paint shader does.
Ink turned(const Ink& c, float hue) {
    const float s = std::sin(hue), k = std::cos(hue), w = .57735f;
    const float r = c.c[0] * c.c[0], g = c.c[1] * c.c[1], b = c.c[2] * c.c[2],
                e = w * w * (r + g + b) * (1 - k); // in light, not in screen values
    auto out = [](float v) { return std::sqrt(clamp01(v)); };
    return {{out(r * k + w * (b - g) * s + e), out(g * k + w * (r - b) * s + e), out(b * k + w * (g - r) * s + e), 1}};
}
} // namespace
void Menu::draw(Hud& h, const Game& g, float dt) {
    age += dt;
    said += dt;
    come += (1 - come) * (1 - std::exp(-dt * 10));
    slide += (float(pick) - slide) * (1 - std::exp(-dt * 22));
    if (page == Page::None)
        return;
    const float k = h.k;
    h.wall(age, page == Page::Races || page == Page::Tapes || page == Page::Dares);
    h.purse(g.me, age);
    switch (page) {
    case Page::Races:
        races(h, g);
        break;
    case Page::Garage:
        garage(h, g);
        break;
    case Page::Yard:
        yard(h, g);
        break;
    case Page::Settings:
        settings(h, g);
        break;
    case Page::Dares:
        dares(h, g);
        break;
    case Page::Tapes:
        tapes(h, g);
        break;
    default:
        list(h, g);
    }
    Text& t = h.t;
    if (said < 2.5f) {
        const float a = 1 - smooth(1.9f, 2.5f, said), w = t.width(t.mid, say) + 48 * k;
        h.slab((h.X - w) / 2, 24 * k, w, 44 * k, ink::Hot.fade(a));
        t.text(t.mid, h.X / 2 + 5 * k, 56 * k, say, kOnPaper.fade(a), .5f);
    }
    const float y = h.Y - 34 * k, a = h.arrive(10, age);
    const char* back = page == Page::Pause ? "drive on" : "back";
    if (page == Page::Main)
        h.keys(kLeft * k, y, {{"Up", ""}, {"Down", "choose"}, {"Enter", "accept"}}, 0, a);
    else if (page == Page::Settings)
        h.keys(kLeft * k, y, {{"Left", ""}, {"Right", "change"}, {"Esc", back}}, 0, a);
    else if (page == Page::Garage)
        h.keys(kLeft * k, y,
               pick >= kParts ? Keycaps{{"Left", ""}, {"Right", "turn the colour"}, {"Esc", back}}
                              : Keycaps{{"Enter", "fit it"}, {"Esc", back}},
               0, a);
    else if (page == Page::Yard)
        h.keys(kLeft * k, y,
               pick ? Keycaps{{"Enter", pick < count(g) - 1 ? "mend it" : "look"}, {"Esc", back}}
                    : Keycaps{{"Left", ""}, {"Right", "another car"}, {"Esc", back}},
               0, a);
    else if (page == Page::Tapes || page == Page::Dares)
        h.keys(kLeft * k, y, {{"Up", ""}, {"Down", "look through"}, {"Esc", back}}, 0, a);
    else
        h.keys(kLeft * k, y, {{"Enter", page == Page::Races ? "race" : "accept"}, {"Esc", back}}, 0, a);
}
/// One line of any list: a sign, its name, and something to say at the far end.
void Menu::line(Hud& h, int i, float y, float wide, int sign, const std::string& name, const std::string& note,
                const Ink& c, const Ink& noted) {
    const float k = h.k, in = h.arrive(i, age), x = kLeft * k - (1 - in) * 40 * k;
    const bool me = i == pick;
    Text& t = h.t;
    if (sign >= 0)
        icon(h, Icon(sign), x + 10 * k, y - 10 * k, 21 * k, (me ? kOnPaper : c).fade(in));
    t.text(t.mid, x + (sign >= 0 ? 36 : 0) * k, y, name, (me ? kOnPaper : c).fade(in));
    if (!note.empty())
        t.text(t.small, x + wide * k, y - 3 * k, note, (me ? kQuiet : noted).fade(in), 1);
}
void Menu::list(Hud& h, const Game& g) {
    const float k = h.k, x = kLeft * k, row = 48 * k;
    Text& t = h.t;
    const auto all = lines(g);
    const float y = h.Y * .42f;
    if (page == Page::Main)
        h.sign(x, 172 * k, "USIKU", ink::Hot, age);
    else {
        h.sign(x, 172 * k, "Paused", ink::Hot, age);
        if (g.race)
            t.text(t.small, x, 222 * k, g.race->event.name, ink::Dim);
    }
    h.paper(x, y - 32 * k + slide * row, 330 * k, 42 * k, age);
    for (size_t i = 0; i < all.size(); ++i)
        line(h, int(i), y + float(i) * row, 300, -1, all[i], "", ink::Paper, ink::Dim);
    // What waits behind the chosen line, so the page is worth reading twice
    std::string about;
    const std::string& at = all[size_t(pick)];
    int won = 0, open = 0;
    const Event* next = nullptr;
    for (const Event& e : events()) {
        const auto had = g.me.results.find(e.id);
        const bool mine = had != g.me.results.end() && had->second.place == 1;
        won += mine;
        open += g.open(e);
        if (!next && !mine && g.open(e))
            next = &e;
    }
    if (at == "Drive" || at == "Keep driving")
        about = std::string(g.world.placeName(g.car.pos.x, g.car.pos.z)) + ". " + Hud::money(long(g.me.km)) +
                " km behind you.";
    else if (at == "First night")
        about = "The whole of it, about twenty minutes.";
    else if (at == "The first tape")
        about = "The same night, from the drive to the back of the shops.";
    else if (at == "Races")
        about = std::to_string(open) + " open, " + std::to_string(won) + " won.";
    else if (at == "Dares")
        about = std::to_string(g.dares.stars(g.me)) + " of " + std::to_string(g.dares.most()) + " stars.";
    else if (at == "Tapes")
        about = std::to_string(g.tapes.found(g.me)) + " of " + std::to_string(g.tapes.count()) + " found.";
    else if (at == "Garage")
        about = std::string(info(g.me.mine().model).name) + ". " + g.me.mine().wear.words() + ".";
    else if (at == "Leave" || at == "Main menu")
        about = page == Page::Pause && g.busy() ? "You'll have to start this one again." : "Everything is saved.";
    t.text(t.small, x, y + float(all.size()) * row + 4 * k, about, ink::Dim.fade(h.arrive(int(all.size()), age)));
    if ((page == Page::Pause && g.busy()) || !next || g.me.fresh())
        return;
    // Always one good reason to go out again
    const float in = h.arrive(8, age), nx = h.X - 48 * k, ny = h.Y - 78 * k;
    h.shade(nx - 150 * k, ny + 8 * k, 330 * k, 86 * k, .88f * in);
    const float w = t.width(t.mid, next->name);
    icon(h, iconOf(next->kind), nx - w - 26 * k, ny - 10 * k, 26 * k, ink::Hot.fade(in));
    t.text(t.small, nx, ny - 34 * k, "Next", ink::Dim.fade(in), 1);
    t.text(t.mid, nx, ny, next->name, ink::Paper.fade(in), 1);
    t.text(t.small, nx, ny + 26 * k, "Winner takes KES " + Hud::money(next->prize), ink::Hot.fade(in), 1);
}
void Menu::races(Hud& h, const Game& g) {
    const float k = h.k, x = kLeft * k, row = 37 * k, top = 190 * k;
    Text& t = h.t;
    h.sign(x, 106 * k, "Races", ink::Hot, age);
    h.paper(x, top - 28 * k + slide * row, 430 * k, 36 * k, age);
    for (int i = 0; i < int(events().size()); ++i) {
        const Event& e = events()[size_t(i)];
        const bool open = g.open(e);
        const auto had = g.me.results.find(e.id);
        const bool been = had != g.me.results.end() && had->second.place > 0, won = been && had->second.place == 1;
        const bool judged = e.kind == Kind::Clock || e.kind == Kind::Drift; // nobody else to come second to
        const std::string note = !open    ? "Level " + std::to_string(e.level)
                                 : !been  ? ""
                                 : judged ? (won ? "Done it" : "Not yet")
                                          : ordinal(had->second.place);
        line(h, i, top + float(i) * row, 392, int(open ? iconOf(e.kind) : Icon::Lock), e.name, note,
             open ? ink::Paper : ink::Dim.fade(.75f), won ? ink::Hot : ink::Dim);
    }
    const Event& e = events()[size_t(pick)];
    if (routed != pick) { // worked out once per race looked at
        route = raceRoute(g.world, e);
        routed = pick;
        come = 0;
    }
    const float rx = h.X * .56f, wide = h.X - rx - 48 * k, a = come, tall = h.Y * .42f, y0 = 118 * k;
    h.chart(g.world, route, rx, y0, wide, tall);
    float y = y0 + tall + 56 * k;
    t.text(t.title, rx, y, e.name, ink::Paper.fade(a));
    t.text(t.small, rx, y += 30 * k, e.tale, ink::Dim.fade(a));
    char far[24];
    snprintf(far, sizeof far, "%.1f km", double(route.length() * float(route.loop ? e.laps : 1) / 1000));
    y += 44 * k;
    const float step = std::min(158 * k, wide / 4);
    h.stat(rx, y, kindName(e.kind), far, ink::Paper, a);
    h.stat(rx + step, y, "Against",
           e.kind == Kind::Clock ? "Clock"
           : e.rivals            ? std::to_string(e.rivals)
                                 : "Nobody",
           ink::Paper, a);
    h.stat(rx + 2 * step, y, "Winner takes", Hud::money(e.prize), ink::Hot, a);
    const auto had = g.me.results.find(e.id);
    if (had != g.me.results.end() && had->second.time > 0)
        h.stat(rx + 3 * step, y, "Your best", h.clock(had->second.time), ink::Paper, a);
}
void Menu::garage(Hud& h, const Game& g) {
    const float k = h.k, x = kLeft * k, row = 49 * k, top = 200 * k;
    Text& t = h.t;
    h.sign(x, 106 * k, "Garage", ink::Hot, age);
    h.paper(x, top - 32 * k + slide * row, 430 * k, 44 * k, age);
    for (int i = 0; i <= kParts + 1; ++i) {
        const float y = top + float(i) * row, in = h.arrive(i, age);
        const bool me = i == pick;
        if (i > kParts) {
            const bool open = g.dares.stars(g.me) >= Dares::kNeon;
            line(h, i, y, 392, -1, "Neon", open ? (g.me.neon ? "" : "Off") : std::to_string(Dares::kNeon) + " stars",
                 open ? ink::Paper : ink::Dim, ink::Dim);
            const Ink glow[] = {ink::Faint, ink::Teal, ink::Rose, ink::Hot, ink::Violet};
            for (int s = 1; open && s < 5; ++s)
                h.slab(x + (184 + float(s - 1) * 30) * k, y - (s == g.me.neon ? 21 : 18) * k, 25 * k,
                       (s == g.me.neon ? 23 : 17) * k, glow[s].fade(in * (s == g.me.neon ? 1 : .55f)));
            continue;
        }
        if (i == kParts) {
            line(h, i, y, 392, -1, "Paint", "", ink::Paper, ink::Dim);
            for (int s = 0; s < 8; ++s) // the shades to either side of the one it wears
                h.slab(x + (184 + float(s) * 26) * k, y - 18 * k, 22 * k, 17 * k,
                       turned(ink::Hot, g.me.mine().hue + float(s) * .7853982f).fade(in * (s ? .8f : 1.f)));
            continue;
        }
        const long cost = g.me.price(Part(i));
        const bool can = cost && cost <= g.me.money;
        line(h, i, y, 392, -1, info(Part(i)).name, cost ? Hud::money(cost) : "Full", ink::Paper,
             can ? ink::Paper : ink::Dim);
        for (int s = 0; s < kTop; ++s) {
            const bool have = s < g.me.mine().parts[size_t(i)], next = me && cost && s == g.me.mine().parts[size_t(i)];
            const float blink = .35f + .30f * std::sin(age * 5);
            h.slab(x + (184 + float(s) * 21) * k, y - 16 * k, 15 * k, 13 * k,
                   (have   ? ink::Hot
                    : next ? ink::Hot.fade(blink)
                    : me   ? kOnPaper.fade(.20f)
                           : ink::Faint)
                       .fade(in));
        }
    }
    // The car in numbers, and what the chosen part would do to them
    Career then = g.me;
    if (pick < kParts && then.mine().parts[size_t(pick)] < kTop)
        ++then.mine().parts[size_t(pick)];
    const CarSpec a = g.me.spec(), b = then.spec(), stock = factory(g.me.mine().model);
    struct Row {
        const char* name;
        float now, next, lo, hi;
        std::string says;
    };
    auto whole = [](float v, const char* unit) { return Hud::money(long(v + .5f)) + unit; };
    auto times = [](float v) {
        char s[16];
        snprintf(s, sizeof s, "%.2f g", double(v));
        return std::string(s);
    };
    const Row rows[] = {
        {"Pull", a.torque, b.torque, 300, 800, whole(b.torque, " Nm")},
        {"Grip", a.muR, b.muR, 1.1f, 1.75f, times(b.muR)},
        {"Brakes", a.brake, b.brake, 5000, 10000, whole(100 * b.brake / stock.brake, "%")},
        {"Stiffness", a.kR, b.kR, 25000, 49000, whole(100 * b.kR / stock.kR, "%")},
        {"Rear lock", a.lsd, b.lsd, .3f, .72f, whole(100 * b.lsd, "%")},
        {"Weight", a.mass, b.mass, 1000, 1400, whole(b.mass, " kg")},
    };
    const float in = h.arrive(6, age), w = 190 * k, gx = h.X - 48 * k - 2 * w - 36 * k, gy = h.Y - 150 * k;
    h.shade(gx + w + 18 * k, gy + 40 * k, 400 * k, 140 * k, .90f * in);
    t.text(t.small, gx, gy - 26 * k,
           pick < kParts    ? info(Part(pick)).does
           : pick == kParts ? "Any colour. It costs nothing."
                            : "Light on the road, wherever you go.",
           ink::Paper.fade(in));
    for (int i = 0; i < 6; ++i) {
        const Row& r = rows[i];
        const float bx = gx + float(i % 2) * (w + 36 * k), by = gy + float(i / 2) * 40 * k + 6 * k;
        const bool better = std::fabs(r.next - r.now) > 1e-4f * std::fabs(r.now);
        t.text(t.small, bx, by, r.name, ink::Dim.fade(in));
        t.text(t.small, bx + w, by, r.says, (better ? ink::Hot : ink::Paper).fade(in), 1);
        const float n = clamp01((r.now - r.lo) / (r.hi - r.lo)), m = clamp01((r.next - r.lo) / (r.hi - r.lo));
        h.slab(bx, by + 8 * k, w, 5 * k, ink::Faint.fade(in));
        h.slab(bx, by + 8 * k, w * std::min(n, m), 5 * k, ink::Paper.fade(in));
        if (better)
            h.slab(bx + w * std::min(n, m), by + 8 * k, w * std::fabs(m - n), 5 * k, ink::Hot.fade(in));
    }
}
void Menu::settings(Hud& h, const Game& g) {
    const float k = h.k, x = kLeft * k, row = 56 * k, top = 230 * k;
    Text& t = h.t;
    const Career& c = g.me;
    h.sign(x, 106 * k, "Settings", ink::Hot, age);
    const char* pic[] = {"Light", "Balanced", "Rich"};
    struct Row {
        const char* name;
        std::string value;
        const char* about;
    };
    const Row all[] = {
        {"Picture", pic[c.quality], "How far off things are drawn in full. Rich sees the furthest."},
        {"Sound", c.volume ? std::to_string(c.volume * 10) + "%" : "Off", "Everything at once: engine, street, rain."},
        {"Gears", c.automatic ? "Automatic" : "By hand", "By hand, Q and E change down and up."},
        {"Screen", c.fullscreen ? "Whole screen" : "Window", "A window can sit beside other things."}};
    h.paper(x, top - 34 * k + slide * row, 430 * k, 48 * k, age);
    for (int i = 0; i < 4; ++i) {
        const float y = top + float(i) * row, in = h.arrive(i, age), mid = x + 290 * k;
        const bool me = i == pick;
        line(h, i, y, 392, -1, all[i].name, "", ink::Paper, ink::Dim);
        t.text(t.mid, mid, y, all[i].value, (me ? kOnPaper : ink::Dim).fade(in), .5f);
        if (me)
            for (float s : {-1.f, 1.f}) { // it can go both ways
                const float ax = mid + s * 106 * k, ay = y - 10 * k;
                h.quad({ax + s * 8 * k, ay, 0}, {ax - s * 3 * k, ay - 8 * k, 0}, {ax - s * 3 * k, ay + 8 * k, 0},
                       {ax - s * 3 * k, ay + 8 * k, 0}, ink::Hot);
            }
    }
    t.text(t.small, x, top + 4 * row + 6 * k, all[pick].about, ink::Dim.fade(h.arrive(5, age)));
}
/// Everything the road dares you to do, and what the stars are for.
void Menu::dares(Hud& h, const Game& g) {
    const float k = h.k, x = kLeft * k, row = 54 * k, top = 210 * k;
    Text& t = h.t;
    const char* names[] = {"Speed lines", "Bends", "Sights"};
    const Dares& all = g.dares;
    h.sign(x, 106 * k, "Dares", ink::Hot, age);
    h.paper(x, top - 33 * k + slide * row, 430 * k, 45 * k, age);
    for (int i = 0; i < 3; ++i) {
        int have = 0, of = 0;
        for (const Dare& d : all.all)
            if (int(d.kind) == i)
                have += all.stars(d, g.me), of += i == 2 ? 1 : 3;
        line(h, i, top + float(i) * row, 392,
             int(i == 0   ? Icon::Clock
                 : i == 1 ? Icon::Slide
                          : Icon::Find),
             names[i], std::to_string(have) + " of " + std::to_string(of), ink::Paper, ink::Dim);
    }
    const int stars = all.stars(g.me);
    const std::pair<int, const char*> kit[] = {{Dares::kNeon, "Neon under the car"},
                                               {Dares::kWheels, "Lit wheels"},
                                               {Dares::kFire, "Blue fire"},
                                               {all.most(), "KES 50,000"}};
    float y = top + 3 * row + 34 * k;
    int from = 0;
    for (int i = 0; i < 4; ++i) {
        const auto& [need, what] = kit[i];
        const float in = h.arrive(4 + i, age), share = clamp01(float(stars - from) / float(need - from));
        icon(h, Icon::Star, x + 10 * k, y - 6 * k, 20 * k, (stars >= need ? ink::Hot : ink::Dim).fade(in));
        t.text(t.small, x + 30 * k, y, std::to_string(need), (stars >= need ? ink::Hot : ink::Dim).fade(in));
        t.text(t.small, x + 70 * k, y, what, (stars >= need ? ink::Paper : ink::Dim).fade(in));
        h.slats(x + 252 * k, y - 11 * k, 140 * k, 10 * k, 10, share, ink::Hot, in);
        y += 38 * k;
        from = need;
    }
    if (routed != 200 + pick)
        routed = 200 + pick, come = 0;
    const float rx = h.X * .52f, right = h.X - 48 * k;
    int n = 0;
    for (const Dare& d : all.all) {
        if (int(d.kind) != pick)
            continue;
        const float a = clamp01(come * 1.6f - .05f * float(n)), ry = (150 + 45 * float(n)) * k, dx = (1 - a) * 40 * k;
        const int have = all.stars(d, g.me);
        const auto had = g.me.dares.find(d.id);
        const bool hidden = d.kind == Dare::Sight && !have;
        ++n;
        h.stars(rx + dx + 10 * k, ry - 7 * k, 19 * k, have, d.kind == Dare::Sight ? 1 : 3, ink::Hot, a);
        t.text(t.small, rx + dx + 78 * k, ry, hidden ? "Not seen yet" : d.name,
               (have || !hidden ? ink::Paper : ink::Dim).fade(a));
        t.text(t.small, right, ry,
               d.kind == Dare::Sight ? g.world.placeName(d.at.x, d.at.z)
                                     : (had == g.me.dares.end() ? "" : std::to_string(had->second) + "    ") +
                                           (have < 3 ? "next " + std::to_string(d.need[size_t(have)]) : "all three"),
               (have == 3 ? ink::Hot : ink::Dim).fade(a), 1);
    }
}
void Menu::tapes(Hud& h, const Game& g) {
    const float k = h.k, x = kLeft * k, row = 48 * k, top = 210 * k;
    Text& t = h.t;
    const auto places = regions(g);
    h.sign(x, 106 * k, "Tapes", ink::Hot, age);
    h.paper(x, top - 32 * k + slide * row, 430 * k, 42 * k, age);
    auto state = [&](const Tape& p) {
        const auto it = g.me.tapes.find(p.id);
        return it == g.me.tapes.end() ? 0 : it->second;
    };
    for (int i = 0; i < int(places.size()); ++i) {
        const float y = top + float(i) * row, in = h.arrive(i, age);
        line(h, i, y, 392, -1, places[size_t(i)], "", ink::Paper, ink::Dim);
        int n = 0;
        for (const Tape& p : g.tapes.all)
            if (!strcmp(p.region, places[size_t(i)])) {
                const int s = state(p);
                h.slab(x + (326 + float(n++) * 22) * k, y - 17 * k, 16 * k, 14 * k,
                       (s == 2   ? body(i)
                        : s == 1 ? body(i).fade(.40f)
                                 : (i == pick ? kOnPaper.fade(.20f) : ink::Faint))
                           .fade(in));
            }
    }
    t.text(t.small, x, top + float(places.size()) * row + 6 * k,
           std::to_string(g.tapes.found(g.me)) + " of " + std::to_string(g.tapes.count()) + " found",
           ink::Dim.fade(h.arrive(9, age)));
    if (routed != 100 + pick)
        routed = 100 + pick, come = 0;
    const float rx = h.X * .58f, w = 178 * k, step = 172 * k;
    int n = 0;
    for (const Tape& p : g.tapes.all) {
        if (strcmp(p.region, places[size_t(pick)]))
            continue;
        const float y = 200 * k + float(n) * step, a = clamp01(come * 1.5f - .25f * float(n));
        const float cx = rx + w / 2 + (1 - a) * 60 * k, tx = rx + w + 30 * k;
        const int s = state(p);
        ++n;
        if (s == 2) {
            h.cassette(cx, y, w, age * 1.5f, body(pick), a);
            t.text(t.mid, tx, y + 2 * k, p.title, ink::Paper.fade(a));
            t.text(t.small, tx, y + 28 * k, "Yours", body(pick).fade(a));
        } else { // an empty place on the shelf
            const float hh = w * .31f;
            for (int e = 0; e < 4; ++e) {
                const V3 c[] = {
                    {cx - w / 2, y - hh, 0}, {cx + w / 2, y - hh, 0}, {cx + w / 2, y + hh, 0}, {cx - w / 2, y + hh, 0}};
                h.line(c[e], c[(e + 1) % 4], .9f * k, (s ? body(pick) : ink::Dim.fade(.5f)).fade(a));
            }
            icon(h, Icon::Tape, cx, y, 30 * k, (s ? body(pick).fade(.8f) : ink::Faint.fade(1.6f)).fade(a));
            t.text(t.mid, tx, y + 2 * k, s ? "Heard of" : "Not found", (s ? ink::Paper : ink::Dim).fade(a));
            t.text(t.small, tx, y + 28 * k, s ? p.clue : "The radio crackles when one is close.", ink::Dim.fade(a));
        }
    }
}
