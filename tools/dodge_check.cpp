// Nobody on the pavement is ever driven through, however the car comes at them, and they go back to what they were
// doing.
#include "sim/dodge.hpp"

#include <cstdio>
int main() {
    int bad = 0;
    auto need = [&](bool ok, const char* what, float n) {
        printf("%s  %s (%.2f)\n", ok ? "  ok" : "FAIL", what, double(n));
        bad += !ok;
    };
    constexpr float dt = 1 / 60.f;
    float touched = 0, jerk = 0, away = 0;
    int runs = 0, still = 0;
    for (float speed : {3.f, 9.f, 16.f, 25.f, 38.f, 55.f})
        for (float off : {-1.6f, -.9f, -.3f, 0.f, .02f, .5f, 1.2f})
            for (float slide : {0.f, .5f, 1.4f})
                for (float weave : {0.f, .5f}) {
                    Dodge d;
                    ++runs;
                    V3 car{0, .5f, 60}, was{off, 0, 0};
                    for (float t = 0; t < 60 / speed + 14; t += dt) {
                        const V3 vel{weave * std::sin(t * 5) * 2, 0, -speed},
                            f = norm(V3{std::sin(slide), 0, -std::cos(slide)});
                        car += vel * dt;
                        const V3 at = d.step(1, {off, 0, 0}, {{car, f, vel}}, dt), q = at - car, r{-f.z, 0, f.x};
                        // Inside the metal itself, seen from above
                        const float in = std::min(.92f - std::fabs(dot(q, r)), 2.12f - std::fabs(dot(q, f)));
                        touched = std::max(touched, in);
                        jerk = std::max(jerk, len(at - was) / dt);
                        away = std::max(away, len(at - V3{off, 0, 0}));
                        was = at;
                    }
                    still += len(was - V3{off, 0, 0}) > .1f;
                }
    need(touched <= 0, "no car passes through anybody, metres deep", std::max(0.f, touched));
    need(jerk < 9, "they leap, they do not vanish, m/s", jerk);
    need(away < 7, "and no further than they have to, metres", away);
    need(still == 0, "everybody walks back afterwards", float(still));
    {
        Dodge d;
        for (int i = 0; i < 300; ++i)
            d.step(1, {3.5f, 0, 0}, {{{0, .5f, 40 - 16 * dt * float(i)}, {0, 0, -1}, {0, 0, -16}}}, dt);
        need(!d.of(1), "a car that keeps to its road frightens nobody", 0);
        d.step(2, {0, 0, 0}, {{{0, .5f, 3}, {0, 0, -1}, {}}}, dt);
        need(!d.of(2), "nor does one that stands still", 0);
    }
    printf("      %d ways of being driven at\n", runs);
    return bad != 0;
}
