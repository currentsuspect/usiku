#pragma once
#include "core/vec.hpp"
#include "world/stuff.hpp"

#include <cstdint>
#include <string>
#include <vector>
// The whole land: heights, roads, water, and where everything stands. No graphics in here, so tests can drive in it.
// Metres. x grows east, z grows south, the city is at 0,0 and the world reaches about 6 km each way.
struct RoadPoint {
    V3 p, dir, right;
    float curve = 0, bank = 0;
}; // curve: 1/radius, + turns right
enum class Surface : uint8_t { Tarmac, Murram, Grass, Sand, Salt, Paving, Water };
struct Ground {
    float height = 0;
    V3 normal{0, 1, 0};
    float grip = 1, drag = 0, lateral = 1e9f, along = 0, half = 5, water = 0;
    float rough = 0; // how far the small bumps stand up, metres: grows step by step from the road out into the land
    bool road = false;
    Surface surface = Surface::Grass;
};
/// The small bumps themselves, -1..1: too fine to draw, felt through the wheels. The same place is always the same.
float bumps(float x, float z);
enum class RoadKind : uint8_t { Highway, Rural, Avenue, Street, Track };
struct Road {
    std::string name;
    RoadKind kind = RoadKind::Rural;
    float half = 4.6f;
    std::vector<RoadPoint> p;
    std::vector<uint8_t> rail, bridge;
    std::vector<int> poles;  // samples with a wire pole beside them, always on the right
    std::vector<float> town; // rail: 1 left, 2 right. town: 0 open .. 1 shops both sides
    bool loop = false;
    float railGap() const { return half + 3; } // how far from the middle the steel stands
    bool isStreet() const { return kind == RoadKind::Avenue || kind == RoadKind::Street; }
    const RoadPoint& at(int i) const {
        const int n = int(p.size());
        return p[size_t(loop ? ((i % n) + n) % n : std::clamp(i, 0, n - 1))];
    }
};
struct Junction {
    V3 p;
    std::vector<std::pair<int, int>> on;
    float r = 8;
    bool lights = false;
}; // (road, sample) for each road that meets here
enum class ThingKind : uint8_t {
    Duka,
    Block,
    Tower,
    Hotel,
    House,
    Stone,
    Acacia,
    Palm,
    Bush,
    Rock,
    Baobab,
    Pole,
    Lamp,
    Sign,
    Cactus,
    Dhow,
    Billboard,
    Stall,
    Hut,
    Fuel,
    Banana,
    Warehouse,
    Mosque,
    // Behind the street fronts
    Shed,
    Container,
    Laundry,
    Tank,
    Fence,
    Pitch,
    Mango,
    Cedar, // the big trees of the mountain forest
    Fern,
    Landmark // `seed` says which, see landmarks.hpp
};
struct Thing {
    V3 o;
    float face = 0, w = 1, d = 1, h = 1;
    ThingKind kind{};
    unsigned seed = 0;
}; // w, d: half sizes. face: which way its front looks
/// Something a car can hit, seen from above: a box, or a post when `round` (then w is its radius).
struct Solid {
    V3 o, x, z; // middle, and the directions of its width and depth
    float w = 1, d = 1, top = 1e9f;
    bool round = false;
    Stuff stuff = Stuff::Stone;
};
/// The room under Mama Wanjiru's roof, open to the street. `r` is to the right of it as seen from inside looking out.
struct Bay {
    V3 o, x, z; // z out of its front
    bool on = false;
    static constexpr float kLeft = -3.3f, kRight = 10.6f, kBack = -7.65f, kFront = 8.9f, kHigh = 6;
    V3 at(float r, float out) const { return o + x * r + z * out; }
    float right(V3 p) const { return dot(p - o, x); }
    float ahead(V3 p) const { return dot(p - o, z); }
    bool in(V3 p) const {
        const float r = right(p), a = ahead(p);
        return on && r > kLeft && r < kRight && a > kBack && a < kFront && p.y < o.y + kHigh;
    }
};
struct Spot {
    int road = -1, i = -1;
    float lateral = 1e9f;
};
class World {
public:
    World();
    static constexpr float kStep = 2, kCell = 5, kTile = 140, kReach = 6300, kSea = 0;
    Ground ground(float x, float z) const;
    float height(float x, float z) const;
    Bay bay;
    V3 floor(float r, float out) const { // in the bay, on the ground
        const V3 p = bay.at(r, out);
        return {p.x, height(p.x, p.z), p.z};
    }
    void solids(V3 at, float within, std::vector<Solid>& out) const;
    float land(float x, float z) const; // land: the baked ground away from roads
    Spot nearest(float x, float z, float within = 60) const;
    const RoadPoint& at(Spot s) const { return roads[size_t(s.road)].at(s.i); }
    float
    river(float x, float z,
          float& surface) const; // distance to the middle of the nearest water course (1e9 if none), and its level
    float shoreGap(float x, float z) const { // metres to the nearest river, up to 255, from the baked grid
        auto at = [&](float v) { return std::clamp(int((v + kReach) / kCell + .5f), 0, gw - 1); };
        return float(gr[size_t(at(z)) * size_t(gw) + size_t(at(x))]);
    }
    V3 toShore(float x, float z) const { // which way the nearest river is, within sixty metres of it
        return norm(V3{shoreGap(x - 12, z) - shoreGap(x + 12, z), 0, shoreGap(x, z - 12) - shoreGap(x, z + 12)});
    }
    float clear(float x, float z) const;  // metres to the nearest tarmac edge, up to 40
    float forest(float x, float z) const; // 0 open .. 1 under the trees
    V3 biome(float x, float z) const;     // x: city, y: desert, z: highland tea
    std::vector<Road> roads;
    std::vector<Junction> junctions;
    struct Course {
        std::vector<V3> p;
        std::vector<float> w;
    };
    std::vector<Course> rivers;
    int tilesAcross() const { return int(2 * kReach / kTile); }
    int tileOf(float v) const { return std::clamp(int((v + kReach) / kTile), 0, tilesAcross() - 1); }
    const std::vector<Thing>& things(int tx, int tz) const { return tiles[size_t(tz * tilesAcross() + tx)]; }
    const std::vector<std::pair<int, int>>& roadsIn(int tx, int tz) const {
        return tileRoads[size_t(tz * tilesAcross() + tx)];
    }
    /// Shortest drive between two spots, as road samples. Used for races, for traffic and for the line on the map.
    std::vector<Spot> path(Spot from, Spot to) const;
    /// The next junction met on a road going up (dir 1) or down (-1) from a sample. Returns -1 when there is none.
    int junctionAhead(int road, int i, int dir, int& at) const;
    /// (sample, junction) for every junction along a road, in order.
    const std::vector<std::pair<int, int>>& junctionsOn(int road) const { return meets[size_t(road)]; }
    int roadNamed(const std::string& n) const;
    int gw = 0;
    std::vector<float> g;
    std::vector<unsigned char> gd, gr; // distance to tarmac in quarter metres, distance to water in metres
    const char* placeName(float x, float z) const;

private:
    std::vector<std::vector<Thing>> tiles;
    std::vector<std::vector<std::pair<int, int>>> tileRoads;
    struct Ref {
        int road, i;
    };
    std::vector<std::vector<Ref>> hash;
    int hw = 0;
    static constexpr float kHash = 26;
    void addRoad(std::string name, RoadKind k, std::vector<V3> ctl, bool loop = false, bool keepHeight = false,
                 int smoothing = 26);
    void findJunctions();
    void settleRivers();
    void settleHeights();
    void easeHeights();
    void frameRoads();
    void indexRoads();
    void bake();
    void scatter();
    std::vector<std::vector<std::pair<int, int>>> meets; // per road: (sample, junction), in order
    struct On;
    float probe(float x, float z, Ground* out) const;
    const std::vector<Ref>& cell(float x, float z) const;
    std::vector<unsigned char> fixed;
    friend struct Scatter;
};
float baseLand(float x, float z);
float vnoise(float x, float z);
float hash2(int x, int z);
/// A drive from one place to another as one smooth line, for rivals, tests and the guide on the map.
class Route {
public:
    std::vector<RoadPoint> p;
    std::vector<float> half;
    bool loop = false;
    Route() = default;
    Route(const World& w, const std::vector<Spot>& s, bool closed);
    void shape(const std::vector<float>& round);
    const RoadPoint& at(int i) const {
        const int n = int(p.size());
        return p[size_t(loop ? ((i % n) + n) % n : std::clamp(i, 0, n - 1))];
    }
    float width(int i) const {
        const int n = int(p.size());
        return half[size_t(loop ? ((i % n) + n) % n : std::clamp(i, 0, n - 1))];
    }
    int nearest(V3 q, int hint, float* lateral = nullptr) const;
    float length() const { return float(p.size()) * World::kStep; }
};
