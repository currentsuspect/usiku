// What is drawn over the picture for people on foot, and for work in hand.
#include "app/hud.hpp"
#include "app/icons.hpp"

#include <cstring>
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
std::vector<std::string> wrapped(const Text& t, const Font& f, const std::string& s, float width) {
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
} // namespace
/// A key to press, drawn as a key, and what it does. Returns how wide it came out.
float Hud::key(float x, float y, const char* cap, const std::string& does, float solid) {
    const float w = std::max(24 * k, t.width(t.small, cap) + 14 * k), h = 24 * k;
    slab(x, y - 17 * k, w, h, ink::Paper.fade(solid));
    t.text(t.small, x + w * .5f + h * .11f, y, cap, ink::Night.fade(solid), .5f);
    if (does.empty())
        return w + h * .22f;
    t.text(t.small, x + w + 14 * k, y, does, ink::Paper.fade(solid));
    return w + 14 * k + t.width(t.small, does);
}
void Hud::afoot(const Game& g, const View& view, float time, float dt) {
    const Foot& f = g.foot;
    const Folk& folk = f.folk;
    const Body& me = folk.me();
    const float rx = X - 48 * k, by = Y - 46 * k;
    // How you are: one bar of the same slats as the rev counter
    const float share = clamp01(me.health / me.full), hurt = 1 - clamp01(me.sinceHurt / .5f);
    seenHealth += (share - seenHealth) * (1 - std::exp(-dt * 5));
    constexpr int N = 40;
    const float w = 252 * k, step = w / N, x0 = rx - w, y0 = by + 14 * k;
    const bool low = share < .3f;
    for (int i = 0; i < N; ++i) {
        const float at = (float(i) + .5f) / N;
        const Ink c = at < share        ? (low ? ink::Red.fade(.7f + .3f * std::sin(time * 7)) : ink::Paper)
                      : at < seenHealth ? ink::Hot
                                        : ink::Faint;
        t.rect(std::floor(x0 + float(i) * step), y0, std::floor(step - 2 * k), 7 * k, c);
    }
    icon(*this, Icon::Heart, x0 - 18 * k, y0 + 3.5f * k, (15 + 5 * hurt) * k,
         low        ? ink::Red
         : hurt > 0 ? ink::Hot
                    : ink::Paper);
    if (!me.carrying) {
        const ArmInfo& gun = info(me.arm);
        const size_t a = size_t(me.arm);
        if (me.arm == Arm::Fists) {
            icon(*this, Icon::Fist, rx - 18 * k, by - 18 * k, 34 * k, ink::Paper);
            if (me.rounds[1] + me.spare[1] + me.rounds[2] + me.spare[2] > 0)
                t.text(t.small, rx - 48 * k, by - 6 * k, "1", ink::Dim, 1);
        } else {
            const bool empty = me.rounds[a] == 0;
            const std::string spare = "/ " + std::to_string(me.spare[a]);
            const float sw = t.width(t.small, spare);
            t.text(t.small, rx, by, spare, ink::Dim, 1);
            t.text(t.title, rx - sw - 10 * k, by, std::to_string(me.rounds[a]), empty ? ink::Red : ink::Paper, 1, true);
            icon(*this, Icon::Gun, rx - sw - 118 * k, by - 18 * k, 32 * k,
                 me.act == Act::Reload ? ink::Hot : ink::Paper);
            t.text(t.small, rx, by - 52 * k,
                   me.act == Act::Reload ? "Reloading"
                   : empty               ? "R to reload"
                                         : gun.name,
                   me.act == Act::Reload || empty ? ink::Hot : ink::Dim, 1);
        }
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
    if (const char* what = g.prompt()) {
        const float full = 24 * k + 14 * k + t.width(t.small, what), x = X / 2 - full / 2, y = Y * .74f;
        shade(X / 2, y - 5 * k, full * .5f + 90 * k, 30 * k, .7f);
        key(x, y, "F", what);
    }
    // The first minute on foot says what the hands can do, and only then
    if (taught < 14 && f.steady() && !g.work.offer) {
        const bool fight = folk.awake() > 0, gun = me.arm != Arm::Fists;
        struct Tip {
            const char *cap, *does;
        };
        const Tip calm[] = {{"WASD", "walk"}, {"Shift", "run"}, {"Arrows", "look"}, {"Space", "jump"}, {"F", "do"}},
                  hands[] = {{"J", "punch"},
                             {"L", "kick"},
                             {"K", "guard"},
                             {"K + Space", "dodge"},
                             {"Shift + J", "charge"}},
                  shots[] = {{"K", "aim"}, {"J", "fire"}, {"R", "reload"}, {"Arrows", "next one"}, {"1 2 3", "weapon"}};
        const Tip* tips = fight ? (gun ? shots : hands) : calm;
        taught += dt * (fight ? 1.f : me.pace > 1 ? 1.f : .25f);
        const float a = smooth(14, 13, taught) * .92f;
        float full = -26 * k;
        for (int i = 0; i < 5; ++i)
            full += std::max(24 * k, t.width(t.small, tips[i].cap) + 14 * k) + 14 * k + t.width(t.small, tips[i].does) +
                    26 * k;
        float x = X / 2 - full / 2;
        shade(X / 2, Y * .84f - 5 * k, full * .5f + 120 * k, 32 * k, .72f * a);
        for (int i = 0; i < 5; ++i)
            x += key(x, Y * .84f, tips[i].cap, tips[i].does, a) + 26 * k;
    }
}
/// The job in hand, top left under the money, and how the last one ended.
void Hud::working(const Game& g, float time) {
    const Work& w = g.work;
    const float left = 44 * k;
    if (w.now) {
        const Job& j = *w.now;
        const Task& task = j.tasks[w.step];
        float y = 128 * k;
        const float wide = std::max(t.width(t.small, j.title), t.width(t.small, task.say)) + 60 * k;
        shade(left + wide * .42f, y + 12 * k, wide * .72f, 62 * k, .62f);
        icon(*this, Icon::Job, left + 9 * k, y - 5 * k, 18 * k, ink::Hot);
        t.text(t.small, left + 28 * k, y, j.title, ink::Hot);
        t.text(t.small, left, y += 25 * k, task.say, ink::Paper);
        if (task.what == Task::Beat && g.foot.folk.standing() > 0)
            t.text(t.small, left, y += 23 * k, std::to_string(g.foot.folk.standing()) + " still standing", ink::Dim);
        if (w.loaded && j.fragile) {
            y += 23 * k;
            const float bw = 120 * k;
            t.rect(left, y - 8 * k, bw, 5 * k, ink::Faint);
            t.rect(left, y - 8 * k, bw * w.whole, 5 * k, w.whole < .5f ? ink::Red : ink::Paper);
            t.text(t.small, left + bw + 12 * k, y, std::to_string(int(w.whole * 100 + .5f)) + "% whole", ink::Dim);
        }
        if (w.loaded && j.pace > 0) {
            const bool soon = w.left < 20;
            const std::string c = std::to_string(int(w.left) / 60) + (int(w.left) % 60 < 10 ? ":0" : ":") +
                                  std::to_string(int(w.left) % 60);
            t.text(t.mid, left, y += 34 * k, c, soon ? ink::Red.fade(.65f + .35f * std::sin(time * 8)) : ink::Paper, 0,
                   true);
        }
    } else if (w.last && w.since < 5.5f && w.end != Work::End::None && w.end != Work::End::Dropped) {
        const bool good = w.end == Work::End::Done;
        const float a = smooth(0, .25f, w.since) * smooth(5.5f, 4.6f, w.since), y = Y * .27f;
        shade(X / 2, y, 420 * k, 110 * k, .74f * a);
        const char* head = good                         ? "Done"
                           : w.end == Work::End::Late   ? "Too late"
                           : w.end == Work::End::Broken ? "Broken"
                                                        : "Beaten";
        t.text(t.title, X / 2, y, head, (good ? ink::Paper : ink::Red).fade(a), .5f);
        const char* why = good                       ? w.last->thanks
                          : w.end == Work::End::Late ? "It was needed sooner. They will ask you again."
                          : w.end == Work::End::Broken
                              ? "There is nothing left worth carrying. Go and ask for another."
                              : "You woke up at Nuru Clinic. Dr. Achieng says rest. You will not.";
        float ly = y + 30 * k;
        for (const std::string& s : wrapped(t, t.small, why, 520 * k)) {
            t.text(t.small, X / 2, ly, s, ink::Dim.fade(a), .5f);
            ly += 22 * k;
        }
        if (good) {
            const float up = smooth(.2f, 1.3f, w.since);
            t.text(t.mid, X / 2, ly + 14 * k, "KES " + money(long(float(w.paid) * up)), ink::Hot.fade(a), .5f, true);
            if (w.last->gift != Arm::Fists && g.me.jobs.count(w.last->id) && g.me.jobs.at(w.last->id) == 1)
                t.text(t.small, X / 2, ly + 40 * k,
                       std::string("And a ") + (w.last->gift == Arm::Pistol ? "pistol" : "shotgun") +
                           ", with rounds for it",
                       ink::Paper.fade(a), .5f);
        }
    } else if (w.last && w.end == Work::End::Beaten && w.since < 6)
        return;
}
/// Somebody is talking to you: who, what, how much, and the two answers.
void Hud::talking(const Game& g, float dt) {
    const Job* j = g.work.offer;
    if (!j) {
        said = 0;
        return;
    }
    said += dt;
    const float in = smooth(0, .22f, said), x = X * .5f - 330 * k, wide = 660 * k, y = Y - 196 * k + (1 - in) * 18 * k;
    auto v = [&](float a, float b, float s) {
        t.s.v.push_back({a, b, -1, -1, {ink::Night.c[0], ink::Night.c[1], ink::Night.c[2], s * in}});
    };
    const float top = y - 92 * k;
    v(0, top, 0), v(X, top, 0), v(X, Y, .95f), v(0, top, 0), v(X, Y, .95f), v(0, Y, .95f);
    t.text(t.mid, x, y, j->who, ink::Paper.fade(in));
    t.text(t.small, x + wide, y, std::string(j->title), ink::Dim.fade(in), 1);
    // Words come as they are said, not all at once
    float ly = y + 32 * k;
    size_t left = size_t(said * 62);
    for (std::string s : wrapped(t, t.small, j->brief, wide)) {
        const size_t n = std::min(left, s.size());
        left -= n;
        t.text(t.small, x, ly, s.substr(0, n), ink::Paper.fade(in));
        ly += 23 * k;
    }
    const float low = Y - 52 * k;
    icon(*this, Icon::Coin, x + 10 * k, low - 6 * k, 20 * k, ink::Hot.fade(in));
    std::string pay = money(j->pay);
    if (j->pace > 0)
        pay += "    Against the clock";
    if (j->fragile)
        pay += "    Fragile";
    t.text(t.small, x + 28 * k, low, pay, ink::Hot.fade(in));
    const float w1 = 24 * k + 14 * k + t.width(t.small, "Take it"),
                w2 = t.width(t.small, "Esc") + 28 * k + t.width(t.small, "Not now");
    key(x + wide - w1 - w2 - 28 * k, low, "F", "Take it", in);
    key(x + wide - w2, low, "Esc", "Not now", in);
}
