#pragma once
#include "sim/car.hpp"

#include <vector>
struct Vtx {
    V3 p, n;
    float c[4];
    float u, v;
};
struct Shape {
    std::vector<Vtx> v;
    std::vector<unsigned> i;
};
Shape carBody();
Shape carWheel(const CarSpec& s, bool fast); // fast: the spokes as an eye sees them at speed
/// The land in square chunks, the road with its verges, and everything standing beside it.
struct Chunk {
    unsigned first = 0, count = 0;
    V3 mid;
    float r = 0;
};
void buildLand(const Track& t, Shape& out, std::vector<Chunk>& chunks);
void buildRoad(const Track& t, Shape& out, std::vector<Chunk>& chunks);
struct Lamp {
    V3 p;
    float c[3];
    float size;
    float ground;
}; // a light the picture glows around
void buildProps(const Track& t, Shape& out, std::vector<Chunk>& chunks, std::vector<Lamp>& lamps);
void buildGrass(const Track& t, Shape& out, std::vector<Chunk>& chunks);
