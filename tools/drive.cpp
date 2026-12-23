// Drives the car with on/off keys only and prints what a tester would write down.
#include "sim/autopilot.hpp"
#include "sim/sway.hpp"
#include "sim/traffic.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
constexpr float dt = 1 / 400.f;
int failures = 0;
/// The numbers above are for people; these limits are what the test holds the car to.
void expect(bool ok, const char* what) {
    if (ok)
        return;
    printf("  FAILED: %s\n", what);
    ++failures;
}
World W;
/// The tea-country loop as a closed circuit.
Route circuit() {
    const int k = W.roadNamed("Majani Loop");
    std::vector<Spot> s;
    for (int i = 0; i < int(W.roads[size_t(k)].p.size()); ++i)
        s.push_back({k, i, 0});
    return Route(W, s, true);
}
Route T;
struct Run {
    Car c;
    Hands h;
    float t = 0;
    explicit Run(int at = 10) {
        c.place(W, T.at(at).p, T.at(at).dir);
        for (int i = 0; i < 400; ++i)
            c.step(W, {}, dt);
    }
    void tick(const Keys& k) {
        c.step(W, h(k, c, dt), dt);
        t += dt;
    }
};
/// A car on the first straight road with a level field on its right: slides are thrown into it to learn about the car,
/// not about trees.
Run inField() {
    Run r;
    std::vector<Solid> near;
    for (const Road& road : W.roads)
        for (int i = 10;
             (road.kind == RoadKind::Rural || road.kind == RoadKind::Highway) && i + 75 < int(road.p.size()); i += 5) {
            bool clear = true;
            for (int k = 0; k <= 70 && clear; k += 7) {
                const RoadPoint& q = road.at(i + k);
                clear = std::fabs(q.curve) < 1 / 500.f && std::fabs(q.p.y - road.at(i).p.y) < 3 &&
                        !road.rail[size_t(i + k)];
                for (float out : {10.f, 28.f}) {
                    const V3 p = q.p + q.right * out;
                    W.solids(p, 10, near);
                    clear &= near.empty() && std::fabs(W.height(p.x, p.z) - q.p.y) < 2;
                }
            }
            if (!clear)
                continue;
            r.c.place(W, road.at(i).p, road.at(i).dir);
            for (int k = 0; k < 400; ++k)
                r.c.step(W, {}, dt);
            return r;
        }
    expect(false, "there is an open field somewhere");
    return r;
}
// A flat, endless road would hide the car's faults; these runs use the real start straight.
struct Lap {
    float time, worst, off, slideTime, top;
    int spins;
    bool done;
};
Lap lap(int skill, float push, bool trace = false) {
    Run r;
    Lap L{};
    Keys k;
    Autopilot bot{.skill = skill, .push = push};
    float spinT = 0;
    int last = 10;
    float far = 0;
    bool in = false;
    while (r.t < 400) {
        Car& c = r.c;
        const int here = T.nearest(c.pos, last);
        int d = here - last;
        const int n = int(T.p.size());
        if (d > n / 2)
            d -= n;
        if (d < -n / 2)
            d += n;
        far += float(d);
        last = here;
        if (far >= float(n)) {
            L.done = true;
            break;
        }
        k = bot(T, c, dt);
        r.tick(k);
        const float b = std::fabs(c.drift());
        L.worst = std::max(L.worst, b);
        L.top = std::max(L.top, c.speed());
        if (b > 0.21f && c.speed() > 8)
            L.slideTime += dt;
        const Ground g = W.ground(c.pos.x, c.pos.z);
        if (!g.road)
            L.off += dt;
        const bool spun = b > 1.35f || c.ahead() < -2;
        if (spun && !in)
            ++L.spins;
        in = spun;
        spinT = c.speed() < 2 && r.t > 5 ? spinT + dt : 0;
        if (spinT > 6) {
            if (trace)
                printf("  stuck at %d m, %.0f s\n", here * 2, r.t);
            break;
        }
        if ((trace && int(r.t / dt) % 400 == 0) ||
            (getenv("NEAR") && std::abs(here * 2 - atoi(getenv("NEAR"))) < 60 && int(r.t / dt) % 60 == 0))
            printf("  %5.1fs %5dm %4.0f km/h g%d %5.0frpm drift %4.0f off %.1f lat %.1f steer %.2f keys %d%d%d%d rear "
                   "%.1f %.1f front %.1f load %.0f %.0f %.0f %.0f up %.2f h %.2f\n",
                   r.t, here * 2, c.speed() * 3.6f, c.gear, c.rpm, c.drift() * 57.3f, L.off, g.lateral, r.c.steer,
                   k.gas, k.brake, k.left, k.right, r.c.w[2].spin * .33f, r.c.w[3].spin * .33f, r.c.w[0].spin * .33f,
                   r.c.w[0].load, r.c.w[1].load, r.c.w[2].load, r.c.w[3].load, r.c.up().y, r.c.pos.y - g.height);
    }
    L.time = r.t;
    return L;
}
void feel() {
    {
        Run r;
        const V3 p = r.c.pos;
        for (int i = 0; i < 2000; ++i)
            r.tick({});
        printf("standing still: moved %.3f m in 5 s, rides at %.2f m, wheels loaded %.0f %.0f %.0f %.0f N\n",
               len(r.c.pos - p), r.c.pos.y - W.height(r.c.pos.x, r.c.pos.z), r.c.w[0].load, r.c.w[1].load,
               r.c.w[2].load, r.c.w[3].load);
        expect(len(r.c.pos - p) < .02f, "a parked car stays where it is");
    }
    {
        Run r;
        float a = 0, b = 0, s = 0;
        while (r.t < 14) {
            r.tick({.gas = true});
            if (!a && r.c.speed() > 27.78f)
                a = r.t;
            if (!b && r.c.speed() > 55.6f)
                b = r.t;
        }
        const float v = r.c.speed();
        Run z; // from the line again: after fourteen seconds nobody has steered and the road has long turned away
        while (z.c.speed() < 29)
            z.tick({.gas = true});
        while (z.c.speed() > 27.78f)
            z.tick({.brake = true});
        expect(W.ground(z.c.pos.x, z.c.pos.z).road, "braking is measured on the road");
        const V3 p1 = z.c.pos;
        while (z.c.speed() > 0.5f)
            z.tick({.brake = true});
        (void)s;
        printf("0-100 in %.1f s, 0-200 in %.1f s, %.0f km/h after 14 s, 100-0 in %.0f m\n", a, b, v * 3.6f,
               len(z.c.pos - p1));
        expect(a > 5 && a < 6.5f, "0-100 takes 5 to 6.5 seconds");
        expect(len(z.c.pos - p1) < 52, "it stops from 100 within 52 metres");
    }
    { // hold one steering key at 80 km/h: how hard does it corner, and does it stay calm?
        Run r;
        while (r.c.speed() < 22)
            r.tick({.gas = true});
        float g = 0, by = 0;
        const float t0 = r.t;
        while (r.t < t0 + 1.0f) {
            r.tick({.gas = r.c.speed() < 22, .right = true});
            const float lat = std::fabs(r.c.om.y) * r.c.speed() / 9.81f;
            if (lat > 0.9f * g && !by && lat > 0.75f)
                by = r.t - t0;
            g = std::max(g, lat);
        }
        printf("key held at 80 km/h: %.2f g, reached in %.2f s, drift %.0f deg\n", g, by,
               std::fabs(r.c.drift()) * 57.3f);
        expect(g > 1.1f && by < .3f && std::fabs(r.c.drift()) < .2f, "a steering key turns hard and stays calm");
    }
    { // throw it: turn + handbrake for half a second, then only gas. Then let everything go.
        for (float v0 : {14.f, 20.f, 27.f}) {
            Run r = inField();
            while (r.c.speed() < v0)
                r.tick({.gas = true});
            float t0 = r.t;
            while (r.t < t0 + 0.45f)
                r.tick({.right = true, .hand = true});
            float peak = 0, lo = 9;
            while (r.t < t0 + 1.9f) {
                r.tick({.gas = true, .right = true});
                const float b = std::fabs(r.c.drift());
                peak = std::max(peak, b);
                if (r.t > t0 + 0.8f)
                    lo = std::min(lo, b);
            }
            const float held = std::fabs(r.c.drift());
            t0 = r.t;
            float back = -1, over = 0;
            const float sg = r.c.drift() > 0 ? 1.f : -1.f;
            while (r.t < t0 + 3) {
                r.tick({});
                const float b = r.c.drift() * sg;
                over = std::min(over, b);
                if (back < 0 && b < 0.07f)
                    back = r.t - t0;
            }
            printf("thrown in at %.0f km/h: peaks %.0f deg, never under %.0f, holds %.0f; let go: straight in %.2f s, "
                   "swings %.0f the other way\n",
                   v0 * 3.6f, peak * 57.3f, lo * 57.3f, held * 57.3f, back, -over * 57.3f);
            expect(peak < 1.15f && lo > .2f, "a thrown slide holds and does not spin");
            expect(back > 0 && back < 2.6f && -over < .26f, "letting go straightens it without fishtailing");
        }
    }
}
/// What makes a car feel heavy: it leans, dives and squats, the eye behind it lags, and the ground is never quite
/// still.
void weight() {
    auto against = [](const Car& c, V3 way) { // the ground's own slope does not count
        return std::asin(dot(way, W.ground(c.pos.x, c.pos.z).normal)) * 57.3f;
    };
    {
        Run r;
        for (int i = 0; i < 400; ++i)
            r.tick({});
        const float flat = against(r.c, r.c.fwd());
        Sway eye;
        eye.cut(r.c.vel);
        float up = 0, down = 0, behind = 0, near = 0;
        while (r.c.speed() < 25) {
            r.tick({.gas = true});
            eye.step(r.c.vel, dt);
            if (r.c.speed() < 14)
                up = std::max(up, against(r.c, r.c.fwd()) - flat), behind = std::max(behind, -dot(eye.off, r.c.fwd()));
        }
        while (r.c.speed() > 8) {
            r.tick({.brake = true});
            eye.step(r.c.vel, dt);
            down = std::max(down, flat - against(r.c, r.c.fwd())), near = std::max(near, dot(eye.off, r.c.fwd()));
        }
        printf("gas lifts the nose %.1f deg and leaves the eye %.2f m behind; brakes drop it %.1f, eye %.2f closer\n",
               up, behind, down, near);
        expect(up > 1.5f && up < 5, "it squats on the gas");
        expect(down > 2.8f && down < 7, "it dives on the brakes");
        expect(behind > .12f && near > .25f && near < .9f, "the eye feels both");
    }
    {
        Run r;
        while (r.c.speed() < 20)
            r.tick({.gas = true});
        Sway eye;
        eye.cut(r.c.vel);
        const float flat = against(r.c, r.c.right());
        float early = 0, lean = 0, out = 0;
        for (int i = 0; i < 280; ++i) { // .7 s, still on the road
            r.tick({.gas = r.c.speed() < 20, .right = true});
            eye.step(r.c.vel, dt);
            const float now = std::fabs(against(r.c, r.c.right()) - flat);
            if (i == 40)
                early = now;
            lean = std::max(lean, now);
            out = std::max(out, -dot(eye.off, r.c.right()));
        }
        printf("a turn at 72 km/h: leans %.1f deg after a tenth, %.1f in all, car %.2f m out from the eye\n", early,
               lean, out);
        expect(lean > 4 && lean < 9, "it leans in a turn");
        expect(early < lean * .5f, "and takes its time about it");
        expect(out > .2f, "the car moves out from the eye");
    }
    { // straight off the road at an angle: no step anywhere in what the tyres have or how the ground feels
        const int k = W.roadNamed("Majani Loop");
        const RoadPoint& p = W.at({k, 60, 0});
        const float width = W.roads[size_t(k)].half;
        float before = -1, biggest = 0, road = 0, land = 0;
        for (float o = 0; o < width + 14; o += .1f) {
            const V3 at = p.p + p.right * o;
            const float rough = W.ground(at.x, at.z).rough;
            biggest = std::max(biggest, before < 0 ? 0 : std::fabs(rough - before));
            before = rough;
            (o < 1 ? road : land) = rough;
        }
        printf("bumps: %.1f mm on the road, %.1f mm on the land, never more than %.2f mm between two hands' widths\n",
               road * 1e3f, land * 1e3f, biggest * 1e3f);
        expect(road > .002f && road < .014f, "even a good road is not glass");
        expect(land > road * 1.9f, "the land is rougher");
        expect(biggest < .0012f, "one becomes the other bit by bit");
        Car c;
        c.place(W, p.p + p.right * (width - 1.5f), norm(p.dir + p.right * .25f));
        c.vel = c.fwd() * 16;
        for (Wheel& w : c.w)
            w.spin = 16 / c.s.radius;
        float jump = 0, gone = 0, first = c.w[0].ground, last = first, rolled = 0, half = 0;
        for (int i = 0; i < 1200; ++i) {
            c.step(W, {}, dt);
            float mean = 0;
            for (const Wheel& w : c.w)
                mean += w.ground / 4;
            jump = std::max(jump, std::fabs(mean - last));
            last = mean;
            if (mean < first - .02f)
                rolled += c.speed() * dt;
            if (!half && mean < .82f)
                half = rolled;
            gone = c.rough;
        }
        printf("rolling off it: grip %.2f to %.2f, half of that after %.1f m, never more than %.4f in one step\n",
               first, last, half, jump);
        expect(last < .75f && gone > .6f, "it ends up out in the rough");
        expect(half > 2 && half < 14 && jump < .01f, "the tyres lose the road over some metres");
    }
}
void laps(bool trace, int which) {
    auto show = [&](int skill, float p) {
        const Lap L = lap(skill, p, trace && which == skill && p == .75f);
        printf(
            "%s lap at %2.0f%%: %s %.1f s, top %.0f km/h, sliding %.1f s, widest %.0f deg, off road %.1f s, spins %d\n",
            skill ? "sideways" : "tidy    ", p * 100, L.done ? "done" : "FAILED", L.time, L.top * 3.6f, L.slideTime,
            L.worst * 57.3f, L.off, L.spins);
        return L;
    };
    for (float p : {.6f, .75f, .9f}) {
        const Lap L = show(0, p);
        if (p < .8f) // at 90% the tester overdrives; that lap is only reported
            expect(L.done && L.off < 1 && L.spins == 0, "a tidy lap is finished, and cleanly");
    }
    // One thrown lap can end in a ditch over the last digit of a sum, and does so differently on every processor.
    // Whether the car can be driven like this shows in several.
    int home = 0;
    float sideways = 0;
    for (float p : {.60f, .65f, .70f, .75f, .80f}) {
        const Lap L = show(1, p);
        home += L.done;
        sideways += L.slideTime;
    }
    expect(home >= 4, "at least four of five laps thrown sideways are finished without help");
    expect(sideways > 35, "and they really are sideways");
}
void town() {
    { // two minutes of town traffic: nobody drives through anybody, leaves the road, or freezes for good
        Traffic f;
        const auto drive = W.path({W.roadNamed("Uhuru Avenue"), 60, 0}, {W.roadNamed("Harambee Avenue"), 700, 0});
        const Route route(W, drive, false);
        Car c;
        c.place(W, route.at(4).p - route.at(4).right * 2.5f, route.at(4).dir);
        Hands h;
        Autopilot bot{.push = .45f, .lane = -2.5f};
        std::vector<Car*> cars{&c};
        int horns = 0, knocks = 0, overlap = 0, lost = 0, still = 0;
        size_t most = 0, seen = 0;
        float was = 0;
        bool sane = true;
        const auto t0 = std::chrono::steady_clock::now();
        for (int tick = 0; tick < 120 * 400; ++tick) {
            c.step(W, h(bot.at > int(route.p.size()) - 20 ? Keys{.brake = c.speed() > 1} : bot(route, c, dt), c, dt),
                   dt);
            if (tick % 4)
                continue;
            f.step(W, cars, dt * 4);
            knocks += c.crash > was + .05f;
            was = c.crash;
            most = std::max(most, f.all.size());
            for (const Mover& m : f.all) {
                horns += m.horn > 0 && m.horn < dt * 6;
                sane &= std::isfinite(m.pos.x + m.v);
            }
            if (tick % 400 == 0 && tick > 4000)
                for (size_t i = 0; i < f.all.size(); ++i) {
                    ++seen;
                    const Mover& m = f.all[i];
                    lost += W.clear(m.pos.x, m.pos.z) > 2.5f;
                    still += m.waited > 30;
                    for (size_t k = i + 1; k < f.all.size(); ++k)
                        overlap += len(m.pos - f.all[k].pos) < std::max(m.half, f.all[k].half) * 1.6f;
                }
        }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        printf("town for 2 min: up to %zu around, %d knocks, %d hoots; of %zu looks %d were inside another, %d off the "
               "road, %d stuck; %.1f%% of a core; I went %d m\n",
               most, knocks, horns, seen, overlap, lost, still, ms / 1200, bot.at * 2);
        expect(sane && std::isfinite(c.pos.x), "numbers stay sane");
        expect(most > 20, "the town is busy");
        expect(float(overlap + lost) < .02f * float(seen), "traffic stays apart and on the road");
        expect(float(still) < .02f * float(seen), "nobody is stuck for half a minute");
        expect(horns < 40, "they are patient");
    }
}
/// Drives into one of each kind of thing out there: the right material is reported, and once, not once a step.
void blows() {
    struct Want {
        ThingKind kind;
        const char* name;
        Stuff on;
    };
    for (const Want& want :
         {Want{ThingKind::Rock, "rock", Stuff::Stone}, Want{ThingKind::Pole, "pole", Stuff::Steel},
          Want{ThingKind::Fence, "fence", Stuff::Wood}, Want{ThingKind::Container, "container", Stuff::Steel},
          Want{ThingKind::Acacia, "tree", Stuff::Tree}, Want{ThingKind::House, "house", Stuff::Stone}}) {
        int tried = 0, right = 0, most = 0;
        for (int tz = 0; tz < W.tilesAcross() && tried < 12; ++tz)
            for (int tx = 0; tx < W.tilesAcross() && tried < 12; ++tx)
                for (const Thing& t : W.things(tx, tz)) {
                    if (t.kind != want.kind || tried >= 12)
                        continue;
                    V3 way, from;
                    bool clear = false;
                    for (int side = 0; side < 4 && !clear; ++side) { // whichever side has room to come from
                        const float turn = t.face + float(side) * 1.5708f;
                        way = {std::sin(turn), 0, std::cos(turn)};
                        from = t.o - way * ((side % 2 ? t.w : t.d) + 8);
                        std::vector<Solid> near;
                        W.solids(from, 2.4f, near);
                        clear = near.empty() && std::fabs(W.height(from.x, from.z) - t.o.y) < 1;
                    }
                    if (!clear)
                        continue;
                    Car c;
                    c.place(W, from, way);
                    c.vel = way * 12;
                    for (Wheel& w : c.w)
                        w.spin = 12 / c.s.radius;
                    Stuff first{};
                    Controls lean;
                    lean.throttle = .6f;
                    for (int i = 0; i < 1000; ++i) { // and keeps leaning on it with its foot down
                        c.step(W, lean, dt);
                        if (c.blow.count == 1)
                            first = c.blow.on;
                    }
                    if (!c.blow.count)
                        continue;
                    ++tried;
                    right += first == want.on;
                    most = std::max(most, int(c.blow.count));
                    break;
                }
        printf("into a %-12s %d times: right material %d times, never more than %d blows\n", want.name, tried, right,
               most);
        expect(tried >= 5, "there are enough of them to drive into");
        expect(right >= tried - 1, "a crash knows what it was with");
        expect(most <= 6, "leaning on something is not a drum roll");
    }
}
void wall() {
    { // into a building at 70 km/h: stop, stay outside, and stay in one piece
        const Thing* wall = nullptr;
        for (const Thing& t : W.things(W.tileOf(60), W.tileOf(60)))
            if (t.kind == ThingKind::Block || t.kind == ThingKind::Tower)
                wall = &t;
        expect(wall, "there is a building in the middle of town");
        if (wall) {
            const V3 z{std::sin(wall->face), 0, std::cos(wall->face)};
            Car c;
            c.place(W, wall->o + z * (wall->d + 9), z * -1.f);
            c.vel = z * -19.4f;
            for (Wheel& w : c.w)
                w.spin = 19.4f / c.s.radius;
            float hard = 0;
            for (int i = 0; i < 800; ++i) {
                c.step(W, {}, dt);
                hard = std::max(hard, c.crash);
            }
            const float gap = dot(c.pos - wall->o, z) - wall->d;
            printf("into a wall at 70: knock %.2f, ends %.1f m in front of it, still doing %.0f km/h, upright %.2f\n",
                   hard, gap, c.speed() * 3.6f, c.up().y);
            expect(hard > .8f && gap > .7f && c.speed() < 6 && c.up().y > .9f, "a wall stops the car");
        }
    }
}
/// The box and the engine: always another change to come, and a lifted foot is held back by the engine.
void gears() {
    const int k = W.roadNamed("Barabara ya Kaskazini"); // a kilometre and a half, dead straight
    auto away = [&](Run& r) { r.c.place(W, W.at({k, 12, 0}).p, W.at({k, 12, 0}).dir); };
    Run r;
    away(r);
    int ups = 0, was = 1;
    float least = 9999;
    for (int i = 0; i < int(16 / dt) && r.c.speed() < 52; ++i) {
        r.tick({.gas = true});
        if (r.c.gear > was)
            ++ups, was = r.c.gear;
        if (r.c.speed() > 20 && r.c.shifting <= 0)
            least = std::min(least, r.c.rpm);
    }
    printf("flat out to %.0f km/h: %d changes up, never under %.0f rpm\n", r.c.speed() * 3.6f, ups, least);
    expect(ups >= 4 && least > 4300, "it keeps changing up, and keeps its revs");
    r = Run();
    away(r);
    while (r.c.speed() < 38)
        r.tick({.gas = true});
    while (r.c.speed() > 33)
        r.tick({.brake = true});
    for (int i = 0; i < 200; ++i) // back on the gas for a moment, as anybody driving would be
        r.tick({.gas = true});
    const int held = r.c.gear;
    const float from = r.c.speed(), revs = r.c.rpm;
    int highest = held, downs = 0;
    float after = 0;
    was = held;
    float t = 0;
    for (; t < 30 && r.c.speed() > 12; t += dt) {
        r.tick({});
        if (t < 1)
            after = r.c.speed();
        highest = std::max(highest, r.c.gear);
        if (r.c.gear < was)
            ++downs;
        was = r.c.gear;
    }
    printf("foot off at %.0f km/h and %.0f rpm: slows %.1f m/s in the first second, %d changes down, 43 km/h after "
           "%.0f s\n",
           from * 3.6f, revs, from - after, downs, t);
    expect(highest == held, "lifting off never changes up");
    expect(from - after > .9f && from - after < 3, "the engine holds it back");
    expect(downs >= 1 && t < 25, "and it comes down through the box");
}
/// drive [feel|gears|laps|town|wall|trace <0|1>]: no name runs everything. Tests run the parts side by side.
int main(int argc, char** argv) {
    T = circuit();
    const std::string part = argc > 1 ? argv[1] : "all";
    const bool all = part == "all";
    if (all || part == "feel")
        feel();
    if (all || part == "gears")
        gears();
    if (all || part == "weight")
        weight();
    if (all || part == "laps" || part == "trace")
        laps(part == "trace", argc > 2 ? atoi(argv[2]) : 0);
    if (all || part == "town")
        town();
    if (all || part == "wall")
        wall();
    if (all || part == "blows")
        blows();
    return failures != 0;
}
