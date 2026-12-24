#pragma once
#include "aestra_sound/blocks.hpp"

#include <array>
#include <atomic>
/// What the open country is like where the ears are. Written by the game, read by the audio thread.
struct Country {
    std::atomic<float> water{0}, waterX{0}, waterZ{0}; // how close a river is, 1 on its bank, and which way
    std::atomic<float> bare{0};                        // desert
    std::atomic<float> grass{0};                       // farms and grazing, where somebody keeps cows
    std::atomic<float> homes{0};                       // where somebody keeps chickens
    std::atomic<float> dawn{0}, day{0}, rain{0}, wind{.3f}, x{0}, z{0}, rightX{1}, rightZ{0};
    void hush() { water = bare = grass = homes = 0; }
};
/// Out of town and out of the trees: a river over its stones, wind with nothing in its way, cows with bells on, birds
/// that all talk at once when the sun comes up, and the cock that thinks he did it.
class Land {
public:
    enum class What : uint8_t { Cock, Bell, Weaver, Count };
    explicit Land(float rate);
    void render(const Country& c, float* stereo, int frames, float much); // adds to what is there
    int heard(What k) const { return times[size_t(k)]; }

private:
    struct Voice {
        What what{};
        bool on = false;
        float t = 0, lasts = 0, x = 0, z = 0, hz = 0, size = 0, p = 0, p2 = 0, next = 0, hit = 9, to = 0;
        float l = 0, r = 0;
        asnd::Svf throat, throat2, air;
    };
    struct Bubble { // air that got under, on its way up again
        float t = 9, hz = 500, p = 0, size = 0, pan = 0;
    };
    float R;
    std::array<Voice, 8> all;
    std::array<Bubble, 7> bubble;
    std::array<int, size_t(What::Count)> times{};
    std::array<float, size_t(What::Count)> wait{};
    asnd::Noise n1{31}, n2{32}, n3{33};
    asnd::Smooth water, bare, side;
    asnd::Svf run[2], fall[2], howl[2], sand[2];
    asnd::Space valley;
    float gust = .3f, gustTo = .3f, gustWait = 0, lag = .3f, lap = 0;
    void begin(What k, float ex, float ez);
    float voice(Voice& v, float dt);
};
