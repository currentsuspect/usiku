// Renders a scripted drive to a WAV and prints loudness, peaks and how long the sound takes to make.
#include "audio/sound.hpp"
#include "sim/car.hpp"

#include <chrono>
#include <cstdio>
#include <vector>
int main(int argc, char** argv) {
    static World world;
    Car c;
    Hands h;
    const RoadPoint& start = world.at({world.roadNamed("Majani Loop"), 10, 0});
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
    if (argc > 1) {
        FILE* f = fopen(argv[1], "wb");
        const unsigned bytes = unsigned(out.size() * 4),
                       hd[] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16,   0x00020003,
                               48000,      384000,     0x00200008, 0x61746164, bytes};
        fwrite(hd, 4, 11, f);
        fwrite(out.data(), 4, out.size(), f);
        fclose(f);
    }
}
