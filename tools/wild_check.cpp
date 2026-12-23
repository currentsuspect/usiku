// Stands in the forest with its eyes shut: by night, by day, in the rain, with a car coming. With a file name it also
// writes what it hears.
#include "audio/wild.hpp"
#include "world/world.hpp"

#include <chrono>
#include <cstdio>
#include <vector>
namespace {
int failures = 0;
void need(bool ok, const char* what, double got) {
    printf("%s  %s: %.3f\n", ok ? "  ok" : "FAIL", what, got);
    failures += !ok;
}
double loud(const std::vector<float>& x, size_t from, size_t to) {
    double e = 0;
    for (size_t i = from; i < to; ++i)
        e += x[i] * x[i];
    return std::sqrt(e / double(to - from));
}
} // namespace
int main(int argc, char** argv) {
    constexpr int kRate = 48000;
    std::vector<float> tape;
    auto hear = [&](Wild& w, Woods& s, float seconds, auto each) {
        std::vector<float> x(size_t(seconds * kRate) * 2, 0.f);
        for (size_t i = 0; i + 960 <= x.size(); i += 960) {
            each(float(i) / float(2 * kRate));
            w.render(s, &x[i], 480, 1);
        }
        return x;
    };
    auto keep = [&](const std::vector<float>& x) { tape.insert(tape.end(), x.begin(), x.end()); };
    for (float dark : {1.f, 0.f}) {
        Wild w(kRate);
        Woods s;
        s.deep = 1, s.dark = dark;
        const auto t = std::chrono::steady_clock::now();
        const auto x = hear(w, s, 50, [](float) {});
        const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3;
        float peak = 0;
        double apart = 0, all = 0;
        for (size_t i = 0; i < x.size(); i += 2)
            peak = std::max({peak, std::fabs(x[i]), std::fabs(x[i + 1])}), apart += std::fabs(x[i] - x[i + 1]),
            all += std::fabs(x[i]) + std::fabs(x[i + 1]);
        int kinds = 0;
        for (int k = 0; k < int(Wild::Who::Branch); ++k)
            kinds += w.heard(Wild::Who(k)) > 0;
        printf("%s: %d kinds of animal, loudness %.4f, peak %.2f, %.1f%% of one core\n", dark > 0 ? "night" : "day",
               kinds, loud(x, 0, x.size()), double(peak), ms / 500);
        need(kinds >= (dark > 0 ? 4 : 3), "more than one kind of animal lives here", kinds);
        need(peak > .03f && peak < .5f, "it is heard, and never shouts", peak);
        need(apart / all > .15, "it is all round you, not in front of you", apart / all);
        double most = 0, least = 1e9;
        for (size_t i = kRate * 4; i + kRate * 2 <= x.size(); i += kRate * 2) {
            const double l = loud(x, i, i + kRate * 2);
            most = std::max(most, l), least = std::min(least, l);
        }
        need(most > least * 1.6 && least > 5e-4, "it comes and goes, and is never dead", most / least);
        keep(x);
    }
    { // a car comes through: they stop, and start again after it
        Wild w(kRate);
        Woods s;
        s.deep = 1, s.wind = 0;
        int before = 0, during = 0, after = 0;
        auto count = [&] {
            int n = 0;
            for (int k = 0; k < int(Wild::Who::Branch); ++k)
                n += w.heard(Wild::Who(k));
            return n;
        };
        hear(w, s, 20, [](float) {});
        before = count();
        s.noise = 1;
        hear(w, s, 20, [](float) {});
        during = count() - before;
        s.noise = 0;
        hear(w, s, 20, [](float) {});
        after = count() - before - during;
        need(during <= 1 && after > 5, "they fall silent for a car, and take it up again", after);
    }
    { // out of the trees there is nothing of it
        Wild w(kRate);
        Woods s;
        s.deep = 0;
        const auto x = hear(w, s, 2, [](float) {});
        need(loud(x, 0, x.size()) < 1e-6, "outside the forest it is not heard", loud(x, 0, x.size()));
    }
    const World world;
    int in = 0, all = 0;
    for (const V3 p : [&] {
             std::vector<V3> v;
             for (auto& q : world.roads[size_t(world.roadNamed("Majani Loop"))].p)
                 v.push_back(q.p);
             return v;
         }())
        in += world.forest(p.x, p.z) > .5f, ++all;
    need(in > all * .35 && in < all * .9, "the hill road runs through forest, and out of it", double(in) / all);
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
