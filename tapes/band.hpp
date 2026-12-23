#pragma once
// The players behind the songs on the tapes. Each one takes a list of notes and plays them into a stereo track; the
// song says who plays what, and when. Nothing here is recorded.
#include "aestra_sound/blocks.hpp"

#include <array>
#include <cmath>
#include <vector>
namespace band {
constexpr float kRate = 48000, kTau = 6.2831853f;
struct Note {
    float at, lasts, key, hard; // seconds, seconds, MIDI number, 0..1
    float pan = 0;
};
inline float hz(float key) {
    return 440 * std::exp2((key - 69) / 12);
}
struct Track {
    std::vector<float> l, r;
    explicit Track(float seconds) : l(size_t(seconds * kRate)), r(l.size()) {}
    void put(size_t i, float x, float pan) {
        if (i < l.size())
            l[i] += x * std::sqrt(.5f - .5f * pan), r[i] += x * std::sqrt(.5f + .5f * pan);
    }
    void add(const Track& t, float much) {
        for (size_t i = 0; i < l.size(); ++i)
            l[i] += t.l[i] * much, r[i] += t.r[i] * much;
    }
};
/// An electric piano: a soft hammer on a metal bar. Struck harder it barks, and it leans from side to side.
inline void keys(Track& to, const std::vector<Note>& all) {
    for (const Note& n : all) {
        const float f = hz(n.key), ring = 2.6f * std::exp2((60 - n.key) / 24), let = n.at + n.lasts;
        float a = 0, b = 0, c = 0;
        const size_t from = size_t(n.at * kRate), many = size_t((n.lasts + .5f) * kRate);
        for (size_t i = 0; i < many; ++i) {
            const float t = float(i) / kRate, now = n.at + t, off = now > let ? std::exp(-(now - let) * 11) : 1;
            a += f / kRate, b += f * 1.0007f / kRate, c += f * 14 / kRate;
            a -= std::floor(a), b -= std::floor(b), c -= std::floor(c);
            const float bark = (.35f + 1.5f * n.hard * n.hard) * std::exp(-t * 3.2f),
                        tine = f * 14 < 15000 ? .10f * n.hard * std::exp(-t * 16) * std::sin(kTau * c) : 0;
            const float x = std::sin(kTau * a + bark * std::sin(kTau * b)) * std::exp(-t / ring) + tine;
            to.put(from + i, x * off * std::min(1.f, t * 420) * (.25f + .75f * n.hard),
                   .42f * std::sin(kTau * 4.1f * now));
        }
    }
}
/// A guitar with nylon on it, or thin steel when `bright`: a plucked string is a loop that loses a little each time
/// round.
inline void guitar(Track& to, const std::vector<Note>& all, float bright) {
    asnd::Noise dice(41);
    for (const Note& n : all) {
        const float period = kRate / hz(n.key) - 1.5f, rest = .996f - .0011f * std::max(0.f, n.key - 60);
        asnd::Delay string;
        string.size(int(period) + 4);
        asnd::Svf nail, wood, chest;
        nail.set(1100 + 5200 * bright * (.4f + .6f * n.hard), .6f, kRate);
        wood.set(205, 1.6f, kRate), chest.set(430, 1.3f, kRate);
        const int pluck = int(period), where = std::max(1, int(period * .19f)); // near the bridge, a fifth of the way
        std::vector<float> burst(size_t(pluck + where + 1));
        for (int i = 0; i < pluck; ++i) {
            const float x = nail.lp(dice());
            burst[size_t(i)] += x, burst[size_t(i + where)] -= x;
        }
        float was = 0;
        const size_t from = size_t(n.at * kRate), many = size_t((n.lasts + .35f) * kRate);
        for (size_t i = 0; i < many; ++i) {
            const float t = float(i) / kRate, y = string.get(period), soft = .5f * (y + was),
                        damp = t > n.lasts ? .93f : 1;
            was = y;
            const float x = (i < burst.size() ? burst[i] : 0) + soft * rest * damp;
            string.put(x);
            to.put(from + i, (x + 1.1f * wood.bp(x) + .7f * chest.bp(x)) * n.hard * .9f, n.pan);
        }
    }
}
/// A round bass with enough of an edge to be heard on a small speaker. It slides into a note that touches the last.
inline void bass(Track& to, const std::vector<Note>& all) {
    float p = 0, f = 0, end = -1;
    for (const Note& n : all) {
        const float want = hz(n.key);
        f = n.at - end < .02f && f > 0 ? f : want;
        const size_t from = size_t(n.at * kRate), many = size_t((n.lasts + .05f) * kRate);
        for (size_t i = 0; i < many; ++i) {
            const float t = float(i) / kRate;
            f += (want - f) * .0009f;
            p += f / kRate, p -= std::floor(p);
            const float x = std::sin(kTau * p) + (.34f * std::sin(kTau * 2 * p) + .16f * std::sin(kTau * 3 * p)) *
                                                     (.4f + .6f * std::exp(-t * 5)),
                        g = std::min(1.f, t * 170) * std::exp(-t * .55f) *
                            std::min(1.f, std::max(0.f, (n.lasts + .05f - t) * 20));
            to.put(from + i, asnd::drive(x * 1.15f * n.hard) * g, 0);
        }
        end = n.at + n.lasts;
    }
}
/// Somebody humming, and two friends who are nearly in tune with them. No words, but you can hear where they would go.
inline void hum(Track& to, const std::vector<Note>& all, float open) {
    asnd::Noise n(71);
    for (int who = 0; who < 3; ++who) {
        const float off = who == 0   ? 0.f
                          : who == 1 ? .09f
                                     : -.08f,
                    late = .011f * float(who), side = float(who - 1) * .55f;
        asnd::Svf one, two, three, breath;
        one.set(380 + 170 * open + 12 * float(who), 3.2f, kRate), two.set(820 + 260 * open, 4, kRate);
        three.set(2500, 3, kRate), breath.set(2300, .8f, kRate);
        float p = 0, key = 0, amp = 0, last = -9;
        for (size_t k = 0; k < all.size(); ++k) {
            const Note& m = all[k];
            if (m.at - last > .25f)
                key = m.key - .9f; // the first note is scooped up into
            const float next = k + 1 < all.size() ? all[k + 1].at : 1e9f, until = std::min(m.at + m.lasts + .4f, next);
            for (size_t i = size_t(m.at * kRate); i < size_t(until * kRate); ++i) {
                const float t = float(i) / kRate - m.at, held = t < m.lasts ? m.hard : 0;
                key += (m.key - key) * .00052f;
                amp += (held - amp) * (held > amp ? .00042f : .00020f);
                const float shake = .16f * std::min(1.f, std::max(0.f, t - .35f) * 2) *
                                    std::sin(kTau * (5.1f + .3f * float(who)) * (t + m.at));
                p += hz(key + off + shake) / kRate, p -= std::floor(p);
                const float throat = p < .55f ? .5f - .5f * std::cos(kTau * p / .55f) - .275f / .55f * .5f : -.25f;
                const float x = one.bp(throat) * 1.5f + two.bp(throat) * (.35f + .5f * open) + three.bp(throat) * .10f +
                                breath.bp(n()) * .022f;
                to.put(i + size_t(late * kRate), x * amp * (who ? .55f : 1.f), side);
            }
            last = until;
        }
    }
}
enum class Hit : uint8_t { Kick, Snare, Rim, Hat, Open, Shaker };
struct Beat {
    float at;
    Hit what;
    float hard;
};
inline void drums(Track& to, const std::vector<Beat>& all) {
    asnd::Noise n(91);
    for (const Beat& b : all) {
        asnd::Svf f, g;
        const bool hat = b.what == Hit::Hat || b.what == Hit::Open;
        f.set(hat ? 7600.f : b.what == Hit::Shaker ? 5200.f : 1900.f, hat ? .8f : 1.1f, kRate);
        g.set(b.what == Hit::Snare ? 330.f : 900.f, 1.2f, kRate);
        float p = 0, q = 0;
        const size_t from = size_t(b.at * kRate);
        for (size_t i = 0; i < size_t(.55f * kRate); ++i) {
            const float t = float(i) / kRate, x = n();
            float y = 0, pan = 0;
            switch (b.what) {
            case Hit::Kick: // a felt beater, and the room it stands in
                p += (47 + 95 * std::exp(-t * 34)) / kRate;
                y = asnd::drive(1.5f * std::sin(kTau * p) * std::exp(-t * 8.5f)) + f.lp(x) * .10f * std::exp(-t * 260);
                break;
            case Hit::Snare:
                p += (182 + 40 * std::exp(-t * 60)) / kRate, q += 331 / kRate;
                y = (.55f * std::sin(kTau * p) + .22f * std::sin(kTau * q)) * std::exp(-t * 21) +
                    (.62f * f.bp(x) + .25f * g.bp(x)) * std::exp(-t * 15);
                pan = .06f;
                break;
            case Hit::Rim:
                p += 1720 / kRate, q += 477 / kRate;
                y = (.5f * std::sin(kTau * p) + .5f * std::sin(kTau * q)) * std::exp(-t * 95) +
                    f.bp(x) * .3f * std::exp(-t * 210);
                pan = -.22f;
                break;
            case Hit::Hat:
            case Hit::Open:
                y = f.hp(x) * .34f * std::exp(-t * (b.what == Hit::Hat ? 62 : 11));
                pan = .30f;
                break;
            case Hit::Shaker: // seeds in a flat reed box, thrown one way and caught
                y = f.bp(x) * .42f * std::min(1.f, t * 60) * std::exp(-t * 34);
                pan = -.38f;
                break;
            }
            to.put(from + i, y * b.hard * std::min(1.f, (.55f - t) * 30), pan);
        }
    }
}
/// A room to put them all in: eight paths of different lengths, each handing on to the others.
inline Track room(const Track& dry, float tail, float tone) {
    constexpr std::array<int, 8> kLong = {1687, 1999, 2371, 2689, 3049, 3467, 3931, 4421};
    Track wet(float(dry.l.size()) / kRate);
    std::array<asnd::Delay, 8> d;
    std::array<asnd::Svf, 8> lp;
    std::array<float, 8> keep{};
    for (size_t k = 0; k < 8; ++k) {
        d[k].size(kLong[k] + 4), lp[k].set(tone, .6f, kRate);
        keep[k] = std::pow(.001f, float(kLong[k]) / kRate / tail);
    }
    asnd::Svf low[2];
    low[0].set(190, .6f, kRate), low[1].set(190, .6f, kRate);
    for (size_t i = 0; i < dry.l.size(); ++i) {
        std::array<float, 8> o{};
        float sum = 0;
        for (size_t k = 0; k < 8; ++k)
            sum += o[k] = lp[k].lp(d[k].get(float(kLong[k]))) * keep[k];
        const float in[2] = {low[0].hp(dry.l[i]), low[1].hp(dry.r[i])};
        for (size_t k = 0; k < 8; ++k)
            d[k].put(in[k & 1] * .35f + o[k] - sum * .25f);
        wet.l[i] = o[0] - o[2] + o[4] - o[6], wet.r[i] = o[1] - o[3] + o[5] - o[7];
    }
    return wet;
}
/// And the cassette it all went on to: it never runs quite evenly, it rounds the peaks, and it breathes.
inline void cassette(Track& t, float loud) {
    asnd::Noise hiss(131), drift(132);
    asnd::Svf top[2], bottom[2], air[2], bright[2];
    asnd::Delay head[2];
    for (int c = 0; c < 2; ++c)
        bright[c].set(2600, .5f, kRate), top[c].set(14500, .62f, kRate), bottom[c].set(38, .7f, kRate),
            air[c].set(4200, .5f, kRate), head[c].size(900);
    float wander = 0;
    for (size_t i = 0; i < t.l.size(); ++i) {
        const float s = float(i) / kRate;
        wander += (drift() * 60 - wander) * .00002f;
        const float d = 400 + 46 * std::sin(kTau * .55f * s) + 1.1f * std::sin(kTau * 6.7f * s) + 40 * wander;
        std::vector<float>* side[2] = {&t.l, &t.r};
        for (int c = 0; c < 2; ++c) {
            float& x = (*side[c])[i];
            const float y = bottom[c].hp(x);
            head[c].put(asnd::drive((y + .8f * bright[c].hp(y)) * loud)); // recorded bright, as anybody would
            x = .92f * top[c].lp(head[c].get(d)) + air[c].bp(hiss()) * .0016f;
        }
    }
}
} // namespace band
