#pragma once
#include "aestra_sound/blocks.hpp"

#include <array>
#include <atomic>
#include <memory>
/// Music on its way from the thread that unpacks it to the one that plays it. One writes, one reads, nobody waits.
class Deck {
public:
    static constexpr unsigned kFrames = 1u << 16; // 1.4 s at 48 kHz
    Deck() : b(std::make_unique<float[]>(size_t(kFrames) * 2)) {}
    // For the thread that unpacks
    int put(const float* stereo, int frames); // how many fitted
    unsigned written() const { return in.load(std::memory_order_relaxed); }
    void cut() { from.store(in.load(std::memory_order_relaxed), std::memory_order_release); } // drop what was not heard
    // For the thread that plays
    int take(float* stereo, int frames);
    // For anybody
    unsigned played() const { return out.load(std::memory_order_acquire); }
    int waiting() const { return int(in.load(std::memory_order_acquire) - out.load(std::memory_order_acquire)); }

private:
    std::unique_ptr<float[]> b;
    std::atomic<unsigned> in{0}, out{0}, from{0};
};
/// The radio, heard from where you are: all of it in the car, a thud through the door from beside it.
class Cabin {
public:
    explicit Cabin(float rate);
    // Written by the game, read by the audio thread
    std::atomic<float> volume{0}, // 0..1, the knob on the radio and everything above it
        inside{1},                // 0: outside with the door shut .. 1: in the seat, or the door wide open
        far{0}, pan{0},           // where the car is from there, metres and -1..1
        worn{0},                  // 0: a radio as it left the shop .. 1: one good speaker left
        hunting{0};               // 1 while the dial is between stations
    std::atomic<bool> play{true}; // held: the music waits where it is
    std::atomic<float> level{0};  // how loud it is right now, for the needle
    Deck deck;
    void render(float* stereo, int frames);

private:
    float R;
    asnd::Smooth vol, in, away, side, wear, hunt, hold;
    std::array<asnd::Svf, 2> door, tin;
    asnd::Svf thud, band, whistle;
    asnd::Noise n{91}, crackle{92};
    asnd::Sine tune;
    float meter = 0, drift = 0, wait = 0, to = 0;
};
/// Everything together must stay under full scale. Below .8 nothing changes at all.
inline float ceiling(float x) {
    const float a = std::fabs(x);
    return a <= .8f ? x : std::copysign(.8f + .2f * std::tanh((a - .8f) / .2f), x);
}
