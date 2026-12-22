#pragma once
// Building blocks for live synthesis. One sample in, one sample out.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace asnd {
constexpr float kPi = 3.14159265358979f;

/// Glides to a target; `seconds` is the time to cover about 63% of the way.
struct Smooth {
    float y = 0, a = 1;
    void time(float seconds, float rate) { a = 1 - std::exp(-1 / std::max(1.f, seconds * rate)); }
    float operator()(float x) { return y += a * (x - y); }
};

/// White noise, -1..1. Same seed, same noise.
struct Noise {
    uint32_t s = 0x9E3779B9u;
    explicit Noise(uint32_t seed = 1) : s(seed * 2654435761u | 1u) {}
    float operator()() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return float(int32_t(s)) * (1.f / 2147483648.f);
    }
    float unit() { return 0.5f + 0.5f * (*this)(); }
};

/// State variable filter (trapezoidal), stable while its cutoff moves every sample.
struct Svf {
    float g = 0.1f, k = 1, a1 = 0, a2 = 0, a3 = 0, s1 = 0, s2 = 0, low = 0, band = 0, high = 0;
    void set(float hz, float q, float rate) {
        g = std::tan(kPi * std::clamp(hz, 5.f, rate * 0.45f) / rate);
        k = 1 / std::max(0.05f, q);
        a1 = 1 / (1 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void run(float x) {
        const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2 * v1 - s1;
        s2 = 2 * v2 - s2;
        low = v2;
        band = k * v1;
        high = x - k * v1 - v2; // band is scaled to unity gain at the cutoff
    }
    float lp(float x) {
        run(x);
        return low;
    }
    float bp(float x) {
        run(x);
        return band;
    }
    float hp(float x) {
        run(x);
        return high;
    }
};

/// Delay line with a fractional, movable length.
struct Delay {
    std::vector<float> b;
    uint32_t mask = 0, w = 0;
    void size(int samples) {
        uint32_t n = 1;
        while (int(n) < samples + 4)
            n <<= 1;
        b.assign(n, 0.f);
        mask = n - 1;
        w = 0;
    }
    void put(float x) { b[++w & mask] = x; }
    float get(float d) const { // 1 = the sample put just before the latest
        const uint32_t i = uint32_t(d);
        const float f = d - float(i);
        return b[(w - i) & mask] * (1 - f) + b[(w - i - 1) & mask] * f;
    }
};

/// Sine that takes its frequency every sample.
struct Sine {
    float p = 0;
    float operator()(float hz, float rate) {
        p += hz / rate;
        p -= std::floor(p);
        return std::sin(2 * kPi * p);
    }
};

/// Removes a constant offset.
struct DcBlock {
    float x1 = 0, y1 = 0;
    float operator()(float x) {
        y1 = x - x1 + 0.9985f * y1;
        x1 = x;
        return y1;
    }
};

/// Soft clip: unity slope for quiet sounds, never past +-1.
inline float drive(float x) {
    x = std::clamp(x, -3.f, 3.f);
    return x * (27 + x * x) / (27 + 9 * x * x);
}
} // namespace asnd

namespace asnd {
/// Four crossed delays with a dull top: a cheap sense of open space. Stereo out from one input.
struct Space {
    Delay d[4];
    Svf lp[4];
    float fb = 0.6f, len[4]{};
    void make(float rate, float seconds, float tone, float decay) { // `decay` 0..0.9
        const float k[4] = {1.f, 1.37f, 1.71f, 2.13f};
        fb = decay;
        for (int i = 0; i < 4; ++i) {
            len[i] = rate * seconds * k[i];
            d[i].size(int(len[i]) + 8);
            lp[i].set(tone * (1 - 0.1f * float(i)), 0.6f, rate);
        }
    }
    void operator()(float x, float& l, float& r) {
        float o[4];
        for (int i = 0; i < 4; ++i)
            o[i] = lp[i].lp(d[i].get(len[i]));
        const float s = (o[0] + o[1] + o[2] + o[3]) * 0.5f;
        for (int i = 0; i < 4; ++i)
            d[i].put(x + (o[i] - s) * fb);
        l = o[0] + 0.7f * o[2] - 0.3f * o[3];
        r = o[1] + 0.7f * o[3] - 0.3f * o[2];
    }
};
} // namespace asnd
