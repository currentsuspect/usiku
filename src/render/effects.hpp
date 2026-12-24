#pragma once
#include "render/gpu.hpp"
#include "render/view.hpp"
#include "sim/car.hpp"
#include "sim/litter.hpp"

#include <array>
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
    void bang() { flame = 1; }                                       // an exhaust crack from the player's car
    void dust(V3 at, V3 dir, int n, float tint, float size = .16f);  // knocked loose by a boot, a body or a bullet
    void breath(V3 at, V3 vel, float tint, float size, float thick); // one wisp out of a pipe
    void chips(V3 at, V3 dir, int n);                                // sparks off something hard
    enum class Star : uint8_t { Hit, Heavy, Block, Parry, Crash };
    void star(V3 at, Star kind, float much = 0) {
        stars[nextStar++ % stars.size()] = {at, kind, 0, much};
    } // the drawn flash of a blow
    void trace(V3 from, V3 to) { traces[nextTrace++ % traces.size()] = {from, to, 0}; }
    void lift(); // forget half-drawn tyre marks, after a car has been moved
    void marks(const View& v, std::vector<FxV>& out) const;
    void smoke(const View& v, std::vector<FxV>& out) const;
    void strokes(const View& v, const Pose& player, std::vector<FxV>& out) const;
    /// Air made visible: dust and leaves the car runs through, drawn as strokes that get longer with speed.
    void air(const View& v, const Pose& me, float much, float light, std::vector<FxV>& out) const;
    /// Rain round the eye, drawn as slanting pen strokes, and the small crowns where it lands.
    void rain(const View& v, const World& w, float much, float wind, V3 moving, float light,
              std::vector<FxV>& out) const;
    struct Spark {
        V3 p, v;
        float age = 9;
    };
    std::vector<Spark> sparks;
    float flame = 0, show = 0; // show: how strongly the drawn strokes are out

private:
    struct Puff {
        V3 p, v;
        float age = 9, life = 1, size = 1, heavy = 0, seed = 0, tint = 1, grow = 1;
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
    struct Flash {
        V3 at;
        Star kind = Star::Hit;
        float age = 9, much = 0; // much: 0..1, of a crash
    };
    struct Trace {
        V3 from, to;
        float age = 9;
    };
    std::array<Flash, 8> stars;
    std::array<Trace, 24> traces;
    size_t nextStar = 0, nextTrace = 0;
    size_t nextPuff = 0, nextSkid = 0, nextSpark = 0;
    uint32_t seed = 12345;
    float clock = 0, side = 0;
    float rnd();
    void puff(V3 p, V3 v, float life, float size, float heavy, float tint);
};
void drawLitter(const Litter& litter, const View& v, float light, std::vector<FxV>& out);
