#pragma once
#include "sim/car.hpp"

#include <vector>
/// Everyone else on the road. They keep left, slow down in the village, brake for you, and hoot.
struct Mover {
    int kind = 0, look = 0;
    float s = 0, dir = 1, lane = 0, v = 0, cruise = 14, half = .9f, longHalf = 2.4f,
          mass = 1800; // kind: 0 matatu, 1 boda boda, 2 lorry
    float off = 0, offV = 0, yaw = 0, yawV = 0, brake = 0, horn = 0, calm = 0, turn = 0;
    V3 pos, vel, fwd, up;
};
struct Traffic {
    std::vector<Mover> all;
    float hit = 0;
    V3 hitAt;
    void fill(const Track& t, int count, int clear);
    void step(const Track& t, Car& c, float dt);
};
