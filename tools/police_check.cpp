// The police: they see what is there to be seen, chase in real cars, lose you when you hide, and catch you if you stop.
#include "game/game.hpp"

#include <cstdio>
#include <ctime>
#include <future>
namespace {
int bad = 0;
constexpr float dt = 1 / 400.f;
void need(bool ok, const char* what, float n) {
    printf("%s  %s (%.2f)\n", ok ? "  ok" : "FAIL", what, double(n));
    bad += !ok;
}
} // namespace
int main() {
    static World w;
    const Route town = raceRoute(w, events().front()); // a loop through the middle of town
    {                                                  // eyes
        int hidden = 0, tried = 0, open = 0, along = 0;
        for (int tz = w.tileOf(-300); tz <= w.tileOf(300); ++tz)
            for (int tx = w.tileOf(-300); tx <= w.tileOf(300); ++tx)
                for (const Thing& t : w.things(tx, tz))
                    if (t.kind == ThingKind::Block || t.kind == ThingKind::Tower) {
                        const V3 out{std::cos(t.face) * (t.w + 4), 1, -std::sin(t.face) * (t.w + 4)};
                        ++tried;
                        hidden += !Police::clearView(w, t.o + out, t.o - out + V3{0, 2, 0});
                    }
        for (int i = 0; i + 20 < int(town.p.size()); i += 10)
            if (std::fabs(town.at(i).curve) < .003f && dot(town.at(i).dir, town.at(i + 20).dir) > .999f) {
                ++along;
                open += Police::clearView(w, town.at(i).p + V3{0, 1, 0}, town.at(i + 20).p + V3{0, 1, 0});
            }
        need(tried > 20 && hidden == tried, "a building between two people hides them, share",
             float(hidden) / float(std::max(1, tried)));
        need(along > 10 && float(open) > .9f * float(along), "forty metres of straight street hide nobody, share",
             float(open) / float(std::max(1, along)));
    }
    auto put = [&](Car& c, int i) { c.place(w, town.at(i).p, town.at(i).dir); };
    { // nobody saw it
        Police p;
        Car me;
        put(me, 30);
        p.crime(me.pos, 1);
        need(p.state == Police::State::Quiet, "what nobody sees, nobody chases", p.heat);
        p.crime(me.pos, 1, 250);
        need(p.state == Police::State::Chase, "a shot is heard by everybody", p.heat);
    }
    { // a law-abiding hour: a patrol comes by and leaves you alone
        Police p;
        Car me;
        Hands h;
        Autopilot slow{.push = .30f, .lane = -2};
        put(me, 30);
        float met = 0, closest = 1e9f, popped = 1e9f;
        size_t had = 0;
        for (int i = 0; i < int(240 / dt); ++i) {
            Keys k = slow(town, me, dt);
            if (me.speed() > 12)
                k.gas = false;
            me.step(w, h(k, me, dt), dt);
            p.step(w, me, me.pos, false, 1, dt);
            if (p.cops.size() > had)
                popped = std::min(popped, len(p.cops.back()->car.pos - me.pos));
            had = p.cops.size();
            met += p.cops.empty() ? 0 : dt;
            for (auto& c : p.cops)
                closest = std::min(closest, len(c->car.pos - me.pos));
        }
        need(met > 20, "patrols are about, seconds", met);
        need(popped > 100, "they never appear beside you, metres", popped);
        need(p.state == Police::State::Quiet, "and leave a calm driver alone", p.heat);
        printf("      closest %.0f m\n", double(closest));
    }
    { // giving up
        Police p;
        Car me;
        put(me, 60);
        p.crime(me.pos, 1, 250);
        float t = 0;
        while (p.news != Police::News::Busted && p.news != Police::News::Escaped && t < 120) {
            me.step(w, {.handbrake = 1}, dt);
            p.step(w, me, me.pos, false, 1, dt);
            p.last = me.pos;
            t += dt;
        }
        need(p.news == Police::News::Busted && p.fine > 0, "whoever stops is caught, seconds", t);
    }
    // Running, in a car that suits them, without any cleverness. No two chases are alike, so many are judged together.
    struct Chase {
        float time = 0, seen = 0, near = 0;
        int wrecks = 0;
        bool busted = false, sound = true;
        double longest = 0;
    };
    auto chase = [&](int from, int stars) {
        Chase out;
        Police p;
        Car me;
        Hands h;
        Autopilot fast{.push = .78f};
        put(me, from);
        for (int i = 0; i < int(7 / dt); ++i) // already going when it starts
            me.step(w, h(fast(town, me, dt), me, dt), dt);
        p.crime(me.pos, float(stars) - .5f, 250);
        for (int i = 0; i < int(60 / dt); ++i) {
            me.step(w, h(fast(town, me, dt), me, dt), dt);
            const std::clock_t a = std::clock();
            p.step(w, me, me.pos, false, stars * 2, dt);
            out.longest = std::max(out.longest, 1000. * double(std::clock() - a) / CLOCKS_PER_SEC);
            float gap = 1e9f;
            bool any = false;
            int down = 0;
            for (auto& c : p.cops) {
                gap = std::min(gap, len(c->car.pos - me.pos));
                any |= c->sees;
                down += c->wreck;
                out.sound &= std::isfinite(c->car.pos.x);
            }
            out.wrecks = std::max(out.wrecks, down);
            out.time += dt, out.seen += any ? dt : 0, out.near += gap < 60 ? dt : 0;
            if (p.news == Police::News::Busted || p.news == Police::News::Escaped) {
                out.busted = p.news == Police::News::Busted;
                break;
            }
        }
        return out;
    };
    const int starts[] = {31, 95, 160, 240, 330, 420, 510, 600};
    for (int stars : {1, 3, 5}) {
        Chase all, one[2];
        int busted = 0, never = 0, quick = 0;
        for (int k = 0; k < 8; k += 2) { // two at a time: this machine has two real cores
            auto other = std::async(std::launch::async, chase, starts[k + 1], stars);
            one[0] = chase(starts[k], stars);
            one[1] = other.get();
            for (const Chase& c : one) {
                all.time += c.time, all.seen += c.seen, all.near += c.near, all.wrecks += c.wrecks;
                all.sound &= c.sound;
                busted += c.busted;
                never += c.seen < 1;
                quick += c.busted && c.time < 10;
            }
        }
        printf(
            "      %d stars, 8 chases: mean %.0f s, in sight %.0f%%, within 60 m %.0f%%, caught %d, never found %d\n",
            stars, double(all.time / 8), 100. * double(all.seen / all.time), 100. * double(all.near / all.time), busted,
            never);
        need(quick == 0, "nobody driving well is caught within ten seconds", float(quick));
        if (stars == 1) // five stars on somebody who never turns off are meant to end badly
            need(busted <= 4, "and one star is usually survived, caught of 8", float(busted));
        if (stars > 1)
            need(all.near / all.time > .3f, "they keep up enough to be felt, share within 60 m", all.near / all.time);
        need(all.wrecks <= 5, "few of them end on their roof by themselves", float(all.wrecks));
        need(all.sound, "and none of them drives off the numbers", 0);
    }
    // Alone, because the clock counts the work of every thread. The limit is a third of a picture.
    need(chase(30, 5).longest < 6, "no single decision holds up the picture", 0);
    { // hiding
        Police p;
        Car me;
        put(me, 30);
        p.crime(me.pos, 1.5f, 250);
        for (int i = 0; i < int(12 / dt); ++i) {
            me.step(w, {.handbrake = 1}, dt);
            p.caught = 0;
            p.step(w, me, me.pos, false, 3, dt);
        }
        const float had = p.pot;
        const RoadPoint& away = w.roads[size_t(w.roadNamed("Majani Loop"))].at(200);
        me.place(w, away.p, away.dir);
        for (auto& c : p.cops) // nobody watches a car vanish: without this they would have seen where it went
            c->sees = false, c->look = .1f;
        float t = 0;
        while (p.news != Police::News::Escaped && p.news != Police::News::Busted && t < 90) {
            me.step(w, {.handbrake = 1}, dt);
            p.step(w, me, me.pos, false, 3, dt);
            t += dt;
        }
        need(p.news == Police::News::Escaped && t > 8 && t < 40, "staying out of sight ends it, seconds", t);
        need(had > 5 && p.won >= long(had) - 1, "and what you carried is yours", float(p.won));
    }
    { // the whole game: what it costs, what it pays, and that it ends
        Game g(w);
        g.traffic.density = 0;
        g.drive();
        g.traffic.density = 0;
        const long had = g.me.money, rep = g.me.rep;
        g.police.crime(g.at(), 1.5f, 260);
        float t = 0;
        while (!g.nicked && t < 90) {
            g.run(Keys{}, 1 / 60.f);
            t += 1 / 60.f;
        }
        need(g.nicked && g.me.money == had - g.lost && g.lost > 0, "being caught costs money", float(g.lost));
        need(g.lost < had / 4, "but not everything a beginner has", float(g.lost) / float(had));
        need(g.police.cops.empty() && g.police.state == Police::State::Quiet, "and then it is over", t);
        need(g.me.rep == rep, "nobody admires being caught", float(g.me.rep - rep));
        g.nicked = false;
        g.police.crime(g.at(), 1.5f, 260);
        // Until one of them has really seen the car, and past the time in which whoever called says where it is
        bool seen = false;
        for (t = 0; (!seen || t < 11) && t < 60; t += 1 / 60.f) {
            g.run(Keys{}, 1 / 60.f);
            g.police.caught = 0;
            for (auto& c : g.police.cops)
                seen |= c->sees;
        }
        need(seen, "a car standing still is found, seconds", t);
        g.police.pot = 80;
        g.police.cops.clear();
        g.car.place(w, w.roads[size_t(w.roadNamed("Majani Loop"))].at(200).p,
                    w.roads[size_t(w.roadNamed("Majani Loop"))].at(200).dir);
        for (t = 0; g.police.state != Police::State::Quiet && t < 90; t += 1 / 60.f)
            g.run(Keys{}, 1 / 60.f);
        need(g.me.rep >= rep + 80 && !g.nicked, "getting away makes a name", float(g.me.rep - rep));
        g.police.crime(g.at(), 3, 260);
        need(g.enter(events().front()) && g.police.state == Police::State::Quiet, "a race starts without them", 0);
    }
    return bad != 0;
}
