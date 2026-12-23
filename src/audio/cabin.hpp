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
    static constexpr unsigned kSpare = 8192;                    // kept free for a song that has to cut in at once
    int put(const float* stereo, int frames, bool all = false); // how many fitted; `all`: the spare room too
    unsigned written() const { return in.load(std::memory_order_relaxed); }
    void cut() { cut(written()); }                                       // drop what was not heard
    void cut(unsigned at) { from.store(at, std::memory_order_release); } // or only what comes before this
    // For the thread that plays
    int take(float* stereo, int frames);
    bool jumped = false; // the last take went past music that was cut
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
    float was[2]{}, step[2]{}; // the last of what played, to lean one song against the next where they meet
    float meter = 0, drift = 0, wait = 0, to = 0;
};
/// How far the knob on the radio, 0..1, turns the music up. Seven of ten is meant for listening, engine and all.
inline float turned(float at) {
    return 1.9f * std::pow(at, 1.2f);
}
/// Everything together must stay under full scale. It looks a moment ahead and turns the whole down in time, so that
/// a loud song is not bent out of shape. Below kTop nothing changes at all.
class Limiter {
public:
    static constexpr float kTop = .9f;
    static constexpr int kAhead = 96; // 2 ms at 48 kHz
    void render(float* stereo, int frames);

private:
    std::array<float, kAhead * 2> late{};
    std::array<float, kAhead> want{}, mean{};
    int at = 0;
    float held = 1, sum = kAhead;
    bool fresh = true;
};
