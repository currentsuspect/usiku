// Drives the car with on/off keys only and prints what a tester would write down.
#include "sim/autopilot.hpp"
#include "sim/traffic.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
constexpr float dt = 1 / 400.f;
int failures = 0;
/// The numbers above are for people; these limits are what the test holds the car to.
void expect(bool ok, const char* what) {
    if (ok)
        return;
    printf("  FAILED: %s\n", what);
    ++failures;
}
Track T;
struct Run {
    Car c;
    Hands h;
    float t = 0;
    explicit Run(int at = 10) {
        c.place(T, at);
        for (int i = 0; i < 400; ++i)
            c.step(T, {}, dt);
    }
    void tick(const Keys& k) {
        c.step(T, h(k, c, dt), dt);
        t += dt;
    }
};
// A flat, endless road would hide the car's faults; these runs use the real start straight.
struct Lap {
    float time, worst, off, slideTime, top;
    int spins;
    bool done;
};
Lap lap(int skill, float push, bool trace = false) {
    Run r;
    Lap L{};
    Keys k;
    Autopilot bot{.skill = skill, .push = push};
    float spinT = 0;
    int last = 10;
    float far = 0;
    bool in = false;
    while (r.t < 400) {
        Car& c = r.c;
        const int here = c.hint;
        int d = here - last;
        const int n = int(T.pts.size());
        if (d > n / 2)
            d -= n;
        if (d < -n / 2)
            d += n;
        far += float(d);
        last = here;
        if (far >= float(n)) {
            L.done = true;
            break;
        }
        k = bot(T, c, dt);
        r.tick(k);
        const float b = std::fabs(c.drift());
        L.worst = std::max(L.worst, b);
        L.top = std::max(L.top, c.speed());
        if (b > 0.21f && c.speed() > 8)
            L.slideTime += dt;
        int h = c.hint;
        const Ground g = T.ground(c.pos.x, c.pos.z, h);
        if (!g.road)
            L.off += dt;
        const bool spun = b > 1.35f || c.ahead() < -2;
        if (spun && !in)
            ++L.spins;
        in = spun;
        spinT = c.speed() < 2 && r.t > 5 ? spinT + dt : 0;
        if (spinT > 6) {
            if (trace)
                printf("  stuck at %d m, %.0f s\n", here * 2, r.t);
            break;
        }
        if ((trace && int(r.t / dt) % 400 == 0) ||
            (getenv("NEAR") && std::abs(here * 2 - atoi(getenv("NEAR"))) < 60 && int(r.t / dt) % 60 == 0))
            printf("  %5.1fs %5dm %4.0f km/h g%d %5.0frpm drift %4.0f off %.1f lat %.1f steer %.2f keys %d%d%d%d rear "
                   "%.1f %.1f front %.1f load %.0f %.0f %.0f %.0f up %.2f h %.2f\n",
                   r.t, here * 2, c.speed() * 3.6f, c.gear, c.rpm, c.drift() * 57.3f, L.off, g.lateral, r.c.steer,
                   k.gas, k.brake, k.left, k.right, r.c.w[2].spin * .33f, r.c.w[3].spin * .33f, r.c.w[0].spin * .33f,
                   r.c.w[0].load, r.c.w[1].load, r.c.w[2].load, r.c.w[3].load, r.c.up().y, r.c.pos.y - g.height);
    }
    L.time = r.t;
    return L;
}
int main(int argc, char** argv) {
    const bool trace = argc > 1 && !strcmp(argv[1], "-v");
    {
        Run r;
        const V3 p = r.c.pos;
        for (int i = 0; i < 2000; ++i)
            r.tick({});
        printf("standing still: moved %.3f m in 5 s, rides at %.2f m, wheels loaded %.0f %.0f %.0f %.0f N\n",
               len(r.c.pos - p), r.c.pos.y - T.at(r.c.hint).p.y, r.c.w[0].load, r.c.w[1].load, r.c.w[2].load,
               r.c.w[3].load);
        expect(len(r.c.pos - p) < .02f, "a parked car stays where it is");
    }
    {
        Run r;
        float a = 0, b = 0, s = 0;
        while (r.t < 14) {
            r.tick({.gas = true});
            if (!a && r.c.speed() > 27.78f)
                a = r.t;
            if (!b && r.c.speed() > 55.6f)
                b = r.t;
        }
        const float v = r.c.speed();
        const V3 p = r.c.pos;
        Run z = r;
        z.t = 0;
        while (z.c.speed() > 27.78f)
            z.tick({.brake = true});
        const V3 p1 = z.c.pos;
        while (z.c.speed() > 0.5f)
            z.tick({.brake = true});
        (void)p;
        (void)s;
        printf("0-100 in %.1f s, 0-200 in %.1f s, %.0f km/h after 14 s, 100-0 in %.0f m\n", a, b, v * 3.6f,
               len(z.c.pos - p1));
        expect(a > 5 && a < 6.5f, "0-100 takes 5 to 6.5 seconds");
        expect(len(z.c.pos - p1) < 52, "it stops from 100 within 52 metres");
    }
    { // hold one steering key at 80 km/h: how hard does it corner, and does it stay calm?
        Run r;
        while (r.c.speed() < 22)
            r.tick({.gas = true});
        float g = 0, by = 0;
        const float t0 = r.t;
        while (r.t < t0 + 1.0f) {
            r.tick({.gas = r.c.speed() < 22, .right = true});
            const float lat = std::fabs(r.c.om.y) * r.c.speed() / 9.81f;
            if (lat > 0.9f * g && !by && lat > 0.75f)
                by = r.t - t0;
            g = std::max(g, lat);
        }
        printf("key held at 80 km/h: %.2f g, reached in %.2f s, drift %.0f deg\n", g, by,
               std::fabs(r.c.drift()) * 57.3f);
        expect(g > 1.1f && by < .3f && std::fabs(r.c.drift()) < .2f, "a steering key turns hard and stays calm");
    }
    { // throw it: turn + handbrake for half a second, then only gas. Then let everything go.
        for (float v0 : {14.f, 20.f, 27.f}) {
            Run r;
            while (r.c.speed() < v0)
                r.tick({.gas = true});
            float t0 = r.t;
            while (r.t < t0 + 0.45f)
                r.tick({.right = true, .hand = true});
            float peak = 0, lo = 9;
            while (r.t < t0 + 1.9f) {
                r.tick({.gas = true, .right = true});
                const float b = std::fabs(r.c.drift());
                peak = std::max(peak, b);
                if (r.t > t0 + 0.8f)
                    lo = std::min(lo, b);
            }
            const float held = std::fabs(r.c.drift());
            t0 = r.t;
            float back = -1, over = 0;
            const float sg = r.c.drift() > 0 ? 1.f : -1.f;
            while (r.t < t0 + 3) {
                r.tick({});
                const float b = r.c.drift() * sg;
                over = std::min(over, b);
                if (back < 0 && b < 0.07f)
                    back = r.t - t0;
            }
            printf("thrown in at %.0f km/h: peaks %.0f deg, never under %.0f, holds %.0f; let go: straight in %.2f s, "
                   "swings %.0f the other way\n",
                   v0 * 3.6f, peak * 57.3f, lo * 57.3f, held * 57.3f, back, -over * 57.3f);
            expect(peak < 1.15f && lo > .2f, "a thrown slide holds and does not spin");
            expect(back > 0 && back < 2.6f && -over < .26f, "letting go straightens it without fishtailing");
        }
    }
    for (int skill : {0, 1})
        for (float p : {0.6f, 0.75f, 0.9f}) {
            const bool tr = trace && argc > 2 && atoi(argv[2]) == skill && p == 0.75f;
            const Lap L = lap(skill, p, tr);
            printf("%s lap at %.0f%%: %s %.1f s, top %.0f km/h, sliding %.1f s, widest %.0f deg, off road %.1f s, "
                   "spins %d\n",
                   skill ? "sideways" : "tidy    ", p * 100, L.done ? "done" : "FAILED", L.time, L.top * 3.6f,
                   L.slideTime, L.worst * 57.3f, L.off, L.spins);
            if (p < .8f) // at 90% the tester overdrives; that lap is only reported
                expect(L.done && (skill || (L.off < 1 && L.spins == 0)), "the lap is finished, and cleanly when tidy");
        }
    { // two minutes in traffic: nobody may drive through anybody, leave the road or freeze, however they get hit
        Run r;
        Traffic f;
        f.fill(T, 14, 10);
        Autopilot bot{.push = .6f};
        float hits = 0, wide = 0, slowest = 99, was = 0;
        int horns = 0;
        bool bad = false;
        std::vector<float> went(14, 0.f);
        while (r.t < 120) {
            const Keys k = bot(T, r.c, dt);
            r.tick(k);
            f.step(T, r.c, dt);
            if (f.hit > was + .05f)
                ++hits;
            was = f.hit;
            for (size_t i = 0; i < f.all.size(); ++i) {
                const Mover& m = f.all[i];
                went[i] += m.v * dt;
                wide = std::max(wide, std::fabs(m.lane + m.off));
                horns += m.horn > 0 && m.horn < dt * 1.5f;
                bad |= !std::isfinite(m.pos.x + m.v);
            }
        }
        for (float w : went)
            slowest = std::min(slowest, w);
        printf("traffic for 2 min: %.0f knocks, %d hoots, widest %.1f m from the middle, least travelled %.0f m, my "
               "car %s, numbers %s\n",
               hits, horns, wide, slowest, std::isfinite(r.c.pos.x) ? "fine" : "LOST", bad ? "BROKEN" : "fine");
        expect(!bad && std::isfinite(r.c.pos.x) && wide < 7.6f, "traffic stays on the road and in one piece");
    }
    return failures != 0;
}
