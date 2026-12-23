// Hits everything with everything, and measures what the ear would notice: does it sound like that material, like a
// thing and not a note, harder when hit harder, and never the same twice? With a file name it also writes a WAV.
#include "audio/impact.hpp"

#include <chrono>
#include <cstdio>
#include <vector>
namespace {
int failures = 0;
void expect(bool ok, const char* what, const char* on = "") {
    if (!ok)
        printf("  FAILED: %s %s\n", what, on), ++failures;
}
const char* const kNames[] = {"stone", "steel", "panel", "wood",  "crate",  "plastic", "rubber",
                              "soft",  "tree",  "flesh", "glass", "gravel", "thud"};
static_assert(std::size(kNames) == size_t(Stuff::Count));
constexpr float kRate = 48000;
constexpr int kBands = 72;
struct Sound {
    std::vector<float> x; // left
    float peak = 0, lasts = 0, middle = 0, note = 0;
    std::array<float, kBands> band{};
};
float hzOf(int b) {
    return 40 * std::pow(2.f, float(b) / 9);
}
template <class F> Sound hear(Impacts& s, F&& play) {
    Sound r;
    play(s);
    std::vector<float> b(size_t(kRate) * 5, 0.f); // two and a half seconds
    for (size_t i = 0; i + 960 <= b.size(); i += 960)
        s.render(&b[i], 480, 1);
    double all = 0, sum = 0;
    for (size_t i = 0; i < b.size(); i += 2) {
        r.x.push_back(b[i]);
        r.peak = std::max(r.peak, std::fabs(b[i]));
        all += b[i] * b[i];
    }
    for (size_t i = 0; i < r.x.size() && sum < all * .99; ++i) // until 99 parts in 100 of it have been heard
        sum += r.x[i] * r.x[i], r.lasts = float(i) / kRate;
    double whole = 0, heavy = 0;
    for (int k = 0; k < kBands; ++k) { // a ninth of an octave each
        const float w = 6.2831853f * hzOf(k) / kRate, q = std::exp(-w * .04f), c = 2 * q * std::cos(w);
        float y1 = 0, y2 = 0;
        double e = 0;
        for (size_t i = 0; i < size_t(kRate * .8f); ++i) {
            const float y = r.x[i] * w * .08f + c * y1 - q * q * y2;
            y2 = y1;
            y1 = y;
            e += double(y - y2) * (y - y2);
        }
        r.band[size_t(k)] = float(e);
        whole += e;
        heavy += e * std::log2(hzOf(k));
    }
    r.middle = std::pow(2.f, float(heavy / (whole + 1e-20)));
    for (float& e : r.band) {
        e /= float(whole + 1e-20);
        r.note = std::max(r.note, e);
    }
    return r;
}
/// The share of the first tenth of a second in which the wave stands still at its own top, which only clipping does.
float squared(const std::vector<float>& x) {
    int flat = 0, all = 0;
    for (size_t i = 0; i + 480 < size_t(kRate * .1f); i += 480) {
        float top = 0;
        for (size_t k = i; k < i + 480; ++k)
            top = std::max(top, std::fabs(x[k]));
        for (size_t k = i + 1; k < i + 480 && top > .05f; ++k)
            flat += std::fabs(x[k]) > top * .85f && std::fabs(x[k] - x[k - 1]) < top * .03f, ++all;
    }
    return float(flat) / float(std::max(1, all));
}
float apart(const Sound& a, const Sound& b) { // 0 the same .. 1 nothing in common
    float d = 0;
    for (size_t k = 0; k < kBands; ++k)
        d += std::fabs(a.band[k] - b.band[k]) * .5f;
    return d;
}
} // namespace
int main(int argc, char** argv) {
    std::vector<float> tape;
    auto keep = [&](const Sound& s, float seconds) {
        tape.insert(tape.end(), s.x.begin(), s.x.begin() + long(seconds * kRate));
    };
    std::vector<Sound> hard;
    for (int k = 0; k < int(Stuff::Count); ++k) {
        Impacts s(kRate);
        auto at = [&](float h) { return hear(s, [&](Impacts& i) { i.hit(Stuff(k), h); }); };
        const Sound soft = at(.12f), one = at(1), two = at(1);
        double ab = 0, aa = 0, bb = 0;
        for (size_t i = 0; i < one.x.size(); ++i)
            ab += one.x[i] * two.x[i], aa += one.x[i] * one.x[i], bb += two.x[i] * two.x[i];
        const float alike = float(std::fabs(ab) / std::sqrt(aa * bb));
        printf("%-8s peak %.2f, a tap %.2f; around %5.0f Hz, a tap %5.0f; lasts %4.0f ms; loudest note %2.0f%%; twice "
               "alike %2.0f%%\n",
               kNames[k], one.peak, soft.peak, one.middle, soft.middle, one.lasts * 1e3f, one.note * 100, alike * 100);
        expect(std::isfinite(one.peak) && one.peak > .1f && one.peak < .97f, "heard, and not cut off:", kNames[k]);
        expect(one.peak > soft.peak * 1.8f, "harder is louder:", kNames[k]);
        expect(one.note < .30f, "it is a thing, not a note:", kNames[k]);
        expect(alike < .7f, "never the same twice:", kNames[k]);
        float tail = 0;
        for (size_t i = one.x.size() * 9 / 10; i < one.x.size(); ++i)
            tail = std::max(tail, std::fabs(one.x[i]));
        expect(tail < .004f, "it ends:", kNames[k]);
        keep(soft, .5f), keep(one, 1), keep(two, 1);
        hard.push_back(one);
    }
    float least = 1;
    int a = 0, b = 0;
    for (int i = 0; i < int(Stuff::Count); ++i)
        for (int j = 0; j < i; ++j)
            if (const float d = apart(hard[size_t(i)], hard[size_t(j)]) +
                                .25f * std::fabs(std::log2(hard[size_t(i)].lasts / hard[size_t(j)].lasts));
                d < least)
                least = d, a = i, b = j;
    printf("most alike: %s and %s, %.2f apart\n", kNames[a], kNames[b], least);
    expect(least > .25f, "every material can be told from the others");
    expect(hard[size_t(Stuff::Steel)].lasts > 4 * hard[size_t(Stuff::Stone)].lasts, "a pole rings and a wall does not");
    puts("a car into:");
    for (Stuff on : {Stuff::Stone, Stuff::Steel, Stuff::Panel, Stuff::Wood, Stuff::Crate, Stuff::Tree}) {
        Impacts s(kRate);
        const Sound tap = hear(s, [&](Impacts& i) { i.crash(on, .15f); });
        const Sound c = hear(s, [&](Impacts& i) { i.crash(on, .9f); });
        double low = 0;
        for (int k = 0; hzOf(k) < 200; ++k)
            low += c.band[size_t(k)];
        printf("  %-6s peak %.2f, a scuff %.2f; around %4.0f Hz, %2.0f%% of it below 200; lasts %4.0f ms\n",
               kNames[size_t(on)], c.peak, tap.peak, c.middle, low * 100, c.lasts * 1e3f);
        expect(c.peak > .5f && c.peak < .999f && tap.peak < c.peak * .6f,
               "a crash is big and a scuff is small:", kNames[size_t(on)]);
        expect(low > .15f, "it has the weight of a car in it:", kNames[size_t(on)]);
        expect(c.note < .25f, "a crash is not a note:", kNames[size_t(on)]);
        expect(c.lasts > .12f, "it goes on longer than a click:", kNames[size_t(on)]);
        keep(tap, .8f), keep(c, 1.7f);
    }
    { // twice as fast is not twice as loud: there is more of it
        Impacts s(kRate);
        const Sound town = hear(s, [&](Impacts& i) { i.crash(Stuff::Stone, 1); }),
                    fast = hear(s, [&](Impacts& i) { i.crash(Stuff::Stone, 1, 0, 0, 1); });
        double low = 0;
        for (int k = 0; hzOf(k) < 200; ++k)
            low += fast.band[size_t(k)];
        printf("a wall at 50 km/h lasts %.0f ms, at 150 %.0f, peak %.2f\n", town.lasts * 1e3f, fast.lasts * 1e3f,
               fast.peak);
        expect(fast.lasts > town.lasts * 1.5f, "speed is heard in how long it goes on");
        expect(fast.peak < .95f && low > .2f, "and in its weight, not in noise");
        keep(fast, 2.4f);
    }
    for (Stuff on : {Stuff::Stone, Stuff::Steel, Stuff::Panel}) { // a wave cut square buzzes
        Impacts s(kRate);
        const Sound c = hear(s, [&](Impacts& i) { i.crash(on, 1); });
        const float flat = squared(c.x);
        printf("%s: %.0f%% of its first waves is cut square\n", kNames[size_t(on)], flat * 100);
        expect(flat < .025f, "hard, but not a buzz:", kNames[size_t(on)]);
    }
    { // through a market with the foot down
        Impacts s(kRate);
        std::vector<float> x(960);
        float peak = 0;
        for (int i = 0; i < 100; ++i) {
            for (int k = 0; k < (i % 8 < 3 ? 5 : 0); ++k) {
                s.hit(Stuff((i + k * 3) % int(Stuff::Glass)), .2f + .1f * float((i * 7 + k) % 8), 0, 3);
                s.hit(Stuff::Panel, .25f, 0, 3);
            }
            std::fill(x.begin(), x.end(), 0.f);
            s.render(x.data(), 480, 1);
            for (float v : x)
                peak = std::max(peak, std::fabs(v));
        }
        printf("a market at speed: peak %.2f, %d cut short\n", peak, s.cutShort());
        expect(peak < .95f, "a market does not hit the ceiling");
        expect(s.cutShort() <= 12, "and things are left to finish");
    }
    { // everything at once
        Impacts s(kRate);
        for (int i = 0; i < 40; ++i)
            s.hit(Stuff(i % int(Stuff::Count)), 1);
        std::vector<float> x(9600, 0.f);
        const auto t = std::chrono::steady_clock::now();
        for (int i = 0; i < 20; ++i)
            s.render(&x[size_t(i % 10) * 960], 480, 1);
        const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3;
        printf("a pile-up takes %.1f%% of one core\n", ms / 200 * 100);
        for (float v : x)
            expect(std::isfinite(v) && std::fabs(v) <= 1.01f, "a pile-up stays within the scale");
    }
    if (argc > 1)
        if (FILE* f = fopen(argv[1], "wb")) {
            const unsigned bytes = unsigned(tape.size() * 4),
                           hd[] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16,   0x00010003,
                                   48000,      192000,     0x00200004, 0x61746164, bytes};
            fwrite(hd, 4, 11, f);
            fwrite(tape.data(), 4, tape.size(), f);
            fclose(f);
        }
    if (!failures)
        puts("ok");
    return failures != 0;
}
