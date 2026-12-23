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
            const float soft = t.settled * (kmh < 60 ? .34f : .18f);
            check(t.early < soft, "  it leans in before it bites", t.early, soft);
            check(t.half > (kmh < 100 ? .17f : .26f), "  half of the corner takes a while to arrive", t.half);
            check(t.most < t.settled * 1.30f, "  and it does not lurch past what it settles at", t.most, t.settled);
            if (before.half > 0) {
                check(t.half > before.half - .02f, "  the faster, the later", t.half, before.half);
                check(t.turned < before.turned * .82f, "  the faster, the wider", t.turned, before.turned);
            }
            if (kmh > 150) {
                check(t.settled < 1.02f, "  no sharp corner at this speed", t.settled);
                check(t.drift < 7, "  nor a slide out of nothing but the key", t.drift);
            }
            if (kmh < 90)
                check(h.drift > 20, "  the handbrake still throws the tail out", h.drift);
            before = t;
        }
    }
    printf("%d failed\n", failed);
    return failed != 0;
}
