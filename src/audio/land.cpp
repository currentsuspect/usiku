#include "audio/land.hpp"
using namespace asnd;
namespace {
struct Habit {
    float every, near, far; // seconds between two when everything suits them, metres away
};
constexpr Habit kHabits[] = {{6, 35, 160}, {9, 25, 90}, {2.4f, 10, 45}};
static_assert(std::size(kHabits) == size_t(Land::What::Count));
float hump(float x) {
    return x <= 0 || x >= 1 ? 0 : std::sin(x * kPi);
}
float turn(float& p, float hz, float dt) {
    p += hz * dt;
    p -= std::floor(p);
    return p;
}
} // namespace
Land::Land(float rate) : R(rate) {
    water.time(1.2f, R);
    bare.time(2, R);
    side.time(.5f, R);
    for (int i = 0; i < 2; ++i) {
        const float e = i ? 1.17f : 1.f;
        run[i].set(430 * e, .6f, R);
        fall[i].set(1500 * e, .5f, R);
        howl[i].set(300 * e, 3, R);
        sand[i].set(6200 * e, .6f, R);
    }
    valley.make(R, .067f, 1900, .55f);
    for (size_t k = 0; k < wait.size(); ++k)
        wait[k] = kHabits[k].every * n3.unit();
}
void Land::begin(What k, float ex, float ez) {
    for (Voice& v : all) {
        if (v.on)
            continue;
        const Habit& h = kHabits[size_t(k)];
        const float a = 2 * kPi * n3.unit(), d = h.near + (h.far - h.near) * n3.unit();
        v = Voice{};
        v.what = k, v.on = true;
        v.x = ex + d * std::cos(a), v.z = ez + d * std::sin(a), v.size = .65f + .35f * n3.unit();
        switch (k) {
        case What::Cock:
            v.lasts = 1.75f + .3f * n3.unit(), v.hz = 470 + 90 * n3.unit();
            v.throat.set(1250, 1.6f, R), v.throat2.set(2700, 2, R);
            break;
        case What::Bell: // every cow has her own
            v.lasts = 5 + 5 * n3.unit(), v.hz = 470 + 260 * n3.unit();
            break;
        default:
            v.lasts = .8f + 1.1f * n3.unit(), v.hz = 2900 + 900 * n3.unit();
            break;
        }
        ++times[size_t(k)];
        return;
    }
}
float Land::voice(Voice& v, float dt) {
    const float x = v.t / v.lasts;
    switch (v.what) {
    case What::Cock: { // ko, ko-ri, and the long one that breaks and runs down
        constexpr float from[] = {0, .13f, .27f, .42f, 1}, pitch[] = {1, 1.22f, 1.48f, 1.62f};
        int k = 0;
        while (k < 3 && x >= from[k + 1])
            ++k;
        const float q = (x - from[k]) / (from[k + 1] - from[k]), last = k == 3 ? 1.f : 0.f,
                    hz = v.hz * pitch[k] * (1 + .06f * hump(q)) * (1 - last * .40f * q * q) * (1 + .012f * n1());
        const float loud = std::min(1.f, q * 9) * std::min(1.f, (1 - q) * (last > 0 ? 2.6f : 7.f)),
                    s = (turn(v.p, hz, dt) < .22f ? 1.f : -.28f) + .16f * n1();
        return (v.throat.bp(s) + .6f * v.throat2.bp(s)) * loud * .8f;
    }
    case What::Bell: { // a step, a mouthful, a shake of the head: never in time
        v.next -= dt;
        v.hit += dt;
        if (v.next <= 0 && x < .9f) {
            const float q = n3.unit();
            v.next = q < .55f ? .16f + .25f * q : .5f + 1.5f * n3.unit();
            v.hit = 0, v.to = .35f + .65f * n3.unit();
        }
        const float dull = std::exp(-v.hit * 13), ring = std::exp(-v.hit * 24);
        return (std::sin(2 * kPi * turn(v.p, v.hz, dt)) * .62f * dull +
                std::sin(2 * kPi * turn(v.p2, v.hz * 1.51f, dt)) * .40f * ring + n1() * .22f * std::exp(-v.hit * 420)) *
               v.to * std::min(1.f, v.hit * 3000) * std::min(1.f, v.next * 200);
    }
    default: { // weavers, all of them at once about the same tree
        v.next -= dt;
        v.hit += dt;
        if (v.next <= 0) {
            v.next = .055f + .10f * n3.unit(), v.hit = 0, v.to = .75f + .6f * n3.unit(), v.p2 = n3();
        }
        const float q = v.hit / .045f;
        return std::sin(2 * kPi * turn(v.p, v.hz * v.to * (1 + .28f * v.p2 * q), dt)) * hump(q) * hump(x) * .35f;
    }
    }
}
void Land::render(const Country& c, float* out, int frames, float much) {
    auto get = [](const std::atomic<float>& a) { return a.load(std::memory_order_relaxed); };
    const float tWater = get(c.water), tBare = get(c.bare), grass = get(c.grass), homes = get(c.homes),
                dawn = get(c.dawn), day = get(c.day), rain = get(c.rain), wind = get(c.wind), ex = get(c.x),
                ez = get(c.z), rx = get(c.rightX), rz = get(c.rightZ), dt = 1 / R, span = float(frames) * dt;
    const float keen[] = {homes * (dawn + .07f * day), grass * (.8f * day + .3f * dawn),
                          std::max(grass * .7f, homes) * (dawn + .30f * day)};
    bool any = tWater + tBare + water.y + bare.y > .002f;
    for (size_t k = 0; k < wait.size(); ++k) {
        wait[k] -= span * keen[k] * (1 - .85f * rain);
        if (wait[k] <= 0) {
            wait[k] = kHabits[k].every * (.4f + 1.2f * n3.unit());
            begin(What(k), ex, ez);
        }
    }
    for (Voice& v : all) {
        if (!v.on)
            continue;
        any = true;
        const float dx = v.x - ex, dz = v.z - ez, d = std::sqrt(dx * dx + dz * dz) + .1f, pan = (dx * rx + dz * rz) / d,
                    g = 16 / (16 + d) * v.size;
        v.l = g * std::sqrt(.5f - .46f * pan);
        v.r = g * std::sqrt(.5f + .46f * pan);
        v.air.set(std::max(900.f, 8500 - 48 * d), .6f, R);
    }
    if (!any)
        return;
    const float ux = get(c.waterX) - ex, uz = get(c.waterZ) - ez, away = std::sqrt(ux * ux + uz * uz) + 4,
                over = std::clamp((ux * rx + uz * rz) / away, -1.f, 1.f);
    for (int i = 0; i < 2; ++i) // the note of the wind goes up with it, as it does round a corner
        howl[i].set((210 + 330 * lag) * (i ? 1.19f : 1.f), 2.2f + 2 * lag, R);
    for (int f = 0; f < frames; ++f) {
        const float w = water(tWater), b = bare(tBare), p = side(over) * .8f;
        float l = 0, r = 0, far = 0;
        if (w > .002f) {
            lap += dt;
            const float swell = 1 + .16f * std::sin(lap * 1.9f) + .10f * std::sin(lap * 3.7f + 1);
            const float a = n1(), e = n2(),
                        bed = 1.8f * w * (.3f + .7f * w) * swell; // near it, it is all round you; further off, one side
            l += (run[0].bp(a) * .16f + fall[0].bp(e) * .055f * w) * bed * (1 - std::max(0.f, p) * .8f);
            r += (run[1].bp(e) * .16f + fall[1].bp(a) * .055f * w) * bed * (1 + std::min(0.f, p) * .8f);
            for (Bubble& u : bubble) {
                if (u.t > .09f) {
                    if (n3.unit() < .00016f)
                        u = {0, 320 + 700 * n3.unit(), 0, .3f + .7f * n3.unit(), n3() * .7f};
                    continue;
                }
                const float q = std::sin(2 * kPi * turn(u.p, u.hz * (1 + u.t * 7), dt)) * std::exp(-u.t * 46) *
                                std::min(1.f, u.t * 900) * u.size * w * w * .13f;
                l += q * (.5f - .5f * u.pan) * (1 - std::max(0.f, p) * .8f);
                r += q * (.5f + .5f * u.pan) * (1 + std::min(0.f, p) * .8f);
                u.t += dt;
            }
        }
        if (b > .002f) {
            gustWait -= dt;
            if (gustWait <= 0) {
                const float q = n3.unit();
                gustWait = 2 + 5 * n3.unit(), gustTo = .12f + (.45f + .7f * wind) * q * q;
            }
            gust += (gustTo - gust) * dt * .6f;
            lag += (gust - lag) * dt * 1.4f;
            const float a = n1(), e = n2();
            l += (howl[0].bp(a) * (.12f + 1.25f * gust * gust) + sand[0].bp(e) * .35f * gust * gust * gust) * b;
            r += (howl[1].bp(e) * (.12f + 1.25f * lag * lag) + sand[1].bp(a) * .35f * lag * lag * lag) * b;
        }
        for (Voice& v : all) {
            if (!v.on)
                continue;
            const float y = v.air.lp(voice(v, dt));
            l += y * v.l * .42f, r += y * v.r * .42f, far += y * (v.l + v.r) * .3f;
            if ((v.t += dt) >= v.lasts)
                v.on = false;
        }
        float hl, hr;
        valley(far, hl, hr);
        out[f * 2] += (l + hl * .36f) * much;
        out[f * 2 + 1] += (r + hr * .36f) * much;
    }
}
