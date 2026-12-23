// Weather: the day goes round without a jump, rain comes and goes, roads get wet and dry, deserts do not.
#include "world/weather.hpp"

#include <cstdio>
namespace {
int bad = 0;
void need(bool ok, const char* what, float n) {
    printf("%s  %s (%.3f)\n", ok ? "  ok" : "FAIL", what, double(n));
    bad += !ok;
}
} // namespace
int main() {
    constexpr float dt = .05f;
    Weather w, sand;
    float jump = 0, nightTime = 0, dayTime = 0, raining = 0, first = -1, sandRain = 0, sandWet = 0, wettest = 0,
          all = 0, early = 0, thunder = 0, bolts = 0, dry = 1;
    V3 was = w.sun();
    float wasDay = w.day(), wasNight = w.night(), wasRain = 0;
    const int n = int(Weather::kRound * 3 / dt);
    for (int i = 0; i < n; ++i) {
        w.step(0, dt);
        sand.step(1, dt);
        const V3 s = w.sun();
        // By night the sun may cross over underneath; nobody sees it
        jump = std::max({jump, (w.night() > .99f ? 0 : len(s - was)) / dt, std::fabs(w.day() - wasDay) / dt,
                         std::fabs(w.night() - wasNight) / dt, std::fabs(w.rain - wasRain) / dt});
        was = s, wasDay = w.day(), wasNight = w.night(), wasRain = w.rain;
        nightTime += w.night() > .9f, dayTime += w.day() > .9f, ++all;
        if (w.rain > .3f) {
            ++raining;
            if (first < 0)
                first = w.time;
        }
        if (w.bolt.age < dt * .5f)
            ++bolts;
        if (w.thunder) {
            ++thunder;
            early = std::max(early, w.bolt.far / 340 - w.bolt.age);
            w.thunder = false;
        }
        wettest = std::max(wettest, w.wet);
        if (w.day() > .9f)
            dry = std::min(dry, w.wet);
        sandRain = std::max(sandRain, sand.rain);
        if (sand.time > 1500)
            sandWet = std::max(sandWet, sand.wet);
    }
    need(jump < .2f, "nothing in the sky jumps, change in a second", jump);
    need(nightTime / all > .35f, "the night lasts, share of the time", nightTime / all);
    need(dayTime / all > .12f, "and there is a day", dayTime / all);
    need(first > 60 && first < 900, "the first rain comes within a quarter of an hour, seconds", first);
    need(raining / all > .08f && raining / all < .40f, "it rains now and then, share of the time", raining / all);
    need(wettest > .9f, "the road gets properly wet", wettest);
    need(dry < .15f, "and dries in the sun", dry);
    need(sandRain < .02f && sandWet < .2f, "the desert stays dry", sandWet);
    need(thunder > 3 && early <= 0, "thunder never comes before its lightning has had time", thunder);
    Weather soaked;
    soaked.wet = 1;
    need(soaked.grip() > .82f && soaked.grip() < .92f && w.grip() <= 1, "a wet road holds less, not nothing",
         soaked.grip());
    printf("      %.0f flashes in %.0f minutes\n", double(bolts), double(all * dt / 60));
    return bad != 0;
}
