#pragma once
#include "aestra_sound/blocks.hpp"

#include <array>
#include <atomic>
/// Where the ears are in the forest, and what it is like there. Written by the game, read by the audio thread.
struct Woods {
    std::atomic<float> deep{0}, dark{1}, rain{0}, wind{.3f}, x{0}, z{0}, rightX{1}, rightZ{0}, noise{0};
}; // noise: 0..1, how much of a racket you are making
/// A mountain forest: leaves high overhead with the wind walking through them, and animals that each have a place of
/// their own. They are heard from there, passed, scared into silence, and take it up again when it is quiet.
class Wild {
public:
    enum class Who : uint8_t {
        Cricket,
        Frog,
        Owl,
        Nightjar,
        Hyrax,
        Robin,
        Tinker,
        Turaco,
        Colobus,
        Branch,
        Drip,
        Count
    };
    explicit Wild(float rate);
    void render(const Woods& w, float* stereo, int frames, float much); // adds to what is there
    int heard(Who k) const { return calls[size_t(k)]; }

private:
    struct Voice {
        Who who{};
        bool on = false;
        float t = 0, lasts = 0, x = 0, z = 0, hz = 0, size = 0, p = 0, p2 = 0, rate = 0;
        uint32_t tune = 0;
        float l = 0, r = 0;
        asnd::Svf throat, throat2, air;
    };
    float R;
    std::array<Voice, 14> all;
    std::array<int, size_t(Who::Count)> calls{};
    std::array<float, size_t(Who::Count)> wait{};
    asnd::Noise n1{11}, n2{12}, n3{13};
    asnd::Smooth deep, fear, wet;
    asnd::Svf leaf[2], bough[2], under[2], rustle[2];
    asnd::Space canopy;
    float gust = .3f, gustTo = .3f, gustWait = 0, lag[2] = {.3f, .3f}, flick[2] = {}, slow = 0;
    void begin(Who k, float ex, float ez);
    float voice(Voice& v, float dt);
};
