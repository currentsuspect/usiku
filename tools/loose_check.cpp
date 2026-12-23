// Things on the pavement: they stand still until touched, fly when hit, come to rest on the ground, and cost no time.
#include "game/events.hpp"
#include "sim/autopilot.hpp"
#include "sim/loose.hpp"

#include <cstdio>
#include <ctime>
namespace {
int bad = 0;
void need(bool ok, const char* what, float n) {
    printf("%s  %s (%.2f)\n", ok ? "  ok" : "FAIL", what, double(n));
    bad += !ok;
}
} // namespace
int main() {
    static World w;
    constexpr float dt = .01f;
    const Route town = raceRoute(w, events().front());
    Car me;
    std::vector<Car*> cars{&me};
    auto at = [&](int i, float off) {
        me.place(w, town.at(i).p + town.at(i).right * off, town.at(i).dir);
        me.vel = {};
    };
    { // left alone
        Loose l;
        at(60, 0);
        for (int i = 0; i < 200; ++i)
            l.step(w, cars, nullptr, {}, dt);
        const auto was = l.items;
        for (int i = 0; i < 300; ++i)
            l.step(w, cars, nullptr, {}, dt);
        need(l.items.size() > 40 && l.parked.size() > 4, "a street has things on it", float(l.items.size()));
        float moved = 0, inside = 0, onRoad = 0;
        std::vector<Solid> near;
        for (size_t i = 0; i < was.size(); ++i) {
            moved = std::max(moved, len(l.items[i].pos - was[i].pos));
            onRoad += w.ground(l.items[i].pos.x, l.items[i].pos.z).surface == Surface::Tarmac;
        }
        for (const Mover& m : l.parked) {
            w.solids(m.pos, .2f, near);
            inside += !near.empty();
        }
        need(moved == 0, "and they stay where they are", moved);
        need(onRoad == 0, "none stands on the road itself", onRoad);
        need(inside == 0, "nobody has parked in a wall", inside);
        // Going away and coming back finds the same street
        at(400, 0);
        for (int i = 0; i < 300; ++i)
            l.step(w, cars, nullptr, {}, dt);
        const size_t elsewhere = l.items.size();
        at(60, 0);
        for (int i = 0; i < 300; ++i)
            l.step(w, cars, nullptr, {}, dt);
        size_t same = 0;
        for (auto& a : was)
            for (auto& b : l.items)
                if (a.kind == b.kind && len(a.pos - b.pos) < .01f) {
                    ++same;
                    break;
                }
        need(same == was.size(), "and it is the same street when you come back", float(same) / float(was.size()));
        need(elsewhere < 500 && l.items.size() < 500, "never more than can be drawn", float(l.items.size()));
    }
    { // straight down the pavement at fifty
        Loose l;
        at(60, 0);
        for (int i = 0; i < 200; ++i)
            l.step(w, cars, nullptr, {}, dt);
        double work = 0;
        float far = 0, sunk = 0, fast = 0;
        size_t knocks = 0;
        int touched = 0;
        const auto before = l.items;
        for (int run = 0; run < 6; ++run) {
            const int from = 50 + run * 14;
            for (float s = 0; s < 1.6f; s += dt) { // not driven, moved: this is about the things, not the car
                const RoadPoint& p = town.at(from + int(s * 14 / World::kStep));
                const float side = run & 1 ? 1.f : -1.f;
                me.pos = p.p + p.right * (side * (town.width(from) + 2.3f)) + V3{0, .5f, 0};
                me.pos.y = w.height(me.pos.x, me.pos.z) + .48f;
                me.vel = p.dir * 14;
                const std::clock_t a = std::clock();
                l.step(w, cars, nullptr, {}, dt);
                work = std::max(work, 1000. * double(std::clock() - a) / CLOCKS_PER_SEC);
                for (auto& t : l.items)
                    fast = std::max(fast, len(t.vel));
            }
            knocks += l.news.size();
        }
        me.vel = {};
        me.pos.y += 50;
        for (int i = 0; i < 900; ++i)
            l.step(w, cars, nullptr, {}, dt);
        int awake = 0;
        for (size_t i = 0; i < l.items.size(); ++i) {
            const auto& t = l.items[i];
            awake += t.awake;
            sunk = std::max(sunk, w.height(t.pos.x, t.pos.z) - t.pos.y);
            // A burst crate leaves the list and everything after it moves up, so a thing is known by its look
            float from = 1e9f;
            for (const auto& b : before)
                if (b.tile == t.tile && b.look == t.look)
                    from = std::min(from, len(t.pos - b.pos));
            if (from > .3f && from < 1e8f)
                ++touched, far = std::max(far, from);
            if (!std::isfinite(t.pos.x + t.q.w))
                need(false, "something went nowhere", 0);
        }
        need(touched > 5, "things are knocked over", float(touched));
        need(far > 3 && far < 60, "and thrown, but not out of town, metres", far);
        need(fast < 40, "at speeds one can believe, m/s", fast);
        need(awake == 0, "nine seconds later everything lies still", float(awake));
        need(sunk < .02f, "on the ground, not in it", sunk);
        need(knocks > 10, "and it could be heard", float(knocks));
        unsigned made = 0;
        size_t byCar = 0;
        for (const auto& n : l.news)
            made |= 1u << unsigned(Loose::stuff(n.kind)), byCar += n.car;
        need(__builtin_popcount(made) >= 3, "as wood, plastic, fruit and rubber, not as one noise",
             float(__builtin_popcount(made)));
        need(byCar > 3 && byCar < l.news.size(), "some from the bumper, some from landing", float(byCar));
        need(work < 3, "none of it takes long, ms", float(work));
    }
    { // a parked car
        Loose l;
        at(60, 0);
        for (int i = 0; i < 200; ++i)
            l.step(w, cars, nullptr, {}, dt);
        float moved = 0, slowed = 0;
        bool loud = false;
        if (!l.parked.empty()) {
            const V3 was = l.parked[0].pos, f = l.parked[0].fwd;
            me.place(w, was - f * 7, f);
            me.vel = f * 13;
            for (int i = 0; i < 300; ++i) {
                me.pos += me.vel * dt;
                l.step(w, cars, nullptr, {}, dt);
                loud |= l.parked[0].horn > 0;
            }
            moved = len(l.parked[0].pos - was);
            slowed = 13 - me.speed();
        }
        need(moved > .5f && moved < 12, "a parked car is shoved along, metres", moved);
        need(slowed > 4, "and you feel it, m/s lost", slowed);
        need(loud, "and its alarm goes off", 0);
        need(me.blow.count > 0 && me.blow.on == Stuff::Panel, "with the sound of two cars", float(me.blow.count));
    }
    { // on foot
        Loose l;
        at(60, 0);
        for (int i = 0; i < 200; ++i)
            l.step(w, cars, nullptr, {}, dt);
        size_t k = 0;
        while (k < l.items.size() && l.items[k].kind != Loose::Kind::Box && l.items[k].kind != Loose::Kind::Chair)
            ++k;
        if (k < l.items.size()) {
            const V3 was = l.items[k].pos;
            V3 walker = was - V3{1.5f, 0, 0};
            for (int i = 0; i < 150; ++i) {
                walker.x += 2 * dt;
                l.step(w, cars, &walker, {2, 0, 0}, dt);
            }
            need(len(l.items[k].pos - was) > .4f, "a box is pushed aside by a knee, metres", len(l.items[k].pos - was));
        } else
            need(false, "there is a box or a chair to push", 0);
    }
    { // a race
        Loose l;
        l.closed = true;
        at(60, 0);
        for (int i = 0; i < 200; ++i)
            l.step(w, cars, nullptr, {}, dt);
        need(l.parked.empty(), "nobody parks on a race course", float(l.parked.size()));
    }
    return bad != 0;
}
