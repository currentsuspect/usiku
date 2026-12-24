#pragma once
#include "world/world.hpp"

#include <array>
#include <vector>
/// What lies about on a dry road and gets up when a car goes over it: leaves, and in town a scrap of paper. They are
/// sucked along behind, tumble, flutter down and lie there a while.
class Litter {
public:
    struct Scrap {
        V3 p, v, colour, aside;
        float turn = 0, spin = 0, size = 0, age = 99, down = 0; // down: how long it has been lying there
    };
    static constexpr float kLies = 5;
    struct Passing { // something that drives by: its middle, which way it points, and how long it is to its tail
        V3 p, way, across, vel;
        float tail = 1.9f, much = 1;
    };
    /// `dry`: 0..1, how loosely it lies.
    void step(const World& w, const std::vector<Passing>& by, float dry, float dt);
    int up() const; // how many are in the air
    std::array<Scrap, 110> all;

private:
    unsigned count = 0, next = 0;
};
