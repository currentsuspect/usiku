#pragma once
#include "render/gpu.hpp"
#include "render/view.hpp"
#include "sim/car.hpp"
/// Everything that flies off a car: smoke, dust, spray, tyre marks, sparks, exhaust flames, and the drawn strokes that
/// flick round it when it goes well sideways.
struct Pose { // a car as it is drawn: moved on by the part of a step not simulated yet, so it glides
    const Car* car = nullptr;
    V3 p, f, r, u;
    Quat q;
    Pose() = default;
    Pose(const Car& c, float ahead) : car(&c), p(c.pos + c.vel * ahead), q(c.q) {
        q.spin(c.om, ahead);
        f = q.rot({0, 0, -1});
        r = q.rot({1, 0, 0});
        u = q.rot({0, 1, 0});
    }
};
class Effects {
public:
    Effects();
    void update(const World& world, const std::vector<Pose>& cars, const std::vector<V3>& fires, float dt, float time);
    void bang() { flame = 1; } // an exhaust crack from the player's car
    void burst(int kind) { strokeBurst = kind; }
    void lift(); // forget half-drawn tyre marks, after a car has been moved
    void marks(const View& v, std::vector<FxV>& out) const;
    void smoke(const View& v, std::vector<FxV>& out) const;
    void strokes(const View& v, const Pose& player, std::vector<FxV>& out) const;
    struct Spark {
        V3 p, v;
        float age = 9;
    };
    std::vector<Spark> sparks;
    float flame = 0, show = 0; // show: how strongly the drawn strokes are out

private:
    struct Puff {
        V3 p, v;
        float age = 9, life = 1, size = 1, heavy = 0, seed = 0, tint = 1;
    };
    struct Skid {
        V3 a, b, c, d;
        float k0 = 0, k1 = 0;
    };
    struct Track {
        V3 l[4], r[4];
        float k[4] = {}, wait[4] = {};
        bool on[4] = {};
    };
    std::vector<Puff> puffs;
    std::vector<Skid> skids;
    std::vector<Track> tracks;
    std::vector<float> fireWait;
    size_t nextPuff = 0, nextSkid = 0, nextSpark = 0;
    uint32_t seed = 12345;
    float clock = 0, side = 0;
    int strokeBurst = 0;
    float rnd();
    void puff(V3 p, V3 v, float life, float size, float heavy, float tint);
};
