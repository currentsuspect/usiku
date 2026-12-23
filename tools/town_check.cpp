// The town and the car, side by side: rolling along you hear the street, and only a hard foot covers it.
#include "audio/cooling.hpp"
#include "audio/sound.hpp"
#include "audio/town.hpp"

#include <cmath>
#include <cstdio>
#include <vector>
namespace {
constexpr float kRate = 48000;
int failed = 0;
void check(bool ok, const char* what, double a, double b = 0) {
    printf("%-66s %7.1f %7.1f  %s\n", what, a, b, ok ? "ok" : "FAIL");
    failed += !ok;
}
template <class F> double loud(float seconds, F make) { // decibels, after a second to settle; -99 if it ever breaks
    std::vector<float> b(2048);
    double e = 0;
    int n = 0;
    const int blocks = int(seconds * kRate / 1024);
    for (int i = 0; i < blocks; ++i) {
        std::fill(b.begin(), b.end(), 0.f);
        make(b.data(), 1024);
        for (float x : b)
            if (!std::isfinite(x) || std::fabs(x) > 1.4f)
                return -99;
            else if (i > 47)
                e += double(x) * double(x), ++n;
    }
    return 10 * std::log10(e / n + 1e-12);
}
} // namespace
int main() {
    auto car = [](float rpm, float foot, float speed) {
        CarSound c(kRate);
        Hear h;
        h.rpm = rpm, h.load = foot, h.throttle = foot, h.boost = foot * foot, h.speed = speed;
        return loud(8, [&](float* b, int n) { c.render(h, b, n); });
    };
    double street[2];
    for (int night = 0; night < 2; ++night) {
        CarSound c(kRate);
        Town t(kRate);
        Hear h;
        Streets s;
        h.running = 0, h.village = .8f, h.dark = float(night);
        s.busy = 1, s.dark = float(night);
        street[night] = loud(60, [&](float* b, int n) { c.render(h, b, n), t.render(s, b, n, 1); });
        int kinds = 0;
        for (int k = 0; k < int(Town::What::Count); ++k)
            kinds += t.heard(Town::What(k)) > 0;
        check(kinds >= 4, night ? "at night, things that happen in a minute" : "by day, things that happen in a minute",
              kinds);
    }
    check(street[0] > -32 && street[0] < -22, "a street by day is there to be heard", street[0]);
    check(street[1] > -34 && street[1] < street[0] + 1, "and a quieter one at night", street[1], street[0]);
    { // Rain in town is rain on tin
        auto roofs = [](float rain) {
            Town t(kRate);
            Streets s;
            s.busy = 1, s.rain = rain, s.dark = 1;
            return loud(12, [&](float* b, int n) { t.render(s, b, n, 1); });
        };
        const double dry = roofs(0), light = roofs(.25f), pours = roofs(1);
        check(light > dry - 6 && light < pours - 2, "a shower patters on the roofs", light, dry);
        CarSound road(kRate);
        Hear h;
        h.running = 0, h.rain = 1;
        const double sky = loud(8, [&](float* b, int n) { road.render(h, b, n); });
        check(pours > sky - 12 && pours < sky + 1, "and when it pours they drum, under the rain itself", pours, sky);
    }
    { // Metal cooling after a drive: often at first, seldom later, and then never again
        Cooling c;
        uint32_t seed = 7;
        auto ticks = [&](bool runs, float work, float seconds) {
            int n = 0;
            for (float t = 0; t < seconds; t += .01f) {
                seed = seed * 1664525u + 1013904223u;
                n += c.step(runs, work, float((seed >> 8) & 0xffff) / 65535.f, .01f);
            }
            return n;
        };
        check(ticks(true, .7f, 120) == 0, "a running engine does not tick", 0);
        const int first = ticks(false, 0, 10), then = ticks(false, 0, 30), last = ticks(false, 0, 60);
        ticks(false, 0, 60);
        const int never = ticks(false, 0, 60);
        check(first > 12 && first < 70, "switched off hot, it ticks: in the first ten seconds", first);
        check(then / 3. < first * .8 && last / 6. < then / 3. * .7, "then less and less, every ten seconds", then / 3.,
              last / 6.);
        check(never == 0, "until it is cold", never);
    }
    const double idle = car(900, .2f, 0), roll = car(2300, .25f, 8.3f), pull = car(3000, 1, 8.3f),
                 flat = car(6300, 1, 50);
    check(idle < street[0] + 1, "standing, the engine is under the street", idle, street[0]);
    check(roll < street[0] + 5, "rolling along at 30 it is beside it", roll, street[0]);
    check(pull > roll + 4, "foot down it still speaks up", pull, roll);
    check(pull < street[0] + 14, "but does not drown everything", pull, street[0]);
    check(flat > pull, "and at 180 flat out it is the loudest thing there is", flat, pull);
    CarSound c(kRate);
    Hear h;
    h.running = 0;
    const double open = loud(10, [&](float* b, int n) { c.render(h, b, n); });
    check(open < street[0] - 3, "out in the country it is quieter than in town", open, street[0]);
    printf("%d failed\n", failed);
    return failed != 0;
}
