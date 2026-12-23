#pragma once
#include "render/shapes.hpp"
#include "world/world.hpp"
struct Person {
    V3 a, b; // walks between these; standing people only use a
    float face = 0, seed = 0, scale = 1;
    enum Pose : uint8_t { Stands, Walks, Sits } pose = Stands;
};
/// The lit face of a traffic light; which lamp is on comes from the traffic itself.
struct Signal {
    V3 p, facing;
    int junction = 0;
    bool northSouth = false;
};
/// Everything one square of land needs to be drawn, made on a worker thread. Knows nothing about the graphics card.
struct TileMesh {
    Shape main;  // drawn whenever the tile is
    Shape close; // grass, wires and other small things, drawn only near the camera
    std::vector<Lamp> lamps;
    std::vector<Person> people;
    std::vector<V3> fires;
    std::vector<Signal> signals;
};
/// How much is built: Full near the car, Mid to the middle distance, Far for the horizon.
enum class Detail : uint8_t { Full, Mid, Far };
struct Site { // where the pieces of a tile put what they make
    const World& world;
    TileMesh& out;
    Detail detail;
    Builder b{out.main}, small{out.close};
    bool full() const { return detail == Detail::Full; }
};
TileMesh buildTile(const World& world, int tx, int tz, Detail detail);
// The parts of it
void addLand(Site& site, int tx, int tz);
void addRoads(Site& site, int tx, int tz);
void addWater(Site& site, int tx, int tz);
void addBuilding(Site& site, const Thing& t);
void addNature(Site& site, const Thing& t);
void addYard(Site& site, const Thing& t);
void addLandmark(Site& site, const Thing& t);
V3 landColour(const World& world, float x, float z, float height);
