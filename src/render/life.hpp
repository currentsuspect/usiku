#pragma once
#include "render/shapes.hpp"
#include "sim/traffic.hpp"
/// Shapes for the traffic, and the small moving things rebuilt each frame near the camera: people, birds, fireflies.
Shape vehicle(int kind, int look);
struct Person {
    V3 o;
    float face = 0, seed = 0, scale = 1;
    int kind = 0;
    float walk = 0;
    V3 a, b;
}; // kind: 0 stands, 1 walks a to b, 2 sits
struct Life {
    std::vector<Person> people;
    std::vector<V3> fires;
    void fill(const Track& t);
    void draw(const Track& t, V3 eye, V3 car, float slide, float time, Shape& out) const;
};
