// Renders a scripted drive to a WAV and prints loudness, peaks and how long the sound takes to make.
#include "audio/foley.hpp"
#include "audio/sound.hpp"
#include "sim/car.hpp"

#include <chrono>
#include <cstdio>
#include <vector>
/// Every short sound alone: it must be heard, stay under full scale and end.
bool shorts(std::vector<float>& out) {
    static const char* const names[] = {"step hard",  "step soft", "swing",  "grunt",  "pistol", "shotgun", "dry",
                                        "reload",     "shell",     "zip",    "door",   "pickup", "cash",    "done",
                                        "failed",     "move",      "accept", "splash", "pass",   "thunder", "static",
                                        "step grass", "step sand", "latch",  "seat",   "keys"};
    static_assert(std::size(names) == size_t(Sfx::Count));
    bool ok = true;
    for (int k = 0; k < int(Sfx::Count); ++k) {
        Foley f(48000);
        f.play(Sfx(k));
        std::vector<float> b(size_t(48000 * 2 * (Sfx(k) == Sfx::Thunder ? 14 : 4)), 0.f);
        for (size_t i = 0; i < b.size(); i += 480)
            f.render(&b[i], 240, 1);
        float peak = 0, tail = 0, low = 0, all = 0, lp = 0;
        for (size_t i = 0; i < b.size(); i += 2) {
            const float x = b[i];
            peak = std::max(peak, std::fabs(x));
            lp += (x - lp) * .032f; // below about 250 Hz
            low += lp * lp;
            all += x * x;
            if (i > b.size() * 95 / 100)
                tail = std::max(tail, std::fabs(x));
        }
        const bool good = std::isfinite(peak) && peak > .008f && peak < .999f && tail < .004f;
        printf("%-10s peak %.2f, %3.0f%% of it low%s\n", names[k], peak, 100 * low / std::max(1e-9f, all),
               good ? "" : "  FAILED");
        ok = ok && good;
        out.insert(out.end(), b.begin(), b.begin() + 96000);
    }
    return ok;
}
/// The engine against the wind and the road, in dB: the same second with it running and without.
bool above() {
    auto level = [](float rpm, float load, float kmh, bool runs) {
        Hear h;
        h.rpm = rpm, h.load = load, h.throttle = load, h.boost = load, h.speed = kmh / 3.6f, h.running = runs;
        h.dark = 0;
        CarSound c(48000);
        std::vector<float> b(960);
        double e = 0;
        int n = 0;
        for (int i = 0; i < 160; ++i) {
            c.render(h, b.data(), 480);
            for (float v : b)
                if (i > 60)
                    e += v * v, ++n;
        }
        return float(e / n);
    };
    const struct {
        const char* name;
        float rpm, load, kmh, least;
    } all[] = {{"pulling at 130", 6600, 1, 130, 12},
               {"pulling at 170", 6600, 1, 170, 9},
               {"foot off at 100", 5000, 0, 100, 6},
               {"foot off at 140", 6000, 0, 140, 3}};
    bool ok = true;
    for (auto& a : all) {
        const float with = level(a.rpm, a.load, a.kmh, true), without = level(a.rpm, a.load, a.kmh, false),
                    over = 10 * std::log10(std::max(1e-9f, with - without) / without);
        printf("%-16s engine %.1f dB above the wind%s\n", a.name, over, over > a.least ? "" : "  FAILED");
        ok = ok && over > a.least;
    }
    const float mid = level(5000, 1, 90, true), top = level(7000, 1, 90, true), change = 10 * std::log10(top / mid);
    printf("from 5000 to 7000 rpm it gets %+.1f dB louder%s\n", change, change > -1.5f ? "" : "  FAILED");
    return ok && change > -1.5f;
}
int main(int argc, char** argv) {
    static World world;
    Car c;
    Hands h;
    const RoadPoint& start = world.at({world.roadNamed("Barabara ya Kaskazini"), 12, 0});
    c.place(world, start.p, start.dir);
    CarSound s(48000);
    Hear e;
    constexpr float dt = 1 / 400.f;
    std::vector<float> out;
    std::vector<float> buf(240);
    float worst = 0;
    double busy = 0;
    struct Mark {
        const char* name;
        float until;
        Keys k;
    };
    const Mark plan[] = {{"idle", 3, {}},
                         {"flat out", 14, {.gas = true}},
                         {"lift", 15.5f, {}},
                         {"brake", 18, {.brake = true}},
                         {"gas", 19.5f, {.gas = true}},
                         {"throw it", 20, {.right = true, .hand = true}},
                         {"slide", 23, {.gas = true, .right = true}},
                         {"let go", 25, {}},
                         {"gas", 28, {.gas = true}},
                         {"lift", 30, {}}};
    size_t m = 0;
    float ms = 0, pk = 0;
    int n = 0;
    for (float t = 0; t < 30; t += dt) {
        if (t >= plan[m].until) {
            printf("%-9s loudness %5.1f dB, peak %.2f, %4.0f km/h %5.0f rpm\n", plan[m].name,
                   10 * std::log10(ms / float(n) + 1e-9f), pk, c.speed() * 3.6f, c.rpm);
            ++m;
            ms = pk = 0;
            n = 0;
        }
        c.step(world, h(plan[m].k, c, dt), dt);
        e.from(c, h.gas);
        const auto a = std::chrono::steady_clock::now();
        s.render(e, buf.data(), 120);
        const double d = std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count();
        busy += d;
        worst = std::max(worst, float(d));
        for (float x : buf) {
            if (!std::isfinite(x)) {
                puts("NOT A NUMBER");
                return 1;
            }
            ms += x * x;
            pk = std::max(pk, std::fabs(x));
            ++n;
            out.push_back(x);
        }
    }
    printf("making the sound takes %.1f%% of one core\n", busy / 30 * 100);
    const bool heard = above(), good = shorts(out) && heard;
    if (argc > 1) {
        FILE* f = fopen(argv[1], "wb");
        const unsigned bytes = unsigned(out.size() * 4),
                       hd[] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16,   0x00020003,
                               48000,      384000,     0x00200008, 0x61746164, bytes};
        fwrite(hd, 4, 11, f);
        fwrite(out.data(), 4, out.size(), f);
        fclose(f);
    }
    return !good;
}
