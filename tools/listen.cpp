// Renders a scripted drive to a WAV and prints loudness, peaks and how long the sound takes to make.
#include "audio/foley.hpp"
#include "audio/sound.hpp"
#include "game/garage.hpp"
#include "sim/car.hpp"

#include <chrono>
#include <cstdio>
#include <vector>
/// Every short sound alone: it must be heard, stay under full scale and end.
bool shorts(std::vector<float>& out) {
    static const char* const names[] = {"step hard", "step soft", "swing",    "grunt",      "pistol",    "shotgun",
                                        "dry",       "reload",    "shell",    "zip",        "door",      "pickup",
                                        "cash",      "done",      "failed",   "move",       "accept",    "splash",
                                        "pass",      "thunder",   "static",   "step grass", "step sand", "latch",
                                        "seat",      "keys",      "cassette", "tick",       "handbrake"};
    static_assert(std::size(names) == size_t(Sfx::Count));
    bool ok = true;
    for (int k = 0; k < int(Sfx::Count); ++k) {
        Foley f(48000);
        std::vector<float> hush(48000, 0.f);
        f.render(hush.data(), 24000, 1); // the volume comes up from nothing: a tick would be over before it had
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
bool above(Motor motor) {
    auto level = [motor](float rpm, float load, float kmh, bool runs) {
        Hear h;
        h.motor = motor;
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
               {"foot off at 100", 5000, 0, 100, motor == Motor::Six ? 6.f : 4.f},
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
/// One second of an engine held at some revs, on its own.
std::vector<float> held(Motor m, float rpm, float load) {
    Hear h;
    h.motor = m, h.rpm = rpm, h.load = load, h.throttle = load, h.boost = load, h.dark = 0, h.turbo = m == Motor::Six;
    CarSound c(48000);
    std::vector<float> all, b(960);
    for (int i = 0; i < 200; ++i) {
        c.render(h, b.data(), 480);
        for (size_t k = 0; i >= 100 && k < b.size(); k += 2)
            all.push_back(b[k] + b[k + 1]);
    }
    return all;
}
/// How much of one pitch there is in it, beside everything.
float pitch(const std::vector<float>& x, float hz) {
    double re = 0, im = 0, all = 0;
    for (size_t i = 0; i < x.size(); ++i) {
        const double a = 6.283185307 * hz * double(i) / 48000;
        re += x[i] * std::cos(a), im += x[i] * std::sin(a), all += x[i] * x[i];
    }
    return float(2 * (re * re + im * im) / (double(x.size()) * all));
}
/// Two cars, two engines: nobody should have to look to know which one it is.
bool apart() {
    bool ok = true;
    for (float rpm : {1500.f, 3000.f, 5000.f, 6800.f}) {
        const std::vector<float> six = held(Motor::Six, rpm, .9f), three = held(Motor::Three, rpm, .9f);
        double a = 0, b = 0;
        for (size_t i = 0; i < six.size(); ++i)
            a += six[i] * six[i], b += three[i] * three[i];
        // What fires three times where the other fires six has everything in between as well
        const float beat = rpm / 40;
        float much = 0, other = 0;
        for (float odd : {1.f, 3.f, 5.f, 7.f})
            much += pitch(three, beat * odd), other += pitch(six, beat * odd);
        const float louder = 10 * std::log10(float(b / a));
        const bool good = much > 2 * other && std::fabs(louder) < 5;
        printf("%4.0f rpm: the small one's own beat %.4f of it, in the big one %.4f, %+.1f dB beside it%s\n", rpm, much,
               other, louder, good ? "" : "  FAILED");
        ok = ok && good;
    }
    return ok;
}
/// The aunt's car from the key to the top of third, into the same file.
bool bee(const World& world, std::vector<float>& out) {
    Car c;
    c.s = factory(Model::Nyuki);
    const RoadPoint& start = world.at({world.roadNamed("Barabara ya Kaskazini"), 12, 0});
    c.place(world, start.p, start.dir);
    CarSound s(48000);
    Hear e;
    e.motor = Motor::Three, e.turbo = 0, e.dark = 0;
    Hands h;
    std::vector<float> buf(240);
    float quiet = 0, pk = 0;
    for (float t = 0; t < 17; t += 1 / 400.f) {
        const bool on = t > .5f;
        Keys k{.gas = t > 3.5f && t < 13, .brake = t > 14.5f};
        c.step(world, h(k, c, 1 / 400.f), 1 / 400.f);
        e.from(c, h.gas);
        e.running = on;
        s.render(e, buf.data(), 120);
        for (float x : buf) {
            if (!std::isfinite(x))
                return false;
            pk = std::max(pk, std::fabs(x));
            if (t > .6f && t < 1.1f)
                quiet = std::max(quiet, std::fabs(x));
            out.push_back(x);
        }
    }
    printf("the key: %.2f on the starter, %.2f at the loudest%s\n", quiet, pk,
           quiet > .02f && pk < .99f ? "" : "  FAILED");
    return quiet > .02f && pk < .99f;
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
    const bool heard = above(Motor::Six), small = above(Motor::Three), two = apart(), key = bee(world, out),
               good = shorts(out) && heard && small && two && key;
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
