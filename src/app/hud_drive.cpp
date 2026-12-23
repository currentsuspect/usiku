// The boards of somebody at the wheel: the purse, the place, the race, the dial and the map.
#include "app/hud.hpp"
#include "app/icons.hpp"
void Hud::driving(const Game& g, V3 heading, V3 at, V3 facing) {
    if (g.race && !raced)
        news.clear(); // nothing from before the race matters on the line
    raced = g.race != nullptr;
    listen(g);
    wallet(g);
    where(g, at);
    minimap(g, at, heading, facing);
    if (!g.foot.out())
        dial(g);
    if (g.race)
        racing(g);
    playing();
    if (g.slideShown > 40 && g.slideAge < 1.6f) {
        const float on = g.slideAge < .7f ? 1.f : 1 - (g.slideAge - .7f) / .9f;
        const std::string points = std::to_string(int(g.slideShown)),
                          angle = std::to_string(int(std::fabs(g.car.drift()) * 57.3f + .5f)) + " degrees";
        const Box b = board(Side::Low, "slide", 190 * k, 52 * k, ink::Hot, on);
        icon(*this, Icon::Slide, b.x + 12 * k, b.y + 26 * k, 28 * k, ink::Hot.fade(b.a));
        t.text(t.mid, b.x + 38 * k, b.y + 36 * k, points, ink::Hot.fade(b.a), 0, true);
        t.text(t.small, b.x + b.w, b.y + 33 * k, g.slideAge < .1f ? angle : "Slide", ink::Dim.fade(b.a), 1);
    }
    if (g.mode == Game::Mode::Drive) {
        law(g), dares(g), tapes(g);
        if (g.guide.on())
            turning(g);
        if (const Event* e = g.nearby())
            offer(g, *e);
        else if (g.again() && g.car.speed() < 45)
            advice("again", {{"Enter", "race it again"}}, ink::Hot, smooth(12, 11, g.finish.since));
        rival(g);
        if (g.doorstep() && !g.foot.out()) // on foot you ask her
            advice("home", {{"Enter", "see to your cars"}}, ink::Hot);
        // The first minute at the wheel says what the hands can do, and only then
        if (message > 0 && !g.guide.on() && !g.foot.out() && !g.nearby() && !g.rivalry.them) {
            message -= g.gas > 0 ? step : 0;
            const float a = std::min(1.f, message);
            if (message > 6)
                advice("keys", {{"WASD", "drive"}, {"Space", "handbrake"}, {"R", "back on the road"}, {"F", "get out"}},
                       ink::Teal, a);
            else
                advice("keys",
                       {{"M", "map"},
                        {"T", "radio"},
                        {"C", "camera"},
                        {"J L", "look round"},
                        {"B", "look back"},
                        {"Esc", "menu"}},
                       ink::Teal, a);
        }
    }
    const Race* r = g.race.get();
    if (r && r->stage == Race::Stage::Grid) {
        if (r->countdown < 3)
            count(r->countdown, r->countdown > 2 ? r->event.name : "");
    } else if (g.rivalry.state == Rivalry::State::Count)
        count(g.rivalry.left, std::string("To ") + g.rivalry.goal + ", first one there");
    else if (r && r->stage == Race::Stage::Running && r->time < .8f)
        sign(X / 2 - t.width(t.title, "Go") / 2, 207 * k, "Go", ink::Teal, r->time + .3f);
    else
        notice();
}
/// What you have, and how far the name has got. Money that comes in is seen coming in.
void Hud::wallet(const Game& g) {
    const float now = float(g.me.money);
    if (purseShown < 0)
        purseShown = purseWas = now;
    if (now != purseWas) {
        gained = (gainAge < 3 ? gained : 0) + long(now - purseWas);
        gainAge = 0;
        purseWas = now;
    }
    gainAge += step;
    purseShown = std::fabs(now - purseShown) < 1 ? now : purseShown + (now - purseShown) * (1 - std::exp(-step * 6));
    const int level = g.me.level();
    const float share =
        float(g.me.rep - Career::repFor(level)) / float(Career::repFor(level + 1) - Career::repFor(level));
    nameShown += (share - nameShown) * (1 - std::exp(-step * 5));
    const std::string purse = "KES " + money(long(purseShown + .5f)), rank = "Level " + std::to_string(level);
    const float pw = t.width(t.mid, purse, true), w = std::max(pw, 204 * k);
    const Box b = board(Side::Left, "purse", w, 70 * k, ink::Hot);
    t.text(t.mid, b.x, b.y + 34 * k, purse, ink::Paper.fade(b.a), 0, true);
    t.text(t.small, b.x, b.y + 58 * k, rank, ink::Dim.fade(b.a));
    const float rx = b.x + t.width(t.small, rank) + 12 * k;
    slats(rx, b.y + 47 * k, b.x + 204 * k - rx, 10 * k, 10, nameShown, ink::Teal, b.a);
    if (gained && gainAge < 3) { // it comes out from behind the board, and goes back
        const float in = smooth(0, .25f, gainAge) * smooth(3, 2.6f, gainAge);
        const Ink c = gained > 0 ? ink::Hot : ink::Red;
        const std::string s = (gained > 0 ? "+" : "-") + money(std::labs(gained));
        const float x = 44 * k + w + 46 * k - (1 - in) * 24 * k, gw = t.width(t.small, s) + 20 * k;
        slab(x, b.y + 12 * k, gw, 28 * k, c.fade(in));
        t.text(t.small, x + gw / 2, b.y + 31 * k, s, ink::Night.fade(in), .5f);
        used.push_back({"gain", 44 * k + w + 46 * k, b.y + 12 * k, gw + 8 * k, 28 * k});
    }
}
void Hud::where(const Game& g, V3 at) {
    const int minutes = int(g.sky.hour() * 60) / 10 * 10; // tens are enough: nobody here is in that much of a hurry
    char hour[8];
    snprintf(hour, sizeof hour, "%02d:%02d", minutes / 60 % 24, minutes % 60);
    const std::string name = g.world.placeName(at.x, at.z);
    const float hw = t.width(t.small, "00:00", true), w = t.width(t.small, name) + hw + 46 * k;
    const Box b = board(Side::Right, "where", w, 38 * k, ink::Violet);
    icon(*this, Icon::Spot, b.x + 6 * k, b.y + 19 * k, 17 * k, ink::Paper.fade(b.a));
    t.text(t.small, b.x + 24 * k, b.y + 25 * k, name, ink::Paper.fade(b.a));
    t.text(t.small, b.x + b.w, b.y + 25 * k, hour, ink::Dim.fade(b.a), 1, true);
}
/// A race that starts right here.
void Hud::offer(const Game& g, const Event& e) {
    const bool open = g.open(e);
    const std::string prize = open ? "KES " + money(e.prize) : "Opens at level " + std::to_string(e.level);
    const float key1 = keysWide({{"Enter", "race"}}), nw = t.width(t.mid, e.name), pw = t.width(t.small, prize),
                w = 40 * k + std::max(nw, pw) + (open ? 44 * k + key1 : 0);
    const Box b = board(Side::Foot, "offer", w, 70 * k, open ? ink::Hot : ink::Dim);
    icon(*this, open ? iconOf(e.kind) : Icon::Lock, b.x + 12 * k, b.y + 35 * k, 28 * k,
         (open ? ink::Hot : ink::Dim).fade(b.a));
    t.text(t.mid, b.x + 40 * k, b.y + 34 * k, e.name, ink::Paper.fade(b.a));
    t.text(t.small, b.x + 40 * k, b.y + 57 * k, prize, (open ? ink::Hot : ink::Dim).fade(b.a));
    if (open)
        keys(b.x + b.w - key1, b.y + 42 * k, {{"Enter", "race"}}, 0, b.a);
}
/// The next turn: which way, how far, onto what.
void Hud::turning(const Game& g) {
    const Guide::Turn& n = g.guide.next;
    const float soon = n.way && n.way != 2 ? smooth(160, 60, n.metres) : 0;
    const Icon sign = n.way == 2 ? Icon::Back : n.way < 0 ? Icon::Left : n.way > 0 ? Icon::Right : Icon::Ahead;
    char far[24];
    if (n.metres < 950)
        snprintf(far, sizeof far, "%d m", int(n.metres / 10 + .5f) * 10);
    else
        snprintf(far, sizeof far, "%.1f km", double(n.metres / 1000));
    const std::string what = n.way == 2 ? "Turn round" : far, onto = n.way && n.way != 2 ? n.onto : g.guide.name;
    const float w = std::min(420 * k, std::max({t.width(t.mid, what, true), t.width(t.small, onto), 120 * k}) + 60 * k);
    const Box b = board(Side::Top, "turn", w, 72 * k, mix(ink::Teal, ink::Hot, soon));
    slab(b.x - 4 * k, b.y + 12 * k, 44 * k, 44 * k, mix(ink::Teal, ink::Hot, soon).fade(b.a));
    icon(*this, sign, b.x + 18 * k, b.y + 34 * k, 28 * k, ink::Night.fade(b.a));
    t.text(t.mid, b.x + 60 * k, b.y + 34 * k, what, ink::Paper.fade(b.a), 0, true);
    t.text(t.small, b.x + 60 * k, b.y + 56 * k, onto, ink::Dim.fade(b.a));
}
/// Speed, gear and revs. The slats climb like a grandstand, and the gear lights up when it is time.
void Hud::dial(const Game& g) {
    const Box b = board(Side::Low, "dial", 292 * k, 128 * k, ink::Hot);
    const float rpm = g.car.rpm, red = g.car.s.redline, late = smooth(red - 900, red - 300, rpm), right = b.x + b.w;
    t.text(t.big, right - 82 * k, b.y + 78 * k, std::to_string(int(g.car.speed() * 3.6f + .5f)), ink::Paper.fade(b.a),
           1, true);
    t.text(t.small, b.x + 2 * k, b.y + 76 * k, "km/h", ink::Dim.fade(b.a));
    slab(right - 66 * k, b.y + 13 * k, 52 * k, 66 * k, mix(ink::Hot, ink::Red, late).fade(b.a), g.car.gear + 9);
    const std::string gear = g.car.gear < 0 ? "R" : std::to_string(g.car.gear);
    t.text(t.title, right - 40 * k, b.y + 67 * k, gear, ink::Night.fade(b.a), .5f);
    if (!g.hands.automatic)
        t.text(t.small, b.x + 2 * k, b.y + 54 * k, "By hand", ink::Dim.fade(b.a));
    constexpr int N = 34;
    for (int i = 0; i < N; ++i) {
        const float s = float(i + 1) / N, at = s * (red + 200), h = (7 + 17 * s * s) * k;
        const Ink c = at > red - 500 ? ink::Red : at > red - 1500 ? ink::Hot : ink::Paper;
        slab(b.x + float(i) * b.w / N, b.y + 115 * k - h, b.w / N - 2.6f * k, h, (rpm < at ? ink::Faint : c).fade(b.a),
             i + 1);
    }
}
void Hud::racing(const Game& g) {
    const Race& r = *g.race;
    const Kind kind = r.event.kind;
    const bool judged = kind == Kind::Clock || kind == Kind::Drift, running = r.stage == Race::Stage::Running;
    // Who is just ahead and just behind
    const Rival *front = nullptr, *back = nullptr;
    float f = 1e9f, d = 1e9f;
    for (size_t n = 0; running && n < r.rivals.size(); ++n) {
        const float gap = (r.all[n + 1].done - r.all[0].done) * World::kStep;
        if (gap > 0 && gap < f)
            f = gap, front = r.rivals[n].get();
        if (gap <= 0 && -gap < d)
            d = -gap, back = r.rivals[n].get();
    }
    const Box b = board(Side::Left, "race", 250 * k,
                        judged ? 84 * k : (92 + 25 * float(int(front != nullptr) + int(back != nullptr))) * k,
                        !judged && r.place() == 1 ? ink::Hot : ink::Rose);
    if (judged) {
        const bool hurry = kind == Kind::Clock && r.target - r.time < 10;
        t.text(t.title, b.x, b.y + 54 * k,
               kind == Kind::Clock ? clock(std::max(0.f, r.target - r.time)) : std::to_string(int(r.score + r.slide)),
               (hurry ? ink::Red : ink::Paper).fade(b.a), 0, true);
        t.text(t.small, b.x, b.y + 75 * k,
               kind == Kind::Clock ? "left" : "of " + std::to_string(int(r.target)) + " points", ink::Dim.fade(b.a));
    } else {
        const std::string p = std::to_string(r.place());
        slab(b.x - 6 * k, b.y + 12 * k, 56 * k, 66 * k, (r.place() == 1 ? ink::Hot : ink::Paper).fade(b.a), r.place());
        t.text(t.title, b.x + 22 * k, b.y + 66 * k, p, ink::Night.fade(b.a), .5f);
        t.text(t.mid, b.x + 82 * k, b.y + 42 * k, clock(r.time), ink::Paper.fade(b.a), 0, true);
        t.text(t.small, b.x + 82 * k, b.y + 68 * k, "of " + std::to_string(r.all.size()), ink::Dim.fade(b.a));
        float y = b.y + 104 * k;
        auto row = [&](const Rival& who, const std::string& gap, const Ink& c) {
            t.text(t.small, b.x, y, who.name, c.fade(b.a));
            t.text(t.small, b.x + b.w, y, gap, c.fade(b.a), 1, true);
            y += 25 * k;
        };
        if (front)
            row(*front, "+" + std::to_string(int(f)) + " m", ink::Paper);
        if (back)
            row(*back, "-" + std::to_string(int(d)) + " m", ink::Dim);
    }
    // The whole way as a line, with everybody on it
    const bool laps = r.route.loop && r.event.laps > 1;
    const Box q = board(Side::Right, "way", 250 * k, 62 * k, ink::Rose);
    t.text(t.small, q.x, q.y + 24 * k,
           laps ? "Lap " + std::to_string(r.lap()) + " of " + std::to_string(r.event.laps) : r.event.name,
           ink::Paper.fade(q.a));
    t.text(t.small, q.x + q.w, q.y + 24 * k, std::to_string(int(r.share() * 100)) + "%", ink::Dim.fade(q.a), 1, true);
    const float ly = q.y + 45 * k;
    slab(q.x, ly - 1.5f * k, q.w, 3 * k, ink::Faint.fade(1.6f * q.a));
    slab(q.x, ly - 2 * k, q.w * r.share(), 4 * k, ink::Hot.fade(q.a));
    for (int i = 1; laps && i < r.event.laps; ++i)
        t.rect(q.x + q.w * float(i) / float(r.event.laps) - k, ly - 5 * k, 2 * k, 10 * k, ink::Dim.fade(q.a));
    for (size_t i = r.all.size(); i-- > 0;)
        disc({q.x + q.w * clamp01(r.all[i].done / r.whole()), ly, 0}, (i ? 3.4f : 5.5f) * k,
             (i ? ink::Paper : ink::Hot).fade(q.a));
    if (r.all[0].lost > 1.5f || r.all[0].still > 7)
        advice("lost", {{"R", "back on the road"}}, ink::Red);
}
