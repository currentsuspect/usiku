#pragma once
#include "aestra_sound/blocks.hpp"
#include "world/stuff.hpp"

#include <array>
#include <atomic>
/// Things hitting things. Every material is a handful of resonances that do not fit together, as in the real object,
/// and is set going by the blow itself: the harder it is, the shorter the touch and the brighter the sound. Thin things
/// fold in many small blows, loose things bounce. No recordings, and no two hits alike.
class Impacts {
public:
    explicit Impacts(float rate);
    /// From the game. `hard` 0..1; `pan` -1 left .. 1 right; `gap` metres; `wait` seconds.
    void hit(Stuff what, float hard, float pan = 0, float gap = 0, float wait = 0);
    /// A car running into something: its weight, its skin, the thing itself and what falls off.
    /// `fast` is how much faster it was than the hardest knock, 0..1: a big one is not louder but longer and heavier.
    void crash(Stuff on, float hard, float pan = 0, float gap = 0, float fast = 0);
    int cutShort() const { return cut; } // sounds that had to make room while still being heard
    /// From the audio thread: adds to what is there.
    void render(float* stereo, int frames, float volume);
    static constexpr int kModes = 10;

private:
    struct Order {
        Stuff what{};
        float hard = 0, pan = 0, gap = 0, wait = 0;
    };
    struct Voice {
        const struct Make* make = nullptr; // silent without one
        float wait = 0, age = 0, life = 0, hard = 0, amp = 0, left = 1, right = 1;
        float a[kModes]{}, b[kModes]{}, in[kModes]{}, y1[kModes]{}, y2[kModes]{};
        float pulse = 0, pulseStep = 0, pulseAmp = 0; // the blow going on now
        float dust = 0;                               // noise of the surfaces rubbing
        float bounce = 0, gapB = 0, ampB = 0;         // to the next bounce, the time between, how high
        float dull = 1, dulled = 0;                   // air between it and the ear
        float level = 0;                              // how loud it is now
        asnd::Svf band;
    };
    void start(const Order& o);
    void strike(Voice& v, float force);
    void tune(Voice& v, float loose);
    float even(int make) const; // how hard to push this one so that it rings as loud as the others
    float R;
    std::array<float, size_t(Stuff::Count)> evened{};
    std::array<Order, 96> queue;
    std::atomic<unsigned> in{0}, out{0};
    std::array<Voice, 28> voices;
    asnd::Noise n{177}, dice{178};
    asnd::Space street;
    asnd::Smooth vol;
    float restL = 0, restR = 0; // what a sound that made room was still saying, dying away
    float held = 0;             // how loud it all is, for keeping it under the ceiling
    int cut = 0;
};
