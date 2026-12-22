#pragma once
#include "core/vec.hpp"

#include <vector>
// The road is a closed curve cut into even steps; the land around it follows the road and rolls away from it.
struct RoadPoint {
    V3 p, dir, right;
    float curve = 0, bank = 0;
}; // curve: 1/radius, + turns right
struct Ground {
    float height = 0;
    V3 normal{0, 1, 0};
    float grip = 1, lateral = 0, along = 0;
    bool road = true;
};
class Track {
public:
    Track();
    void bake();
    /// `hint` remembers where on the road the caller was, so the search is short. -1 searches everything.
    Ground ground(float x, float z, int& hint) const;
    float land(float x, float z, float roadDist, float roadHeight) const;
    float grid(float x, float z) const; // the baked land, away from the road
    int nearest(float x, float z, int hint, float& lateral, float& frac) const;
    std::vector<RoadPoint> pts;
    static constexpr float kStep = 2, kHalf = 4.6f, kShoulder = 1.4f;
    std::vector<unsigned char> rail; // per step: 1 left, 2 right
    std::vector<float> village;      // per step: 0 open country .. 1 shops both sides
    float length() const { return float(pts.size()) * kStep; }
    const RoadPoint& at(int i) const {
        const int n = int(pts.size());
        return pts[size_t(((i % n) + n) % n)];
    }
    static constexpr float kCell = 5, kMargin = 420;
    int gw = 0, gh = 0;
    std::vector<float> g, gd; // height, and distance to the road
    float minX = 0, maxX = 0, minZ = 0, maxZ = 0;
};
float hills(float x, float z);
constexpr float kRail = 7.6f; // how far from the middle the steel stands
