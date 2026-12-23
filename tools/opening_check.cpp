// Every evening begins somewhere sensible, already going on, and a race ends without taking the wheel out of your
// hands.
#include "game/game.hpp"

#include <cstdio>
#include <set>
int bad = 0;
void want(bool ok, const char* what, int n) {
    if (!ok)
        ++bad, printf("FAILED  %s (%d)\n", what, n);
}
int main() {
    static World w;
    Game g(w);
    int moving = 0, sitting = 0, standing = 0;
    std::set<int> habits;
    std::set<std::string> places;
    std::vector<Solid> near;
    for (int n = 0; n < 60; ++n) {
        g.wake(unsigned(n));
        places.insert(w.placeName(g.at().x, g.at().z));
        want(g.mode == Game::Mode::Menu, "it waits behind the menu", n);
        if (g.foot.out()) {
            const Body& b = g.foot.folk.me();
            ++standing;
            habits.insert(int(b.habit));
            want(b.habit != Habit::None && b.settled == 1, "they are doing something", n);
            w.solids(b.pos, 4, near);
            for (const Solid& s : near) {
                const V3 d = b.pos - s.o;
                const float gap = s.round ? std::hypot(d.x, d.z) - s.w
                                          : std::max(std::fabs(dot(d, s.x)) - s.w, std::fabs(dot(d, s.z)) - s.d);
                want(gap > .1f, "nobody stands in a wall", n);
            }
            for (int i = 0; i < 120; ++i)
                g.run({}, 1 / 60.f);
            want(g.foot.folk.me().settled == 1, "and they keep at it", n);
            g.drive();
            FootKeys k;
            for (int i = 0; i < 60; ++i)
                k = {}, k.ahead = true, g.run({}, k, 1 / 60.f);
            want(g.foot.folk.me().settled == 0 && len(g.foot.folk.me().vel) > .5f, "until you want to walk", n);
            continue;
        }
        if (!g.asleep) {
            ++sitting;
            continue;
        }
        ++moving;
        float worst = 0, slow = 99;
        for (int i = 0; i < 60 * 12; ++i) {
            g.run({}, 1 / 60.f);
            worst = std::max(worst, g.car.crash);
            slow = std::min(slow, g.car.speed());
        }
        want(worst < .25f, "it does not drive into anything", n);
        want(g.car.here.road >= 0 && std::fabs(g.car.here.lateral) < w.roads[size_t(g.car.here.road)].half + .5f,
             "it keeps to the road", n);
        const float before = g.car.speed();
        g.drive();
        g.run({}, 1 / 60.f);
        want(g.asleep && std::fabs(g.car.speed() - before) < .5f, "nothing jolts when you take over", n);
        g.run({.gas = true}, 1 / 60.f);
        want(!g.asleep, "the first key wakes you", n);
    }
    printf("%d moving, %d in a parked car, %d on foot doing %zu different things, in %zu places\n", moving, sitting,
           standing, habits.size(), places.size());
    want(moving > 15 && sitting > 2 && standing > 12 && habits.size() == 5 && places.size() > 8,
         "no two evenings alike", 0);

    const Event& e = events()[0];
    g.home();
    const long money = g.me.money;
    want(g.enter(e), "the race starts", 0);
    Autopilot bot{.push = .75f};
    const Route route = g.race->route;
    float before = 0;
    for (int i = 0; i < 60 * 400 && g.race; ++i)
        before = g.car.speed(), g.run(bot(route, g.car, 1 / 60.f), 1 / 60.f);
    const float after = g.car.speed();
    printf("over the line at %.0f km/h, %.0f a moment later, place %d, KES %ld\n", before * 3.6f, after * 3.6f,
           g.finish.place, g.finish.money);
    want(!g.race && g.mode == Game::Mode::Drive && g.finish.home, "you are back on the road at once", 0);
    want(std::fabs(before - after) < 1 && after > 8, "with the speed you had", 0);
    want(g.me.money == money + g.finish.money && g.finish.money > 0, "and paid", 0);
    want(g.past && g.past->rivals.size() == size_t(e.rivals), "the others are still there", 0);
    for (int i = 0; i < 90; ++i)
        g.run({.brake = true}, 1 / 60.f);
    want(g.car.speed() < after - 5, "your hands are on the wheel", 0);
    want(g.again() == &e, "and you can go again", 0);
    for (int i = 0; i < 60 * 60 && g.past; ++i)
        g.run(bot(route, g.car, 1 / 60.f), 1 / 60.f);
    if (g.past)
        for (auto& r : g.past->rivals)
            printf("  %s still %.0f m away doing %.0f km/h, you %.0f\n", r->name.c_str(), len(r->car.pos - g.at()),
                   r->car.speed() * 3.6f, g.car.speed() * 3.6f);
    want(!g.past, "in the end everybody goes home", 0);
    puts(bad ? "" : "ok");
    return bad != 0;
}
