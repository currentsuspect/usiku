#include "audio/wild.hpp"
namespace {
float clamp01(float x) {
    return std::clamp(x, 0.f, 1.f);
}
float hump(float x) { // 0 at both ends, round on top
    return x <= 0 || x >= 1 ? 0 : std::sin(x * asnd::kPi);
}
float swell(float x, float in, float out) { // rises over `in`, falls over `out`, both parts of 1
    return clamp01(x / in) * clamp01((1 - x) / out);
}
float turn(float& p, float hz, float dt) {
    p += hz * dt;
    p -= std::floor(p);
    return std::sin(2 * asnd::kPi * p);
}
float dice(uint32_t& s) {
    s = s * 1664525u + 1013904223u;
    return float(s >> 8) / 16777216.f;
}
/// By night, by day, how often (seconds between two), how far off (metres, least and most).
struct Habit {
    float night, day, every, near, far;
};
constexpr Habit kHabits[] = {{1, .25f, 1.6f, 8, 34},   {1, 0, 3.0f, 14, 48},   {1, 0, 17, 35, 90}, {1, 0, 13, 22, 70},
                             {1, 0, 34, 40, 110},      {0, 1, 5.5f, 12, 60},   {0, 1, 11, 25, 80}, {0, 1, 19, 25, 90},
                             {.25f, .5f, 55, 90, 170}, {.6f, .6f, 16, 10, 45}, {1, 1, .30f, 3, 16}};
static_assert(std::size(kHabits) == size_t(Wild::Who::Count));
} // namespace
Wild::Wild(float rate) : R(rate) {
    deep.time(1.6f, R);
    fear.time(.35f, R);
    wet.time(6, R);
    for (int i = 0; i < 2; ++i) {
        const float e = i ? 1.13f : 1.f;
        leaf[i].set(3400 * e, .35f, R);
        bough[i].set(720 * e, .4f, R);
        under[i].set(150 * e, .6f, R);
        rustle[i].set(5200 * e, .7f, R);
    }
    canopy.make(R, .037f, 2300, .62f);
    for (size_t k = 0; k < wait.size(); ++k)
        wait[k] = kHabits[k].every * n3.unit();
}
void Wild::begin(Who k, float ex, float ez) {
    for (Voice& v : all) {
        if (v.on)
            continue;
        const Habit& h = kHabits[size_t(k)];
        const float a = 6.2831853f * n3.unit(), d = h.near + (h.far - h.near) * n3.unit();
        v = Voice{};
        v.who = k;
        v.on = true;
        v.x = ex + std::cos(a) * d;
        v.z = ez + std::sin(a) * d;
        v.tune = n3.s;
        v.size = .6f + .4f * n3.unit();
        const float q = n3.unit();
        switch (k) {
        case Who::Cricket:
            v.lasts = 5 + 9 * n3.unit(), v.hz = 3900 + 1300 * q, v.rate = 24 + 22 * n3.unit();
            break;
        case Who::Frog:
            v.lasts = 3 + 4 * n3.unit(), v.hz = 2350 + 800 * q, v.rate = 1.7f + 1.1f * n3.unit();
            break;
        case Who::Owl:
            v.lasts = 2.7f, v.hz = 370 + 60 * q;
            break;
        case Who::Nightjar:
            v.lasts = 1.7f, v.hz = 2200 + 300 * q;
            break;
        case Who::Hyrax:
            v.lasts = 11, v.hz = 760 + 160 * q;
            break;
        case Who::Robin:
            v.lasts = 2.2f + 2 * n3.unit(), v.hz = 2300 + 500 * q;
            break;
        case Who::Tinker:
            v.lasts = 6 + 6 * n3.unit(), v.hz = 1050 + 220 * q, v.rate = 2.1f + .5f * n3.unit();
            break;
        case Who::Turaco:
            v.lasts = 2.6f, v.hz = 185 + 40 * q;
            break;
        case Who::Colobus:
            v.lasts = 5.5f, v.hz = 24 + 6 * q;
            break;
        case Who::Branch:
            v.lasts = 1.1f, v.hz = 240 + 260 * q;
            break;
        default:
            v.lasts = .09f, v.hz = 900 + 1500 * q;
        }
        const bool rough = k == Who::Turaco || k == Who::Hyrax;
        v.throat.set(rough ? v.hz * (k == Who::Hyrax ? 1.6f : 4.6f) : k == Who::Colobus ? 330 : v.hz * 1.9f, 3, R);
        v.throat2.set(k == Who::Colobus ? 720 : 1900 + 400 * q, 3.5f, R);
        ++calls[size_t(k)];
        return;
    }
}
/// One sample of one animal, as it is close to. Every one is built from what its throat, wing or leg does.
float Wild::voice(Voice& v, float dt) {
    const float t = v.t, x = t / v.lasts;
    switch (v.who) {
    case Who::Cricket: { // one wing drawn over the other: short pulses in threes, the whole coming and going
        const float beat = t * v.rate, in = beat - std::floor(beat);
        const bool rests = int(beat) % 4 == 3;
        return rests ? 0
                     : turn(v.p, v.hz * (1 - .02f * in), dt) * hump(in / .7f) * swell(x, .2f, .3f) *
                           (.6f + .4f * std::sin(t * 1.3f)) * .16f;
    }
    case Who::Frog: { // a drop of glass
        const float beat = t * v.rate, in = (beat - std::floor(beat)) / v.rate;
        return turn(v.p, v.hz * (1 + .05f * std::exp(-in * 60)), dt) * std::exp(-in * 42) * clamp01(in * 900) *
               swell(x, .1f, .3f) * .42f;
    }
    case Who::Owl: { // hoo-hu; hu-hu-hu hoo
        static constexpr float at[] = {0, .42f, 1.10f, 1.31f, 1.52f, 1.86f},
                               lasts[] = {.26f, .15f, .13f, .13f, .13f, .42f};
        float s = 0;
        for (int i = 0; i < 6; ++i)
            if (const float q = (t - at[i]) / lasts[i]; q > 0 && q < 1) {
                const float w = turn(v.p, v.hz * (.94f + .08f * hump(q) - (i == 5 ? .05f * q : 0)), dt);
                s = (w + .14f * w * w * w + .05f * n1()) * std::pow(hump(q), .7f);
            }
        return s * .85f;
    }
    case Who::Nightjar: { // a long whistle that falls, then one that shivers
        if (t < .42f)
            return turn(v.p, v.hz * (1.24f - .34f * t / .42f), dt) * hump(t / .42f) * .5f;
        if (const float q = (t - .52f) / 1.05f; q > 0 && q < 1)
            return turn(v.p, v.hz * (1 + .07f * std::sin(t * 88)), dt) * hump(q) * (.65f + .35f * std::sin(t * 88)) *
                   .5f;
        return 0;
    }
    case Who::Hyrax: { // a door that creaks, again and again, and then screams
        if (t < 7) {
            const float each = .52f - .02f * t, at = std::fmod(t, each) / (each * .55f);
            if (at > 1)
                return 0;
            v.p += (34 + 26 * at) * dt;
            const float tick = v.p >= 1 ? (v.p -= 1, 1.f) : 0.f;
            return v.throat.bp(tick * 26 + n1() * .10f) * hump(at) * (.35f + .65f * t / 7) * 1.1f;
        }
        const float each = 1.3f, in = std::fmod(t - 7, each) / .95f;
        if (in > 1)
            return 0;
        const float hz = v.hz * (.8f + .9f * hump(in * .9f + .1f)), w = turn(v.p, hz, dt);
        const float saw =
            asnd::drive(3 * w + 1.2f * std::sin(4 * asnd::kPi * v.p + 1)) * (.8f + .2f * std::sin(t * 210));
        return v.throat.bp(saw + n1() * .5f) * std::pow(hump(in), .6f) * 1.1f;
    }
    case Who::Robin: { // a phrase made up on the spot, sung twice with the end changed
        uint32_t s = v.tune;
        float at = 0;
        const float half = v.lasts * .5f, here = std::fmod(t, half);
        for (int i = 0; i < 9 && at < half; ++i) {
            const float l = .07f + .17f * dice(s), hz = v.hz * std::exp2((dice(s) - .5f) * 1.1f),
                        glide = (dice(s) - .5f) * .35f, q = (here - at) / l;
            if (q > 0 && q < 1)
                return turn(v.p, hz * (1 + glide * q + (i % 3 == 2 ? .03f * std::sin(t * 190) : 0)), dt) * hump(q) *
                       .42f;
            at += l + .03f + .09f * dice(s);
        }
        return 0;
    }
    case Who::Tinker: { // a small hammer on a small anvil
        const float beat = t * v.rate, in = (beat - std::floor(beat)) / v.rate;
        return turn(v.p, v.hz, dt) * clamp01(in * 300) * std::exp(-in * 34) * .5f;
    }
    case Who::Turaco: { // coarse barks that hurry, then slow down
        const float beat = t * (4.4f + 1.6f * hump(x)), in = (beat - std::floor(beat)) / .55f;
        v.p += v.hz * (1.1f - .25f * std::min(1.f, in)) * dt;
        const float tick = v.p >= 1 ? (v.p -= 1, 1.f) : 0.f;
        const float e = tick * 9 + n1() * .5f;
        return in > 1 ? 0 : (v.throat.bp(e) + .5f * v.throat2.bp(e)) * hump(in) * swell(x, .15f, .4f) * 1.4f;
    }
    case Who::Colobus: { // a whole troop's roar, from the next valley
        v.p += v.hz * (.9f + .3f * hump(x) + .1f * n2()) * dt;
        const float tick = v.p >= 1 ? (v.p -= 1, 1.f) : 0.f, e = tick * 22 + n1() * .22f,
                    roll = .55f + .45f * std::sin(t * 11 + 2 * std::sin(t * 1.7f));
        return (v.throat.bp(e) + .5f * v.throat2.bp(e)) * roll * swell(x, .2f, .4f) * 1.6f;
    }
    case Who::Branch: { // wood under load: a few slips of the grain
        v.p2 += (12 + 40 * hump(x)) * (1 + n2() * .5f) * dt;
        const float tick = v.p2 >= 1 ? (v.p2 -= 1, .5f + .5f * n1.unit()) : 0.f;
        return (v.throat.bp(tick * 22) + .35f * v.throat2.bp(tick * 14)) * swell(x, .2f, .4f) * .7f;
    }
    default: { // water off a leaf onto a leaf
        return (turn(v.p, v.hz * (1 + .5f * x), dt) * .5f + n1() * .3f * std::exp(-t * 400)) * std::exp(-t * 70) *
               clamp01(t * 1500) * clamp01((1 - x) * 8) * .30f;
    }
    }
}
void Wild::render(const Woods& w, float* out, int frames, float much) {
    auto get = [](const std::atomic<float>& a) { return a.load(std::memory_order_relaxed); };
    const float tDeep = get(w.deep), dark = get(w.dark), rain = get(w.rain), wind = get(w.wind), ex = get(w.x),
                ez = get(w.z), rx = get(w.rightX), rz = get(w.rightZ), noise = clamp01(get(w.noise)), dt = 1 / R;
    if (tDeep < .001f && deep.y < .001f)
        return;
    const float span = float(frames) * dt;
    for (size_t k = 0; k < wait.size(); ++k) { // who feels like calling
        const Habit& h = kHabits[k];
        const Who who = Who(k);
        float keen = h.day + (h.night - h.day) * dark;
        if (who == Who::Colobus) // at first and last light
            keen = hump(dark) * .9f + .05f;
        if (who == Who::Drip)
            keen = clamp01(wet.y * 1.5f - .1f) * 1.2f;
        else if (who == Who::Branch)
            keen *= .4f + wind;
        else
            keen *= (1 - .8f * rain) * (1 - fear.y);
        wait[k] -= span * keen * tDeep;
        if (wait[k] <= 0) {
            wait[k] = h.every * (.45f + 1.1f * n3.unit());
            begin(who, ex, ez);
        }
    }
    for (Voice& v : all) { // where each of them is from here
        if (!v.on)
            continue;
        const float dx = v.x - ex, dz = v.z - ez, d = std::sqrt(dx * dx + dz * dz) + .1f, pan = (dx * rx + dz * rz) / d,
                    g = 13 / (13 + d) * v.size;
        v.l = g * std::sqrt(.5f - .46f * pan);
        v.r = g * std::sqrt(.5f + .46f * pan);
        v.air.set(std::max(900.f, 9500 - 62 * d), .6f, R); // far off, the leaves in between take the top away
    }
    for (int f = 0; f < frames; ++f) {
        const float in = deep(tDeep), scared = fear(noise), damp = wet(rain);
        gustWait -= dt;
        if (gustWait <= 0) {
            const float q = n3.unit();
            gustWait = 2.5f + 5 * n3.unit();
            gustTo = .10f + (.25f + .9f * wind) * q * q;
        }
        gust += (gustTo - gust) * dt * .55f;
        lag[0] += (gust - lag[0]) * dt * 2.2f; // it comes in from one side and leaves by the other
        lag[1] += (lag[0] - lag[1]) * dt * .9f;
        slow += dt;
        float l = 0, r = 0, far = 0;
        for (int i = 0; i < 2; ++i) {
            const float a = i ? n2() : n1(), g = lag[i];
            // Leaves are thousands of small knocks, not one hiss: the noise is let through in flickers
            flick[i] += ((n3() > .55f - .5f * g ? 1.f : .25f) - flick[i]) * dt * 900;
            const float s = leaf[i].bp(a) * flick[i] * (.010f + .15f * g * g) +
                            rustle[i].bp(a) * flick[i] * .05f * g * g * g + bough[i].bp(a) * (.008f + .10f * g * g) +
                            under[i].lp(a) * (.03f + .16f * g);
            (i ? r : l) += s;
        }
        for (Voice& v : all) {
            if (!v.on)
                continue;
            const bool alive = v.who < Who::Branch;
            const float s = v.air.lp(voice(v, dt)) * (alive ? 1 - .92f * scared : 1.f);
            l += s * v.l * .30f;
            r += s * v.r * .30f;
            far += s * (v.l + v.r) * .5f;
            if ((v.t += dt) >= v.lasts)
                v.on = false;
        }
        float hl, hr;
        canopy(far * .5f, hl, hr);
        (void)damp;
        out[f * 2] += (l + hl * .16f) * in * much;
        out[f * 2 + 1] += (r + hr * .16f) * in * much;
    }
}
