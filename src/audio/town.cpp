#include "audio/town.hpp"

#include <algorithm>
#include <cmath>
using namespace asnd;
namespace {
constexpr float kTau = 6.2831853f;
struct Habit {
    float every, day, night, near, far; // seconds between two of them, how keen by day and by night, metres away
};
constexpr Habit kHabits[] = {
    {7, 1, .7f, 25, 90},    // Horn
    {11, 1, .05f, 14, 50},  // Hammer
    {9, 1, .6f, 30, 45},    // Boda
    {10, 1, 0, 12, 50},     // Crow
    {13, .1f, 1, 30, 100},  // Dog
    {31, .6f, .5f, 12, 40}, // Shutter
};
float wrap(float x) {
    return x - std::floor(x);
}
} // namespace
Town::Town(float rate) : R(rate) {
    busy.time(1.4f, R);
    for (size_t i = 0; i < crowd.size(); ++i) {
        Talker& t = crowd[i];
        t.pitch = i % 2 ? 105 + 13 * float(i) : 178 + 12 * float(i);
        t.pan = -.9f + 1.8f * float(i) / float(crowd.size() - 1);
        t.low.set(480 + 45 * float(i), 2.2f, R);
        t.high.set(1250 + 130 * float(i), 3, R);
    }
    hum[0].set(210, .5f, R);
    hum[1].set(240, .5f, R);
    for (int i = 0; i < 2; ++i) {
        tin[i].set(i ? 1480 : 1230, 2.4f, R);
        sheet[i].set(i ? 610 : 520, 1.3f, R);
    }
    pour.time(1.2f, R);
    walls.make(R, .031f, 2600, .55f);
    for (size_t k = 0; k < wait.size(); ++k)
        wait[k] = kHabits[k].every * n3.unit();
}
void Town::begin(What k, float ex, float ez) {
    for (Voice& v : all) {
        if (v.on)
            continue;
        const Habit& h = kHabits[size_t(k)];
        const float a = kTau * n3.unit(), d = h.near + (h.far - h.near) * n3.unit();
        v = {
            .what = k, .on = true, .x = ex + d * std::cos(a), .z = ez + d * std::sin(a), .size = .7f + .3f * n3.unit()};
        switch (k) {
        case What::Horn:
            v.lasts = 1.1f, v.hz = 390 + 90 * n3.unit(), v.beat = n3.unit() < .5f ? .14f : .24f;
            break;
        case What::Hammer:
            v.lasts = 3 + 3 * n3.unit(), v.hz = 1150 + 700 * n3.unit(), v.beat = .42f + .2f * n3.unit();
            break;
        case What::Boda: // comes from one side and leaves by the other
            v.lasts = 9, v.hz = 46 + 14 * n3.unit();
            v.dx = -2 * d * std::cos(a + .35f) / v.lasts, v.dz = -2 * d * std::sin(a + .35f) / v.lasts;
            break;
        case What::Crow:
            v.lasts = 1.6f, v.hz = 540 + 120 * n3.unit(), v.beat = .40f;
            break;
        case What::Dog:
            v.lasts = 1.2f + 1.4f * n3.unit(), v.hz = 330 + 190 * n3.unit(), v.beat = .33f;
            break;
        default:
            v.lasts = 1.7f, v.hz = 620, v.beat = .05f;
            break;
        }
        v.body.set(k == What::Boda     ? 520
                   : k == What::Horn   ? 1500
                   : k == What::Hammer ? v.hz
                                       : v.hz * 2.1f,
                   k == What::Hammer ? 9 : 1.1f, R);
        ++times[size_t(k)];
        return;
    }
}
float Town::voice(Voice& v, float dt) {
    const float in = std::min(1.f, v.t * 60), out = std::min(1.f, (v.lasts - v.t) * 12), n = n1(),
                b = v.beat > 0 ? wrap(v.t / v.beat) : 0;
    switch (v.what) {
    case What::Horn: { // two reeds a third apart, pressed two or three times
        const bool down = b < .62f && v.t < v.beat * 3;
        v.p = wrap(v.p + v.hz * dt), v.p2 = wrap(v.p2 + v.hz * 1.26f * dt);
        return v.body.lp((v.p < .3f ? 1.f : -.43f) + (v.p2 < .3f ? 1.f : -.43f)) * (down ? .42f : 0.f) * in;
    }
    case What::Hammer: { // steel on steel, and the pause when the piece is turned
        const float at = b * v.beat, rest = wrap(v.t / (v.beat * 5)) > .8f ? 0.f : 1.f, hit = std::exp(-at * 26) * rest;
        v.p = wrap(v.p + v.hz * dt), v.p2 = wrap(v.p2 + v.hz * 2.76f * dt);
        return (std::sin(kTau * v.p) * .5f + std::sin(kTau * v.p2) * .3f * hit) * hit +
               n * std::exp(-at * 300) * rest * .8f;
    }
    case What::Boda: { // one cylinder, and it lets you know
        const float gait = 1 + .35f * std::sin(v.t * .8f);
        v.p = wrap(v.p + v.hz * gait * dt);
        return v.body.lp(std::exp(-v.p * 7) * (1.6f + .5f * n) - .23f) * in * std::min(1.f, (v.lasts - v.t) * .8f);
    }
    case What::Crow: { // a harsh throat that falls
        const float gate = b < .62f ? std::sin(3.14159f * b / .62f) : 0;
        v.p = wrap(v.p + v.hz * (1.12f - .3f * b) * (1 + .05f * n) * dt);
        return v.body.bp((v.p < .2f ? 1.f : -.25f) + n * .35f) * gate * .8f * out;
    }
    case What::Dog: {
        const float gate = b < .36f ? std::sin(3.14159f * b / .36f) : 0;
        v.p = wrap(v.p + v.hz * (1.25f - .8f * b) * dt);
        return v.body.bp((v.p * 2 - 1) + n * .5f) * gate * gate * out;
    }
    default: // a steel shutter: a rattle that speeds up, and a bang
        v.beat = std::max(.022f, v.beat - .018f * dt);
        return v.t < 1.4f ? v.body.bp(n * std::exp(-wrap(v.t / v.beat) * 5)) * .8f * in
                          : v.body.bp(n) * std::exp(-(v.t - 1.4f) * 22) * 1.6f;
    }
}
void Town::render(const Streets& s, float* out, int frames, float much) {
    auto get = [](const std::atomic<float>& a) { return a.load(std::memory_order_relaxed); };
    const float tBusy = get(s.busy), dark = get(s.dark), rain = get(s.rain), ex = get(s.x), ez = get(s.z),
                rx = get(s.rightX), rz = get(s.rightZ), dt = 1 / R, span = float(frames) * dt;
    if (tBusy < .01f && busy.y < .003f)
        return;
    for (size_t k = 0; k < wait.size(); ++k) {
        const Habit& h = kHabits[k];
        wait[k] -= span * (h.day + (h.night - h.day) * dark) * (1 - .7f * rain) * tBusy;
        if (wait[k] <= 0) {
            wait[k] = h.every * (.45f + 1.1f * n3.unit());
            begin(What(k), ex, ez);
        }
    }
    for (Voice& v : all) {
        if (!v.on)
            continue;
        v.x += v.dx * span, v.z += v.dz * span;
        const float dx = v.x - ex, dz = v.z - ez, d = std::sqrt(dx * dx + dz * dz) + .1f, pan = (dx * rx + dz * rz) / d,
                    g = 12 / (12 + d) * v.size;
        v.l = g * std::sqrt(.5f - .46f * pan);
        v.r = g * std::sqrt(.5f + .46f * pan);
        v.air.set(std::max(800.f, 7500 - 60 * d), .6f, R);
    }
    const float talk = (1 - .55f * dark) * (1 - .6f * rain);
    for (int f = 0; f < frames; ++f) {
        const float in = busy(tBusy);
        float l = hum[0].lp(n1()) * .10f, r = hum[1].lp(n2()) * .10f, far = 0; // streets further off
        if (const float wet = pour(rain); wet > .003f) { // every awning is a drum: single drops, then a roar
            for (int i = 0; i < 2; ++i) {
                drop[i] *= .990f;
                if (n1.unit() < .00005f + .0042f * wet)
                    drop[i] = .35f + .65f * n3.unit();
                const float x = n2() * drop[i];
                (i ? r : l) += (tin[i].bp(x) * .50f + sheet[i].bp(x) * .62f) * std::sqrt(wet) * 1.5f;
            }
        }
        for (Talker& t : crowd) { // syllables, in runs, with breaths between them
            t.wait -= dt;
            if (t.wait <= 0) {
                const bool breath = n3.unit() < .16f;
                t.wait = breath ? .4f + .9f * n3.unit() : .09f + .13f * n3.unit();
                t.to = breath ? 0 : t.to > .3f ? .12f : .5f + .5f * n3.unit();
            }
            t.open += (t.to - t.open) * dt * 38;
            t.p = wrap(t.p + t.pitch * (1 + .16f * t.open) * dt);
            const float x = (t.p < .25f ? .75f : -.25f) + n2() * .22f,
                        y = (t.low.bp(x) + t.high.bp(x) * .45f * t.open) * t.open * .055f * talk;
            l += y * (.5f - .4f * t.pan), r += y * (.5f + .4f * t.pan), far += y * .5f;
        }
        for (Voice& v : all) {
            if (!v.on)
                continue;
            const float y = v.air.lp(voice(v, dt));
            l += y * v.l * .34f, r += y * v.r * .34f, far += y * (v.l + v.r) * .3f;
            if ((v.t += dt) >= v.lasts)
                v.on = false;
        }
        float hl, hr;
        walls(far, hl, hr);
        out[f * 2] += (l + hl * .30f) * in * much;
        out[f * 2 + 1] += (r + hr * .30f) * in * much;
    }
}
