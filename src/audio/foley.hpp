#pragma once
#include "aestra_sound/blocks.hpp"

#include <array>
#include <atomic>
/// Everything short that a hand, a foot or a bullet does. Made here, never recorded, and never twice the same.
enum class Sfx : uint8_t {
    StepHard, // on paving
    StepSoft, // on earth and grass
    Swing,
    Punch,
    Kick,
    Grunt,
    Fall,
    Pistol,
    Shotgun,
    Dry, // the click of an empty gun
    Reload,
    Shell, // brass on the road
    Hit,   // a round into a wall
    Zip,   // one going past your ear
    Door,
    Pickup,
    Cash,
    Done, // a job finished
    Failed,
    Move, // the menu
    Accept,
    Splash,
    Thunder,
    Clatter, // plastic and wood across the paving
    Bong,    // something hollow
    Static,  // the radio, near a tape
    Count
};
class Foley {
public:
    explicit Foley(float rate);
    /// From the game: `gap` in metres, `pan` -1 left .. 1 right. Dropped if a great many are waiting already.
    void play(Sfx what, float size = 1, float pan = 0, float gap = 0);
    /// From the audio thread: adds to what is there.
    void render(float* stereo, int frames, float volume);

private:
    struct Order {
        Sfx what{};
        float size = 1, pan = 0, gap = 0;
    };
    struct Voice {
        int type = 0; // 0 silent, else a layer's kind
        float wait = 0, age = 0, amp = 0, hz = 0, to = 0, rise = 0, fall = 0, phase = 0, pan = 0, far = 0;
        asnd::Svf band;
    };
    void start(const Order& o);
    float R;
    std::array<Order, 64> queue;
    std::atomic<unsigned> in{0}, out{0};
    std::array<Voice, 48> voices;
    size_t next = 0;
    asnd::Noise n{77}, dice{78};
    asnd::Space street;
    asnd::Smooth vol;
};
