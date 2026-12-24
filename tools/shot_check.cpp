// One shot runs into the next: the eye goes round the car and not through it, never jumps, and gets there.
#include "app/join.hpp"

#include <cstdio>
namespace {
int failures = 0;
void need(bool ok, const char* what, float got) {
    printf("%s  %s: %.3f\n", ok ? "  ok" : "FAIL", what, double(got));
    failures += !ok;
}
constexpr float dt = 1 / 60.f, kWide = 1.78f;
View from(V3 car, float angle, float far, float high) {
    const V3 eye = car + V3{std::sin(angle) * far, high, std::cos(angle) * far};
    return View(eye, car + V3{0, .6f, 0} - eye, {0, 1, 0}, 1, kWide, .3f, 5200);
}
} // namespace
int main() {
    float jump = 0, nearest = 9, snap = 0, end = 0, away = 0;
    for (float angle : {.4f, 1.6f, 2.8f, 3.14f, 4.5f, 6.f})
        for (float speed : {0.f, 40.f}) {
            Join j;
            V3 car{100, 5, 100};
            V3 eye{}, dir{};
            for (int i = 0; i < 120; ++i) {
                car.z += speed * dt;
                const bool later = i >= 10;
                const View want = later ? from(car, 0, 6, 1.6f) : from(car, angle, 8, .9f),
                           v = j.step(later ? Join::Play : Join::Grid, want, car, dt, kWide);
                if (i > 0) {
                    jump = std::max(jump, len(v.eye - car - eye) / dt);
                    snap = std::max(snap, std::acos(std::min(1.f, dot(v.dir, dir))) / dt);
                }
                eye = v.eye - car, dir = v.dir;
                nearest = std::min(nearest, std::hypot(eye.x, eye.z));
                away = std::max(away, std::acos(std::min(1.f, dot(v.dir, norm(car + V3{0, .6f, 0} - v.eye)))));
                end = std::max(end, i > 95 ? len(v.eye - want.eye) : 0);
            }
        }
    need(jump < 36, "the eye never jumps, metres a second round the car", jump);
    need(snap < 5, "nor does what it looks at, radians a second", snap);
    need(nearest > 5.5f, "it goes round the car, not through it, metres", nearest);
    need(away < .12f, "and keeps the car in the middle, radians", away);
    need(end == 0, "it gets there", end);
    Join j;
    V3 car{};
    j.step(Join::Play, from(car, 0, 6, 1.6f), car, dt, kWide);
    car.x = 900;
    const View far = from(car, 2, 6, 1.6f);
    need(len(j.step(Join::Grid, far, car, dt, kWide).eye - far.eye) == 0, "somewhere else is a plain cut", 0);
    Join m;
    m.step(Join::Menu, from(car, 0, 6, 1.6f), car, dt, kWide);
    need(len(m.step(Join::Play, far, car, dt, kWide).eye - far.eye) == 0, "the menu has its own way in", 0);
    return failures != 0;
}
