// What is drawn over the picture for people on foot, and for work in hand.
#include "app/hud.hpp"
#include "app/icons.hpp"

namespace {
bool onScreen(const View& v, V3 p, float X, float Y, V3& out) {
    const float* m = v.vp.m;
    const float w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (w < .1f)
        return false;
    out = {(m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12]) / w * .5f * X + X * .5f,
           Y * .5f - (m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13]) / w * .5f * Y, 0};
    return true;
}
} // namespace
/// A key to press, drawn as a key, and what it does. Returns how wide it came out.
float Hud::key(float x, float y, const char* cap, const std::string& does, float solid) {
    const float w = std::max(24 * k, t.width(t.small, cap) + 14 * k), h = 24 * k;
    slab(x, y - 17 * k, w, h, ink::Paper.fade(solid), int(cap[0]));
    t.text(t.small, x + w * .5f, y, cap, ink::Night.fade(solid), .5f);
    if (does.empty())
        return w + h * kLean;
    t.text(t.small, x + w + 14 * k, y, does, ink::Paper.fade(solid));
    return w + 14 * k + t.width(t.small, does);
}
void Hud::afoot(const Game& g, const View& view, float time) {
    const float dt = step;
    const Foot& f = g.foot;
    const Folk& folk = f.folk;
    const Body& me = folk.me();
    // How you are, and what is in your hand
    const float share = clamp01(me.health / me.full), hurt = 1 - clamp01(me.sinceHurt / .5f);
    seenHealth += (share - seenHealth) * (1 - std::exp(-dt * 5));
    const bool low = share < .3f;
    const Box b = board(Side::Low, "health", 292 * k, 42 * k, low || hurt > 0 ? ink::Red : ink::Teal);
    icon(*this, Icon::Heart, b.x + 9 * k, b.y + 21 * k, (18 + 5 * hurt) * k,
         (low        ? ink::Red
          : hurt > 0 ? ink::Hot
                     : ink::Paper)
             .fade(b.a));
    slats(b.x + 30 * k, b.y + 15 * k, b.w - 30 * k, 12 * k, 24, seenHealth, ink::Hot, b.a);
    slats(b.x + 30 * k, b.y + 15 * k, b.w - 30 * k, 12 * k, 24, share,
          low ? ink::Red.fade(.7f + .3f * std::sin(time * 7)) : ink::Paper, b.a);
    if (!me.carrying && me.arm != Arm::Fists) {
        const size_t a = size_t(me.arm);
        const bool empty = me.rounds[a] == 0, busy = me.act == Act::Reload;
        const Box q = board(Side::Low, "weapon", 232 * k, 78 * k, empty ? ink::Red : ink::Hot);
        icon(*this, Icon::Gun, q.x + 24 * k, q.y + 28 * k, 34 * k, (busy ? ink::Hot : ink::Paper).fade(q.a));
        t.text(t.small, q.x, q.y + 66 * k,
               busy    ? "Reloading"
               : empty ? "R to reload"
                       : info(me.arm).name,
               (busy || empty ? ink::Hot : ink::Dim).fade(q.a));
        const std::string spare = "/ " + std::to_string(me.spare[a]);
        t.text(t.small, q.x + q.w, q.y + 58 * k, spare, ink::Dim.fade(q.a), 1);
        t.text(t.title, q.x + q.w - t.width(t.small, spare) - 10 * k, q.y + 58 * k, std::to_string(me.rounds[a]),
               (empty ? ink::Red : ink::Paper).fade(q.a), 1, true);
    }
    // Whoever you are up against carries their own bar, only while it matters
    for (size_t i = 1; i < folk.all.size(); ++i) {
        const Body& o = folk.all[i];
        const bool mine = int(i) == f.target;
        const float on = o.out ? 0 : mine ? 1 : smooth(3, 2, o.sinceHurt);
        V3 q;
        if (on <= 0 || len(o.pos - me.pos) > 45 || !onScreen(view, o.pos + V3{0, 2.02f, 0}, X, Y, q))
            continue;
        const float bw = 46 * k, h = std::max(2.f, 4 * k), s = clamp01(o.health / o.full);
        t.rect(q.x - bw / 2 - k, q.y - k, bw + 2 * k, h + 2 * k, ink::Night.fade(.6f * on));
        t.rect(q.x - bw / 2, q.y, bw * s, h, (mine ? ink::Hot : ink::Paper).fade(on));
    }
    if (me.arm != Arm::Fists && me.aim > .3f) { // four strokes that close in as the hand steadies
        V3 q{X / 2, Y / 2, 0};
        const V3 from = me.pos + V3{0, 1.42f, 0};
        const float range = f.target >= 0 ? len(folk.all[size_t(f.target)].pos - me.pos) : 40;
        onScreen(view, from + me.wish.look * range, X, Y, q);
        const float gap = mix(26, 5, me.steady) * k + me.recoil * 14 * k, l = 9 * k;
        const bool head = f.target >= 0 && me.steady > .93f;
        const Ink c = (head ? ink::Red : f.target >= 0 ? ink::Hot : ink::Paper).fade(smooth(.3f, .9f, me.aim));
        for (int pass = 0; pass < 2; ++pass) {
            const float wide = (pass ? 1.f : 2.2f) * k;
            const Ink i = pass ? c : ink::Night.fade(.6f * c.c[3]);
            for (float e : {-1.f, 1.f}) {
                line({q.x + e * gap, q.y, 0}, {q.x + e * (gap + l), q.y, 0}, wide, i);
                line({q.x, q.y + e * gap, 0}, {q.x, q.y + e * (gap + l), 0}, wide, i);
            }
        }
        disc(q, 1.6f * k, c);
    }
    if (hurt > 0 || low) { // the edges close in
        const float a = std::max(hurt * .55f, low ? .20f + .06f * std::sin(time * 5) : 0.f), d = 150 * k;
        auto put = [&](float x, float y, float s) { t.s.v.push_back({x, y, -1, -1, {.42f, .03f, .02f, s * a}}); };
        auto strip = [&](V3 o0, V3 o1, V3 i1, V3 i0) {
            put(o0.x, o0.y, 1), put(o1.x, o1.y, 1), put(i1.x, i1.y, 0);
            put(o0.x, o0.y, 1), put(i1.x, i1.y, 0), put(i0.x, i0.y, 0);
        };
        strip({0, 0, 0}, {X, 0, 0}, {X - d, d, 0}, {d, d, 0});
        strip({X, 0, 0}, {X, Y, 0}, {X - d, Y - d, 0}, {X - d, d, 0});
        strip({X, Y, 0}, {0, Y, 0}, {d, Y - d, 0}, {X - d, Y - d, 0});
        strip({0, Y, 0}, {0, 0, 0}, {d, d, 0}, {d, Y - d, 0});
    }
    if (g.down > 0) {
        const float a = smooth(.4f, 2.6f, g.down);
        t.rect(0, 0, X, Y, ink::Night.fade(a));
        t.text(t.title, X / 2, Y * .46f, "Down", ink::Paper.fade(smooth(.5f, 1.1f, g.down)), .5f);
        return;
    }
    if (const char* what = g.prompt())
        advice("prompt", {{"F", what}}, ink::Hot);
    // The first minute on foot says what the hands can do, and only then
    if (taught < 14 && f.steady()) {
        const bool fight = folk.awake() > 0, gun = me.arm != Arm::Fists;
        taught += dt * (fight ? 1.f : me.pace > 1 ? 1.f : .25f);
        const float a = smooth(14, 13, taught);
        if (!fight)
            advice("tips",
                   {{"WASD", "walk"}, {"Shift", "run, one tap"}, {"Arrows", "look"}, {"Space", "jump"}, {"F", "do"}},
                   ink::Teal, a);
        else if (gun)
            advice("tips", {{"K", "aim"}, {"J", "fire"}, {"R", "reload"}, {"Arrows", "next one"}, {"1 2 3", "weapon"}},
                   ink::Teal, a);
        else
            advice("tips", {{"J", "punch"}, {"L", "kick"}, {"K", "guard"}, {"Space", "dodge"}, {"Shift", "charge"}},
                   ink::Teal, a);
    }
}
/// Over the very thing you were sent to: comes in when you are in the street with it, goes when you stand beside it.
void Hud::pointed(const Game& g, const View& view) {
    const Task* task = g.work.task();
    if (!task || task->what == Task::Beat || g.held())
        return;
    const bool fetch = task->what == Task::Fetch;
    const Place* p = g.work.goal();
    if (!fetch && !p)
        return;
    const V3 at = fetch ? g.work.crate() + V3{0, 1.55f, 0} : p->door + V3{0, 2.65f, 0};
    const float far = len(at - g.at()), a = smooth(230, 170, far) * smooth(2.5f, 6, far);
    V3 q;
    if (a <= 0 || !onScreen(view, at, X, Y, q))
        return;
    q.x = std::clamp(q.x, 60 * k, X - 60 * k), q.y = std::clamp(q.y, 150 * k, Y - 220 * k);
    const float bob = 3 * std::sin(throb * 2.6f) * k, s = mix(21, 15, smooth(20, 200, far)) * k,
                y = q.y - s * 1.9f + bob;
    slab(q.x - s, y - s, 2 * s, 2 * s, ink::Night.fade(.85f * a), 77);
    quad({q.x - s * .5f, y + s * .95f, 0}, {q.x + s * .5f, y + s * .95f, 0}, {q.x, y + s * 1.75f, 0},
         {q.x, y + s * 1.75f, 0}, ink::Night.fade(.85f * a));
    icon(*this, fetch ? Icon::Job : Icon::Garage, q.x, y, s * 1.35f, ink::Hot.fade(a));
}
/// The job in hand, in the left column. How the last one ended is news: hud_boards.cpp.
void Hud::working(const Game& g, float time) {
    const Work& w = g.work;
    if (g.first.beat == Night::Beat::Crackle && !g.tapes.near) { // nearer than that, the needle takes over
        const auto lines = wrapped(t.small, "It keeps breaking up behind the shops. Go and find out why.", 256 * k);
        const Box b = board(Side::Left, "job", 256 * k, (44 + 22 * float(lines.size())) * k, ink::Hot);
        icon(*this, Icon::Job, b.x + 9 * k, b.y + 21 * k, 18 * k, ink::Hot.fade(b.a));
        t.text(t.small, b.x + 28 * k, b.y + 26 * k, "The Radio", ink::Hot.fade(b.a));
        for (size_t i = 0; i < lines.size(); ++i)
            t.text(t.small, b.x, b.y + (48 + 22 * float(i)) * k, lines[i], ink::Paper.fade(b.a));
    }
    if (g.first.beat == Night::Beat::Home) {
        const bool in = g.world.bay.in(g.car.pos) && !g.foot.out();
        const auto lines = wrapped(t.small,
                                   in ? "Mama Wanjiru has gone home. Switch it off and get out."
                                      : "It's late. Take the car back to the garage, your room is upstairs.",
                                   256 * k);
        const Box b = board(Side::Left, "job", 256 * k, (44 + 22 * float(lines.size())) * k, ink::Hot);
        icon(*this, Icon::Garage, b.x + 9 * k, b.y + 21 * k, 18 * k, ink::Hot.fade(b.a));
        t.text(t.small, b.x + 28 * k, b.y + 26 * k, "Home", ink::Hot.fade(b.a));
        for (size_t i = 0; i < lines.size(); ++i)
            t.text(t.small, b.x, b.y + (48 + 22 * float(i)) * k, lines[i], ink::Paper.fade(b.a));
    }
    deck(g);
    if (!w.now)
        return;
    const Job& j = *w.now;
    const Task& task = j.tasks[w.step];
    const int foes = task.what == Task::Beat ? g.foot.folk.standing() : 0;
    const bool whole = w.loaded && j.fragile, timed = w.loaded && j.pace > 0, soon = timed && w.left < 20;
    const auto lines = wrapped(t.small, task.say, 256 * k);
    const float rows =
        22 * float(lines.size()) + (foes ? 23 : 0) + (whole ? 25 : 0) + (timed ? 38 : 0) + (g.first.tea > 0 ? 25 : 0);
    const Box b = board(Side::Left, "job", 256 * k, (44 + rows) * k, soon ? ink::Red : ink::Hot);
    float y = b.y + 26 * k;
    icon(*this, Icon::Job, b.x + 9 * k, y - 5 * k, 18 * k, ink::Hot.fade(b.a));
    t.text(t.small, b.x + 28 * k, y, j.title, ink::Hot.fade(b.a));
    for (const std::string& l : lines)
        t.text(t.small, b.x, y += 22 * k, l, ink::Paper.fade(b.a));
    if (foes)
        t.text(t.small, b.x, y += 23 * k, std::to_string(foes) + " still standing", ink::Dim.fade(b.a));
    if (whole) {
        y += 25 * k;
        slats(b.x, y - 10 * k, 130 * k, 10 * k, 12, w.whole, w.whole < .5f ? ink::Red : ink::Teal, b.a);
        t.text(t.small, b.x + b.w, y, std::to_string(int(w.whole * 100 + .5f)) + "% whole", ink::Dim.fade(b.a), 1);
    }
    if (g.first.tea > 0) { // the cup she poured, going cold
        const float heat = 1 - g.first.waited / g.first.tea;
        const char* say = heat > .55f  ? "The tea is still hot"
                          : heat > .2f ? "The tea is getting warm"
                          : heat > 0   ? "The tea is almost cold"
                                       : "The tea is cold";
        t.text(t.small, b.x, y += 25 * k, say, (heat > .2f ? ink::Hot : ink::Dim).fade(b.a));
    }
    if (timed) {
        const std::string c =
            std::to_string(int(w.left) / 60) + (int(w.left) % 60 < 10 ? ":0" : ":") + std::to_string(int(w.left) % 60);
        t.text(t.mid, b.x, y + 34 * k, c,
               (soon ? ink::Red.fade(.65f + .35f * std::sin(time * 8)) : ink::Paper).fade(b.a), 0, true);
    }
}
