// Every dare can be done, pays each star once, and is remembered. No window needed.
#include "game/game.hpp"
#include "sim/autopilot.hpp"

#include <cstdio>
#include <filesystem>
#include <set>
int main() {
    static World w;
    static Game g(w);
    int bad = 0;
    auto need = [&](bool ok, const std::string& what, double n) {
        printf("%s  %s (%.1f)\n", ok ? "  ok" : "FAIL", what.c_str(), n);
        bad += !ok;
    };
    std::set<std::string> names;
    int fast = 0, slides = 0, sights = 0, lost = 0, crossing = 0, unfair = 0;
    for (const Dare& d : g.dares.all) {
        names.insert(d.id);
        fast += d.kind == Dare::Fast, slides += d.kind == Dare::Slide, sights += d.kind == Dare::Sight;
        lost += d.kind != Dare::Sight && d.way < 0;
        if (d.kind == Dare::Sight || d.way < 0)
            continue;
        for (auto [i, j] : w.junctionsOn(d.way))
            crossing += i > d.from - 9 && i < d.to + 9;
        // The stock car reaches the second star of a line with a run at it, the best one the third
        const Road& r = w.roads[size_t(d.way)];
        int got[2] = {};
        for (int best : {0, 1}) {
            Career c;
            c.parts.fill(best ? kTop : 0);
            Car car;
            car.s = c.spec();
            const int from = std::max(6, d.from - (d.kind == Dare::Fast ? 300 : 40));
            std::vector<Spot> s;
            for (int i = from; i < std::min(int(r.p.size()) - 1, d.to + 160); ++i)
                s.push_back({d.way, i, 0});
            const Route way(w, s, false);
            car.place(w, r.at(from).p, r.at(from).dir);
            Dares judge(w);
            Hands h;
            Autopilot bot{.push = .95f};
            for (int n = 0; n < 400 * 45 && judge.last.since > 50; ++n) {
                car.step(w, h(bot(way, car, 1 / 400.f), car, 1 / 400.f), 1 / 400.f);
                if (n % 6 == 0)
                    judge.step(car, true, {}, 0, c, 6 / 400.f);
            }
            got[best] = judge.last.score;
        }
        if (d.kind == Dare::Fast) {
            printf("      %-24s stock %d, built %d, stars at %d %d %d\n", d.name, got[0], got[1], d.need[0], d.need[1],
                   d.need[2]);
            unfair += got[0] < d.need[1] || got[1] < d.need[2];
        }
    }
    need(!lost && names.size() == g.dares.all.size(), "every dare is somewhere, under its own name",
         double(names.size()));
    need(sights == 9 && fast >= 12 && slides >= 8, "every sight has its star", sights);
    need(!crossing, "none in the middle of a crossing", crossing);
    need(!unfair, "every line can be crossed fast enough", unfair);
    // Points in a bend: a car held at an angle the whole way through, once at 35 degrees and once at 13
    auto through = [&](const Dare& d, float angle, Career& c) {
        Dares judge(w);
        Car car;
        for (float i = float(d.from) - 5; i < float(d.to) + 5; i += .1f) {
            const RoadPoint& p = w.roads[size_t(d.way)].at(int(i));
            const V3 at = p.p + p.dir * ((i - std::floor(i)) * World::kStep);
            car.place(w, at, p.dir * std::cos(angle) + p.right * std::sin(angle));
            car.vel = p.dir * 15;
            car.here = {d.way, int(i), 0};
            judge.step(car, true, {}, 0, c, .2f / 15);
        }
        return judge.last;
    };
    int hard = 0, easy = 0, twice = 0;
    for (const Dare& d : g.dares.all)
        if (d.kind == Dare::Slide) {
            Career c;
            const long before = c.money;
            easy += through(d, .23f, c).now > 1;
            const auto o = through(d, .62f, c);
            hard += o.now != 3;
            const long paid = c.money - before;
            through(d, .62f, c);
            twice += c.money - before != paid || paid != Dares::kPay[0] + Dares::kPay[1] + Dares::kPay[2];
        }
    need(!hard, "a bend taken well sideways all the way is three stars", hard);
    need(!easy, "a timid one is not", easy);
    need(!twice, "every star is paid once", twice);
    // Close passes: a chain pays more than its parts, and a knock loses it
    auto weave = [&](int cars, float gap, bool touch) {
        Career c;
        const long before = c.money;
        Dares judge(w);
        Car car;
        const RoadPoint& p = w.roads[0].at(300);
        car.place(w, p.p, p.dir);
        std::vector<Mover> all(size_t(cars), Mover{});
        for (int i = 0; i < cars; ++i)
            all[size_t(i)].pos = p.p + p.dir * (20 + 40 * float(i)) + p.right * (.95f + all[0].half + gap);
        for (int n = 0; n < 1200; ++n) {
            car.vel = p.dir * 28;
            car.pos += car.vel * .016f;
            judge.step(car, true, all, touch && n == 100 ? 1.f : 0.f, c, .016f);
        }
        return c.money - before;
    };
    need(weave(1, .5f, false) == Dares::worth(1) && weave(4, .5f, false) == Dares::worth(4) &&
             Dares::worth(4) > 4 * Dares::worth(1),
         "four in a row are worth more than four times one", double(weave(4, .5f, false)));
    need(weave(4, 3, false) == 0, "not with room to spare", double(weave(4, 3, false)));
    need(weave(4, .5f, true) < Dares::worth(4), "and a knock loses the chain", double(weave(4, .5f, true)));
    // Sights, everything, and the save
    g.drive();
    const long before = g.me.money;
    for (const Dare& d : g.dares.all)
        if (d.kind == Dare::Sight)
            g.dares.seen(d.at + V3{5, 0, 0}, g.me), g.dares.seen(d.at, g.me);
    need(g.me.money - before == 9 * Dares::kSightPay, "a sight is a sight once", double(g.me.money - before));
    for (const Dare& d : g.dares.all)
        g.me.dares[d.id] = d.need[2];
    need(g.dares.stars(g.me) == g.dares.most(), "all the stars there are", g.dares.most());
    const std::string file = (std::filesystem::temp_directory_path() / "usiku-dare-check.txt").string();
    g.me.neon = 3;
    Career back;
    need(g.me.save(file) && back.load(file) && back.dares == g.me.dares && back.neon == 3, "the save remembers",
         double(back.dares.size()));
    std::filesystem::remove(file);
    return bad != 0;
}
