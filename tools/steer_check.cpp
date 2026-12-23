// How a corner builds up: gradually, and the faster the car is going the longer it takes and the less sharp it gets.
#include "game/game.hpp"

#include <cstdio>
namespace {
int failed = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
    printf("%-74s %7.2f %7.2f  %s\n", what, a, b, ok ? "ok" : "FAIL");
    failed += !ok;
}
struct Turn {
    float early = 0, settled = 0, half = 0, most = 0, turned = 0, drift = 0; // g's, seconds, degrees
};
/// On a test bench, level and endless: what the hands and the tyres do, and nothing the road does.
Turn turn(const World& w, Model model, float kmh, bool hand, float held = 2.5f) {
    constexpr float dt = 1 / 400.f;
    Car c;
    c.s = factory(model);
    c.s.bench = true;
    c.place(w, {-4700, 500, 1600}, {0, 0, -1});
    Hands h;
    for (int i = 0; i < 400; ++i)
        c.step(w, h({}, c, dt), dt);
    const float v = kmh / 3.6f;
    c.vel = c.fwd() * v;
    for (Wheel& x : c.w)
        x.spin = v / c.s.radius;
    h.gear = c.gear = kmh < 60 ? 2 : kmh < 90 ? 3 : kmh < 130 ? 4 : 5;
    for (int i = 0; i < 200; ++i)
        c.step(w, h({.gas = true}, c, dt), dt);
    Turn t;
    const int n = int(held / dt);
    std::vector<float> g;
    V3 was = c.vel;
    const V3 first = norm(c.vel);
    for (int i = 0; i < n; ++i) {
        c.step(w, h({.gas = c.speed() < v, .right = true, .hand = hand && i < 200}, c, dt), dt);
        const V3 side = norm(cross(norm(V3{c.vel.x, 0, c.vel.z}), {0, 1, 0}));
        const float a = dot(c.vel - was, side) / dt / 9.81f;
        g.push_back(g.empty() ? a : g.back() + (a - g.back()) * .06f); // what a body in the seat would feel
        was = c.vel;
        t.drift = std::max(t.drift, std::fabs(c.drift()) * 57.3f);
        t.most = std::max(t.most, g.back());
    }
    for (int i = n * 2 / 3; i < n; ++i)
        t.settled += g[size_t(i)] / float(n - n * 2 / 3);
    t.early = g[size_t(.15f / dt)];
    for (int i = 0; i < n && !t.half; ++i)
        if (g[size_t(i)] > t.settled * .5f)
            t.half = float(i) * dt;
    t.turned = std::acos(std::clamp(dot(first, norm(c.vel)), -1.f, 1.f)) * 57.3f;
    return t;
}
struct Bench { // the same tarmac, driven by hand
    static constexpr float dt = 1 / 400.f;
    const World& w;
    Car c;
    Hands h;
    Bench(const World& world, Model m, float kmh = 0) : w(world) {
        c.s = factory(m);
        c.s.bench = true;
        c.place(w, {-4700, 500, 1600}, {0, 0, -1});
        go({}, 1);
        if (kmh <= 0)
            return;
        c.vel = c.fwd() * (kmh / 3.6f);
        for (Wheel& x : c.w)
            x.spin = kmh / 3.6f / c.s.radius;
        h.gear = c.gear = kmh < 130 ? 4 : 5;
        go({.gas = true}, .5f);
    }
    float turned = 0, slip = 0;
    void go(Keys k, float seconds) {
        turned = slip = 0;
        const int n = int(seconds / dt);
        for (int i = 0; i < n; ++i) {
            c.step(w, h(k, c, dt), dt);
            turned += std::fabs(c.om.y) * dt / 6.2831853f;
            slip += (c.w[2].slip + c.w[3].slip) / float(2 * n);
        }
    }
};
/// Small things done at speed, and big ones done standing still.
void tricks(const World& w, Model m) {
    for (float kmh : {110.f, 150.f}) {
        Bench b(w, m, kmh);
        b.go({.gas = true, .right = true}, .4f);
        b.go({.gas = true}, 1.6f);
        const float over = std::fabs(b.c.pos.x + 4700);
        check(over > 2.4f && over < 8, "  a short press moves it over by a lane or so", over);
        check(b.c.drift() < .03f, "  and it runs straight again after", b.c.drift());
    }
    Bench plain(w, m), wound(w, m);
    plain.go({.gas = true}, .6f);
    wound.go({.gas = true, .hand = true}, 1.5f);
    check(wound.c.speed() < .3f, "  held on the handbrake it stays, whatever the engine does", wound.c.speed() * 3.6f);
    const float low = wound.c.fwd().y;
    wound.go({.gas = true}, .6f);
    check(wound.c.speed() > plain.c.speed() * 1.8f && wound.c.speed() > (m == Model::Nyuki ? 3.7f : 4.8f),
          "  let go, it jumps", wound.c.speed() * 3.6f, plain.c.speed() * 3.6f);
    check(wound.c.fwd().y > low + .02f, "  with its nose in the air", wound.c.fwd().y, low);
    wound.go({.gas = true}, .5f);
    check(wound.c.speed() > (m == Model::Nyuki ? 6.6f : 8.f), "  and goes on pulling from there",
          wound.c.speed() * 3.6f);
    { // rolling along at 30, a tap now and then: it stays in a high gear and holds the pace
        Bench b(w, m, 40);
        b.h.gear = b.c.gear = 2;
        float low2 = 1e9f, top2 = 0, revs = 0;
        for (int i = 0; i < 60 * 14; ++i) {
            b.go({.gas = b.c.speed() < 8.3f}, 1 / 60.f);
            if (i > 60 * 6)
                low2 = std::min(low2, b.c.speed() * 3.6f), top2 = std::max(top2, b.c.speed() * 3.6f),
                revs = std::max(revs, b.c.rpm);
        }
        check(low2 > 27 && top2 < 34, "  30 can be held by tapping", low2, top2);
        check(revs < 3300, "  with the engine at ease", revs);
    }
    Bench d(w, m);
    d.go({.gas = true, .right = true, .hand = true}, .5f);
    d.go({.gas = true, .right = true}, 4);
    const V3 at = d.c.pos;
    d.go({.gas = true, .right = true}, 6);
    check(d.turned > 1.3f, "  on the spot it goes round and round", d.turned);
    check(d.slip > 3, "  with the back wheels smoking", d.slip);
    check(len(d.c.pos - at) < 14, "  and without wandering off", len(d.c.pos - at));
}
} // namespace
int main() {
    static const World w;
    for (Model m : {Model::Kifaru, Model::Nyuki}) {
        printf("%s\n", info(m).name);
        Turn before;
        for (float kmh : {50.f, 80.f, 120.f, 160.f, 200.f}) {
            if (m == Model::Nyuki && kmh > 130)
                continue;
            const Turn t = turn(w, m, kmh, false), h = turn(w, m, kmh, true);
            printf("  %3.0f km/h: %.2f g at .15 s, half of it after %.2f s, settles at %.2f, most %.2f; turned %.0f, "
                   "drift %.0f; handbrake: most %.2f, turned %.0f, drift %.0f\n",
                   kmh, t.early, t.half, t.settled, t.most, t.turned, t.drift, h.most, h.turned, h.drift);
            const float soft = t.most * (kmh < 60 ? .34f : .18f);
            check(t.early < soft, "  it leans in before it bites", t.early, soft);
            check(t.half > (kmh < 100 ? .17f : .26f), "  half of the corner takes a while to arrive", t.half);
            check(t.most < t.settled * 1.30f, "  and it does not lurch past what it settles at", t.most, t.settled);
            if (before.half > 0) {
                check(t.half > before.half - .02f, "  the faster, the later", t.half, before.half);
                check(t.turned < before.turned * .82f, "  the faster, the wider", t.turned, before.turned);
            }
            if (kmh > 100) { // a press is a bend, leaning on it is asking for trouble
                const Turn press = turn(w, m, kmh, false, .7f), lean = turn(w, m, kmh, false, 3.5f);
                check(press.drift < 7, "  a press does not slide it", press.drift);
                check(lean.drift > 25, "  lean on the key and the back lets go", lean.drift);
                if (kmh > 150)
                    check(press.most < 1.25f, "  and a press is no sharp corner at this speed", press.most);
            }
            if (kmh < 90)
                check(h.drift > 20, "  the handbrake still throws the tail out", h.drift);
            before = t;
        }
        tricks(w, m);
    }
    printf("%d failed\n", failed);
    return failed != 0;
}
