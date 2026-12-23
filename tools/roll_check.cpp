// Town at every pace, kerbs and all: a car may slide, bounce and lift a wheel, but turning a corner must not roll it
// over.
#include "game/events.hpp"
#include "sim/autopilot.hpp"

#include <cstdio>
#include <future>
int main() {
    static World w;
    constexpr float dt = 1 / 400.f;
    struct Run {
        int rolled = 0;
        float lifted = 0, metres = 0;
    };
    const Route town = raceRoute(w, events().front()); // a loop through the middle of town
    auto run = [&](int part) {
        Run r;
        for (int n = part; n < 24; n += 4) {
            Car me;
            Hands h;
            Autopilot a{.skill = n % 2, .push = .55f + .02f * float(n), .lane = float(n % 5) - 2};
            const RoadPoint& q = town.at(30 + n * 25);
            me.place(w, q.p, q.dir);
            for (int i = 0; i < int(60 / dt); ++i) {
                me.step(w, h(a(town, me, dt), me, dt), dt);
                r.metres += me.speed() * dt;
                const bool left = !me.w[0].touching && !me.w[2].touching,
                           right = !me.w[1].touching && !me.w[3].touching;
                r.lifted += left != right ? dt : 0;
                if (me.up().y < .4f) { // gone: put it back a little further on
                    ++r.rolled;
                    const RoadPoint& o = town.at(a.at + 12);
                    me.place(w, o.p, o.dir);
                    h.reset();
                }
            }
        }
        return r;
    };
    std::future<Run> parts[4];
    for (int k = 0; k < 4; ++k)
        parts[k] = std::async(std::launch::async, run, k);
    Run all;
    for (auto& p : parts) {
        const Run r = p.get();
        all.rolled += r.rolled, all.lifted += r.lifted, all.metres += r.metres;
    }
    printf("%s  %d rolled over in %.0f km of town, %.1f s on two wheels\n", all.rolled ? "FAIL" : "  ok", all.rolled,
           double(all.metres / 1000), double(all.lifted));
    return all.rolled != 0;
}
