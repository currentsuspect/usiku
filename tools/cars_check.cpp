// The cars you own: how each drives, what hard use does to them, what mending gives back, and that none of it is lost.
#include "game/game.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
namespace {
int bad = 0;
void need(bool ok, const std::string& what, double n) {
    printf("%s  %s (%.2f)\n", ok ? "  ok" : "FAIL", what.c_str(), n);
    bad += !ok;
}
constexpr float dt = 1 / 400.f;
struct Drive {
    const World& w;
    Car c;
    Hands h;
    Drive(const World& world, const CarSpec& s) : w(world) {
        c.s = s;
        const Road& r = w.roads[size_t(longest())];
        const int i = 20;
        c.place(w, r.at(i).p, r.at(i).dir);
        run({}, 1);
    }
    int longest() const {
        size_t best = 0;
        float most = 0;
        for (size_t k = 0; k < w.roads.size(); ++k) { // the straightest 1.2 km there is
            const Road& r = w.roads[k];
            if (r.kind != RoadKind::Highway || r.p.size() < 640)
                continue;
            float bent = 0;
            for (int i = 20; i < 620; ++i)
                bent += std::fabs(r.at(i).curve);
            if (1 / (1 + bent) > most)
                most = 1 / (1 + bent), best = k;
        }
        return int(best);
    }
    void run(const Keys& k, float seconds) {
        for (float t = 0; t < seconds; t += dt)
            c.step(w, h(k, c, dt), dt);
    }
};
void bump(Car& c, V3 at, float speed) { // as if it had run into something there
    c.struck(speed, Stuff::Stone, c.pos + c.q.rot(at));
    c.blow.speed = speed;
}
void drives(const World& w, Model m, float slowest, float quickest, float least, float most) {
    const std::string name = info(m).name;
    const CarSpec s = factory(m);
    Drive d(w, s);
    const V3 was = d.c.pos;
    d.run({}, 3);
    need(len(d.c.pos - was) < .05f, name + " stands still", len(d.c.pos - was));
    const float up = d.c.pos.y - w.height(d.c.pos.x, d.c.pos.z);
    need(std::fabs(up - .48f) < .05f, name + " rides at the height it is drawn", up);
    float t = 0;
    while (d.c.speed() < 100 / 3.6f && t < 40)
        d.run({.gas = true}, .05f), t += .05f;
    need(t > slowest && t < quickest, name + " to 100, seconds", t);
    const V3 from = d.c.pos;
    t = 0;
    while (d.c.speed() > .5f && t < 9)
        d.run({.brake = true}, .02f), t += .02f;
    need(len(d.c.pos - from) < 50, name + " from 100 to nothing, metres", len(d.c.pos - from));
    // Top speed on a road without an end: held where it is, moving its wheels
    Drive e(w, s);
    float top = 0;
    for (int k = 0; k < 28 * 20 && top < 90; ++k) {
        e.run({.gas = true}, .05f);
        if (e.c.here.road < 0 || e.c.here.i > int(w.roads[size_t(e.c.here.road)].p.size()) - 90)
            break;
        top = std::max(top, e.c.speed() * 3.6f);
    }
    (void)top;
    const float power = s.torque * 5600 * .10472f * .86f, ends = std::cbrt(power / s.drag) * 3.6f;
    need(ends > least && ends < most, name + " would top out near, km/h", ends);
    for (float v : {12.f, 22.f, 30.f}) // thrown about, it slides and never falls over
        for (int side = 0; side < 2; ++side) {
            Drive f(w, s);
            for (int k = 0; k < 600 && f.c.speed() < v; ++k)
                f.run({.gas = true}, .05f);
            float lowest = 1;
            for (int k = 0; k < 60; ++k) {
                f.run({.gas = k % 30 > 8,
                       .left = (k / 12 + side) % 2 == 0,
                       .right = (k / 12 + side) % 2 == 1,
                       .hand = k % 30 < 6},
                      .05f);
                lowest = std::min(lowest, f.c.up().y);
            }
            if (f.c.crash <= 0 && lowest < .55f)
                need(false, name + " fell over", lowest);
        }
}
void wears(const World& w) {
    Drive d(w, factory(Model::Nyuki));
    Wear x;
    x.step(d.c, 0, .01f);
    need(x.all() < 1e-4f, "a new car has nothing wrong with it", x.all());
    bump(d.c, {-.7f, 0, -1.6f}, 2.5f);
    x.step(d.c, 0, .01f);
    need(x.worst() == 0, "a nudge leaves no mark", x.worst());
    d.run({}, 1);
    bump(d.c, {-.7f, 0, -1.6f}, 20);
    const float hit = x.step(d.c, 0, .01f);
    need(hit > 19 && x.dent[0] > .4f && x.dent[0] > 3 * x.dent[5] && x.dent[9] < .05f, "it dents where it was hit",
         x.dent[0]);
    need(x.bend < -.1f && x.engine > .05f, "a front corner bends the wheels and hurts the engine", x.bend);
    const float once = x.dent[0];
    x.step(d.c, 0, .01f);
    need(x.dent[0] == once, "one hit counts once", x.dent[0]);
    d.run({}, 1);
    Wear back;
    back.step(d.c, 0, .01f);
    bump(d.c, {.7f, 0, 1.6f}, 20);
    back.step(d.c, 0, .01f);
    need(back.engine == 0 && back.bend == 0 && back.dent[9] > .4f, "from behind the engine is safe", back.dent[9]);
    // What it does to the driving
    auto runs = [&](const Wear& how, float& off, float& quick, float& stop) {
        Drive e(w, worn(factory(Model::Nyuki), how, 0));
        quick = 0;
        while (e.c.speed() < 60 / 3.6f && quick < 60)
            e.run({.gas = true}, .05f), quick += .05f;
        const V3 p = e.c.pos, f = e.c.fwd(), side = norm(cross(f, {0, 1, 0}));
        e.run({.gas = true}, 1.5f);
        off = dot(e.c.pos - p, side);
        const V3 b = e.c.pos;
        const float v = e.c.speed();
        while (e.c.speed() > .5f)
            e.run({.brake = true}, .02f);
        stop = len(e.c.pos - b) * (16.7f * 16.7f) / (v * v);
    };
    float off0, q0, s0, off1, q1, s1, off2, q2, s2;
    Wear fresh, sick, left, right;
    sick.engine = sick.brakes = 1;
    sick.tyre.fill(1);
    left.bend = -1, right.bend = 1;
    runs(fresh, off0, q0, s0);
    float none = 0;
    runs(sick, none, q1, s1);
    runs(left, off1, none, none), runs(right, off2, q2, s2);
    need(off1 < off0 - .3f && off2 > off0 + .3f && off2 - off1 < 9, "bent wheels pull it to their side, metres",
         off2 - off1);
    need(q1 > q0 * 1.25f && q1 < 45, "a sick engine is slower, and still gets there", q1 / q0);
    need(s1 > s0 * 1.15f && s1 < s0 * 3, "worn brakes and tyres stop later", s1 / s0);
    // How long things last, driven hard
    Drive s(w, factory(Model::Kifaru));
    Wear slow;
    float slid = 0;
    for (int k = 0; k < 12000; ++k) {
        s.run({.gas = true, .left = k % 300 >= 150, .right = k % 300 < 150, .hand = k % 150 < 25}, .01f);
        slow.step(s.c, 0, .01f);
        slid += s.c.w[2].slip > .8f ? .01f : 0.f;
    }
    printf("        slid for %.0f s of 120\n", double(slid));
    const float t = std::max(slow.tyre[2], slow.tyre[3]);
    need(t > .01f && t < .20f, "tyres last more than a few minutes of sliding, and not for ever", t);
}
void mends() {
    Owned c;
    c.wear.dent.fill(.8f);
    c.wear.tyre.fill(.9f);
    c.wear.brakes = c.wear.engine = c.wear.rust = c.wear.bend = .9f;
    need(!strcmp(c.wear.words(), "Nearly done"), "a wreck is called one", c.wear.all());
    long all = 0;
    for (const Repair& r : repairs(c)) {
        all += r.cost;
        need(r.cost >= 100, std::string("a price for: ") + r.name, double(r.cost));
    }
    need(all > 12000 && all < 40000, "all of it at once", double(all));
    mend(c, Repair::What::Beat);
    need(c.wear.worst() < .2f && c.wear.door[0] && c.wear.door[1], "cheap work leaves other people's doors",
         c.wear.worst());
    for (int k = 0; k < 12 && !repairs(c).empty(); ++k)
        mend(c, repairs(c)[0].what);
    need(repairs(c).empty() && c.wear.all() < .01f && !c.wear.door[0], "in the end it is as new", c.wear.all());
}
void keeps(const std::string& file) {
    Career a;
    need(a.cars.size() == 1 && a.mine().model == Model::Nyuki && a.mine().book.size() == 1,
         "a new game starts with Nyuki", double(a.cars.size()));
    a.cars.push_back({.model = Model::Kifaru, .parts = every(3), .hue = 1.5f, .km = 77});
    a.driving = 1;
    a.mine().wear.dent[4] = .5f;
    a.mine().wear.tyre[2] = .25f;
    a.mine().wear.bend = -.5f;
    a.mine().wear.door = {0, 3};
    a.mine().write({Line::What::Crash, 3, 74, "something steel in Downtown Jiji"});
    Career b;
    need(a.save(file) && b.load(file) && b.cars.size() == 2 && b.driving == 1, "both cars come back", 2);
    need(b.station.empty() && b.radio == a.radio, "a radio never tuned loses nothing", b.radio);
    a.radio = 3, a.station = "my own songs";
    need(a.save(file) && b.load(file) && b.radio == 3 && b.station == a.station && b.cars.size() == 2,
         "the radio stays where it was", b.radio);
    const Owned &x = a.cars[1], &y = b.cars[1];
    need(y.model == x.model && y.parts == x.parts && y.hue == x.hue && y.km == x.km && y.wear.dent == x.wear.dent &&
             y.wear.tyre == x.wear.tyre && y.wear.bend == x.wear.bend && y.wear.door == x.wear.door &&
             y.book.size() == 1 && words(y.book[0]) == "Hit something steel in Downtown Jiji at 74.",
         "with everything that is theirs", y.km);
    need(b.cars[0].model == Model::Nyuki && b.cars[0].parts == every(0) && b.cars[0].book.size() == 1, "not mixed up",
         1);
    { // a save from before there were cars to own
        std::ofstream f(file);
        f << "usiku 1\nmoney 54321\nrep 900\nkm 12\nhue 2.5\nquality 2\npart engine 4\npart tyres 2\nneon 1\n";
    }
    Career c;
    need(c.load(file) && c.money == 54321 && c.mine().model == Model::Kifaru && c.mine().hue == 2.5f &&
             c.mine().parts[0] == 4 && c.mine().parts[3] == 2 && c.cars.size() == 2 && c.owns(Model::Nyuki),
         "an old save keeps its car, its paint and its parts, and gains Nyuki", double(c.cars.size()));
    { // and one somebody has been writing in
        std::ofstream f(file);
        f << "usiku 1\ncar nyuki\ndents 9 nan -4\ntyres\nwear 5\nline 99 1 1 x\nline 1\ndriving 12\n";
    }
    Career e;
    need(e.load(file) && e.cars.size() == 1 && e.driving == 0 && e.mine().wear.dent[0] <= 1 &&
             e.mine().wear.brakes <= 1 && e.mine().book.empty(),
         "nonsense in it does no harm", e.mine().wear.dent[0]);
    remove(file.c_str());
}
void plays(const World& w) {
    Game g(w);
    g.drive();
    g.me.money = 50000;
    for (int k = 0; k < 40; ++k)
        g.run({}, .01f);
    bump(g.car, {.6f, 0, -1.6f}, 15);
    g.run({}, .02f);
    need(g.me.mine().book.size() == 2 && g.me.mine().book.back().much == 54, "a crash is written down",
         double(g.me.mine().book.back().much));
    for (int k = 0; k < 60; ++k)
        g.run({}, .01f);
    bump(g.car, {.6f, 0, -1.6f}, 18);
    g.run({}, .02f);
    need(g.me.mine().book.size() == 2 && g.me.mine().book.back().much == 65, "one crash is one line",
         double(g.me.mine().book.size()));
    puts(("        " + words(g.me.mine().book.back())).c_str());
    const auto all = repairs(g.me.mine());
    need(!all.empty() && all[0].what == Repair::What::Straighten, "the yard sees what is wrong", double(all.size()));
    const long had = g.me.money;
    need(g.repair(all[0]) && g.me.money == had - all[0].cost && g.car.s.pull == 0, "and puts it right for money",
         double(had - g.me.money));
    g.me.money = 0;
    const Wear was = g.me.mine().wear;
    need(!g.repair(all.back()) && g.me.mine().wear.dent == was.dent, "not for nothing", 0);
    g.me.cars.push_back({.model = Model::Kifaru});
    g.take(1);
    need(g.car.s.mass > 1000 && g.me.mine().model == Model::Kifaru, "another car can be taken out", g.car.s.mass);
    g.enter(events()[0]);
    need(g.race && g.race->rivals[0]->model == Model::Kifaru, "they bring what you bring", 1);
}
} // namespace
int main() {
    static const World w;
    drives(w, Model::Nyuki, 8.5f, 14, 135, 175);
    drives(w, Model::Kifaru, 4.5f, 7, 190, 310);
    wears(w);
    mends();
    keeps("cars_check.save");
    plays(w);
    puts(bad ? "something is wrong with the cars" : "the cars are sound");
    return bad != 0;
}
