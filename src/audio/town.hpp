#pragma once
#include "aestra_sound/blocks.hpp"

#include <array>
#include <atomic>
/// Where the ears are in town, and what it is like there. Written by the game, read by the audio thread.
struct Streets {
    std::atomic<float> busy{0}, dark{0}, rain{0}, x{0}, z{0}, rightX{1}, rightZ{0};
};
/// A town going about its day: a murmur of people, and things that happen somewhere near, each in its own place, so
/// that you drive or walk past them.
class Town {
public:
    enum class What : uint8_t { Horn, Hammer, Boda, Crow, Dog, Shutter, Count };
    explicit Town(float rate);
    void render(const Streets& s, float* stereo, int frames, float much); // adds to what is there
    int heard(What k) const { return times[size_t(k)]; }

private:
    struct Voice {
        What what{};
        bool on = false;
        float t = 0, lasts = 0, x = 0, z = 0, dx = 0, dz = 0, hz = 0, size = 0, p = 0, p2 = 0, beat = 0;
        float l = 0, r = 0;
        asnd::Svf body, air;
    };
    float R;
    std::array<Voice, 8> all;
    std::array<int, size_t(What::Count)> times{};
    std::array<float, size_t(What::Count)> wait{};
    asnd::Noise n1{21}, n2{22}, n3{23};
    asnd::Smooth busy;
    struct Talker { // one of many: a voice nobody can make out
        float pitch = 120, p = 0, open = 0, to = 0, wait = 0, pan = 0;
        asnd::Svf low, high;
    };
    std::array<Talker, 6> crowd;
    asnd::Svf hum[2], tin[2], sheet[2]; // rain on corrugated roofs, near and further along
    float drop[2] = {};
    asnd::Smooth pour;
    asnd::Space walls;
    void begin(What k, float ex, float ez);
    float voice(Voice& v, float dt);
};
