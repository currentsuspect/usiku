#pragma once
#include "sim/car.hpp"

#include <array>
/// What hard driving does to a car. It watches the physics and never touches it; `worn` says how the car then drives.
/// Everything goes from 0, as new, to 1, as bad as it gets, and even then the car still runs.
struct Wear {
    static constexpr int kDents = 10;
    std::array<float, kDents> dent{};       // how far the metal is in, at each of `place`
    std::array<float, 4> tyre{};            // front left, front right, rear left, rear right
    float brakes = 0, engine = 0, rust = 0; // rust: what weather and scrapes have done to the paint
    float bend = 0;                         // the front wheels point off by this much: -1 pulls left .. 1 right
    std::array<int, 2> door{};              // left and right: 0 its own, else the colour of the car it came off
    float heat = 0;                         // of the brakes, gone again after a while
    /// Where a dent sits, in the car's own space: x right, y up from its middle, z backwards.
    static V3 place(int i, const CarSpec& s);
    /// Moves everything on. Returns how fast the car has just run into something, metres a second, or 0.
    float step(const Car& c, float brake, float dt);
    float worst() const; // of the dents
    float dents() const; // all of them together, 0 .. 1
    /// How it looks and feels as a whole, 0 .. 1, and in words.
    float all() const;
    const char* words() const;

private:
    unsigned heard = 0;
    bool known = false, landed = false;
};
/// The same car after what it has been through. `wet`: how wet the road is, which bald tyres mind most.
CarSpec worn(CarSpec s, const Wear& w, float wet);
