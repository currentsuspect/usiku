// Stands about in the open with its eyes shut: on the river bank and away from it, in the desert, on a farm at first
// light and at midnight. With a file name it also writes what it hears.
#include "audio/land.hpp"
#include "audio/sound.hpp"
#include "world/world.hpp"

#include <chrono>
#include <cstdio>
#include <vector>
namespace {
constexpr int kRate = 48000;
int failures = 0;
void need(bool ok, const char* what, double got, double against = 0) {
    printf("%s  %-66s %8.2f %8.2f\n", ok ? "  ok" : "FAIL", what, got, against);
    failures += !ok;
}
struct Heard {
    std::vector<float> x;
    double left = 0, right = 0, peak = 0, load = 0;
    double loud() const { return 10 * std::log10((left + right) / double(x.size()) + 1e-12); }
};
template <class S> Heard hear(float seconds, S&& make) {
    Heard h;
    h.x.assign(size_t(seconds * kRate) / 480 * 960, 0.f);
    const auto t = std::chrono::steady_clock::now();
    for (size_t i = 0; i < h.x.size(); i += 960)
        make(&h.x[i], 480);
    h.load = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() / double(seconds) * 100;
    for (size_t i = 0; i < h.x.size(); i += 2) {
        h.left += double(h.x[i]) * double(h.x[i]), h.right += double(h.x[i + 1]) * double(h.x[i + 1]);
        h.peak = std::max({h.peak, std::fabs(double(h.x[i])), std::fabs(double(h.x[i + 1]))});
        if (!std::isfinite(h.x[i] + h.x[i + 1]))
            h.peak = 99;
    }
    return h;
}
} // namespace
int main(int argc, char** argv) {
    std::vector<float> tape;
    auto at = [&](auto set, float seconds, int* counts = nullptr) {
        Land land(kRate);
        Country c;
        set(c);
        Heard h = hear(seconds, [&](float* b, int n) { land.render(c, b, n, 1); });
        for (int k = 0; counts && k < int(Land::What::Count); ++k)
            counts[k] = land.heard(Land::What(k));
        need(h.peak < .5, "  it never shouts, and costs next to nothing", h.peak, h.load);
        tape.insert(tape.end(), h.x.begin(), h.x.end());
        return h;
    };
    const Heard bank = at([](Country& c) { c.water = 1, c.waterX = 6; }, 12),
                off = at([](Country& c) { c.water = .3f, c.waterX = 45; }, 12);
    need(bank.loud() > -42 && bank.loud() < -24, "on the bank you hear the river", bank.loud());
    need(off.loud() < bank.loud() - 8, "and less of it further off", off.loud(), bank.loud());
    need(off.right > off.left * 2, "from the side it is on", off.right / off.left);
    const Heard sand = at([](Country& c) { c.bare = 1, c.wind = .5f; }, 25);
    need(sand.loud() > -48 && sand.loud() < -26, "the desert is wind", sand.loud());
    int early[3], noon[3], night[3];
    auto farm = [](float dawn, float day) {
        return [=](Country& c) { c.grass = 1, c.homes = .6f, c.dawn = dawn, c.day = day; };
    };
    const Heard first = at(farm(1, .2f), 40, early);
    at(farm(0, 1), 40, noon);
    const Heard dark = at(farm(0, 0), 20, night);
    need(first.loud() > -50 && first.loud() < -28, "a farm at first light", first.loud());
    need(early[0] >= 3 && early[0] > noon[0] * 2, "the cock crows at dawn, and hardly after", early[0], noon[0]);
    need(noon[1] >= 2 && night[1] == 0, "cows graze by day", noon[1], night[1]);
    need(early[2] > noon[2], "birds make the most of the morning", early[2], noon[2]);
    need(dark.loud() < -100, "and at midnight all of it is asleep", dark.loud());
    auto road = [](float bare) {
        CarSound s(kRate);
        Hear h;
        h.running = 0, h.bare = bare, h.dark = 1;
        return hear(15, [&](float* b, int n) { s.render(h, b, n); }).loud();
    };
    const double green = road(0), desert = road(1);
    need(desert < green - 3, "no leaves and few crickets where nothing grows", desert, green);
    { // and the river is where the ears are told it is
        const World world;
        int right = 0, all = 0;
        for (const auto& r : world.rivers)
            for (size_t i = 5; i + 5 < r.p.size(); i += 7) {
                const V3 way = norm(V3{r.p[i + 1].x - r.p[i - 1].x, 0, r.p[i + 1].z - r.p[i - 1].z});
                for (float s : {-1.f, 1.f}) {
                    const V3 out{-way.z * s, 0, way.x * s}, ear = r.p[i] + out * (r.w[i] + 25);
                    if (const float gap = world.shoreGap(ear.x, ear.z); gap < 15 || gap > 35)
                        continue; // it bends back on itself here
                    ++all, right += dot(world.toShore(ear.x, ear.z), out) < -.7f;
                }
            }
        need(all > 40 && right > all * .95, "the river is heard from where it is, share of places", double(right) / all,
             all);
    }
    if (argc > 1)
        if (FILE* f = fopen(argv[1], "wb")) {
            const unsigned bytes = unsigned(tape.size() * 4),
                           hd[] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16,   0x00020003,
                                   48000,      384000,     0x00200008, 0x61746164, bytes};
            fwrite(hd, 4, 11, f);
            fwrite(tape.data(), 4, tape.size(), f);
            fclose(f);
        }
    return failures != 0;
}
