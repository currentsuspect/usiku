#pragma once
#include "core/vec.hpp"

#include <cstdint>
#include <vector>
/// The one thing each named place is known by, big enough to steer by from far away.
enum class Mark : uint8_t { Tower, Factory, Salt, Light, Engine, Gate, Deck, Boma, Windpump, Garage };
struct Footing {
    float x, z, w, d;
    bool round = false;
    float h = 0; // how high, 0 for as high as the whole thing
}; // something solid, in the landmark's own directions: x to its right, z out of its front
struct Landmark {
    Mark mark;
    float x, z;          // about where it belongs; the nearest free ground is found for it
    float w, d, h, away; // half sizes, height, and the least distance from the tarmac
    std::vector<Footing> solid;
};
inline const std::vector<Landmark>& landmarks() {
    static const std::vector<Landmark> all = {
        {Mark::Tower, 390, -330, 13, 13, 172, 3, {{0, 0, 13, 13}}},
        {Mark::Factory, 690, -3640, 25, 10, 27, 7, {{-4, 0, 20, 8}, {21, 2, 1.7f, 1.7f, true}}},
        {Mark::Salt, -4950, 1560, 23, 11, 9, 6, {{-14, 0, 6, 6, true}, {-1, 2, 6.5f, 6.5f, true}, {15, 0, 6, 4}}},
        {Mark::Light, 4030, 900, 4.5f, 4.5f, 27, 6, {{0, 0, 4, 4, true}}},
        {Mark::Engine, -60, 520, 24, 3, 4.4f, 5, {{-14, 0, 8, 1.6f}, {2, 0, 6, 1.5f}, {15.5f, 0, 6, 1.5f}}},
        {Mark::Gate, -2560, -3800, 9, 2, 9, 0, {}},
        {Mark::Deck, -2060, 118, 7, 5, 5, 4, {{-5.6f, -3.8f, .2f, .2f, true}, {5.6f, -3.8f, .2f, .2f, true}}},
        {Mark::Boma,
         700,
         3400,
         19,
         19,
         4,
         8,
         {{-9, -9, 2.6f, 2.6f, true}, {0, -12, 2.6f, 2.6f, true}, {9, -9, 2.6f, 2.6f, true}}},
        {Mark::Windpump, -4240, 1500, 12, 7, 14, 6, {{-7, 0, 1.4f, 1.4f}, {0, -2, 1.8f, 1.8f, true}, {8, 0, 3.4f, 3}}},
        // Mama Wanjiru's: the office is solid, the bay beside it is a room you can drive into
        {Mark::Garage,
         10,
         60,
         12.4f,
         9.4f,
         9,
         1.2f,
         {{-7.2f, 0, 3.9f, 8},
          {10.85f, 0, .25f, 8},
          {3.8f, -7.85f, 7, .2f},
          {-.1f, -3.2f, 1.2f, 1.9f, false, 3.3f}, // the lift
          {7.8f, -1.1f, .95f, 2.7f, false, .8f},  // the pit, and whatever stands over it
          {6.15f, -7.2f, 3.8f, .4f, false, .95f}, // the bench
          {10.0f, .4f, .6f, 1.8f, false, 1}}},
    };
    return all;
}
