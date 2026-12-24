#pragma once
#include "game/garage.hpp"
#include "render/canvas.hpp"
#include "render/crowd.hpp"
#include "render/effects.hpp"
#include "render/stopwatch.hpp"
#include "render/tiles.hpp"
#include "sim/traffic.hpp"
#include "world/weather.hpp"

#include <memory>
/// How much the graphics card is asked to do. See `quality()`.
struct Quality {
    Tiles::Reach reach;
};
Quality quality(int level); // 0 light, 1 balanced, 2 rich: how far off things are still drawn in full
struct Beacon {             // a light the game puts in the world: race gates, rivals' markers
    V3 p, colour;
    float size = 3;
    float tall = 0; // the place to go: a ring on the ground and a column of light this strong over it, 0 for neither
};
struct Fittings { // where a car's lights and exhaust are: across, up from its middle, and out towards that end
    V3 head, tail, pipe;
    int pipes;
};
const Fittings& fittings(Model m);
constexpr float kPolice = -99;
/// One moment of the game, ready to be drawn.
struct Moment {
    View view;
    float time = 0;
    const Weather* sky = nullptr;
    std::vector<Pose> cars;          // the player first
    std::vector<float> hues, brakes; // a hue of kPolice is their paint, not a colour
    struct Look {                    // which car it is, and what it has been through
        Model model = Model::Kifaru;
        const Wear* wear = nullptr;
    };
    std::vector<Look> looks; // of `cars`; whoever has none is a Kifaru without a scratch
    Look look(size_t n) const { return n < looks.size() ? looks[n] : Look{}; }
    struct Parked { // a car nobody is in, standing in the garage
        Pose at;
        float hue;
        Look look;
    };
    std::vector<Parked> parked;
    struct Hung { // a door of one of yours, on the wall
        Model model;
        float hue;
        V3 at, out; // the middle of it, and away from the wall
    };
    std::vector<Hung> hung;
    std::vector<Mover> visitors;  // somebody else's, in for repair
    float leaf = 0, leafSide = 1; // the door of the first car, how far open and on which side
    size_t police = 0;            // the last this many cars are theirs
    bool alight = false;          // with the blue lights going
    const Traffic* traffic = nullptr;
    const Loose* loose = nullptr;
    std::vector<Beacon> beacons;
    struct Paint { // a patch of paint lying on the ground
        V3 at[4];
        float c[4];
    };
    std::vector<Paint> paint;
    struct Arch { // two poles, and a string of lights from one to the other
        V3 a, b, colour;
    };
    std::vector<Arch> arches;
    V3 rim;            // the light in the player's wheels
    bool blue = false; // and what comes out of the exhaust
    bool hideOwnCar = false;
    const Bay* dark = nullptr;          // the lamps in there are off
    bool lit = true;                    // the lights of the player's car
    float rock = 0, lift = 0;           // the player's car on its engine: radians and metres
    float rush = 0;                     // 0..1, how fast it should feel
    const Folk* folk = nullptr;         // whoever is on foot, the player first
    float ahead = 0, dt = 0, swing = 0; // swing: 0 in the car .. 1 out of it
    std::vector<Prop> props;
    struct Waiting { // somebody standing at a door, with work or waiting for it
        V3 at;
        float face;
        int look;
        const Body* host = nullptr; // when they are talking to you: what they do about it
    };
    std::vector<Waiting> waiting;
    V3 middle;                 // where the player is
    std::vector<Lamp> flashes; // light that is gone again in a moment
    Alarm alarm;
};
/// The big textures, painted in code. Slow enough to be made on another thread while the logo is up.
struct Pictures {
    std::vector<unsigned char> livery, fronts, noise;
};
Pictures paintPictures(const char* fontFile);
class Scene {
public:
    Scene(const World& world, const Pictures& pictures, const Quality& quality);
    void draw(const Moment& now, int width, int height);
    Tiles tiles;
    Effects effects;
    Litter litter;
    Figures figures;
    Dodge dodge; // passers-by who have had to jump
    Canvas canvas;
    int triangles = 0;
    void strings(const Moment& now); // the arches
    Stopwatch watch{getenv("PARTS") != nullptr};

private:
    const World& w;
    Prog sky, land, depth, car, plain, finch, carDepth, fx;
    Mesh body[kModels], wheels[kModels][2], ride[5][4], alive;
    GLuint lampTex = 0;
    V3 lampsAt;
    std::vector<V3> lampSheet;
    void lampMap(const Moment& now, const std::vector<Lamp>& more, float much, float t);
    GLuint noise = 0, art = 0, walls = 0, nothing = 0;
    Stream<FxV> stream;
    Shape living;
    std::vector<Lamp> flames;
    float last = 0, wet = 0, city = 0, lampsOn = 1; // lampsOn: how much lamps matter beside the daylight
    V3 lastEye;
    void textures(const Pictures& p);
    void drawCars(const Moment& now);
    struct Shown {
        const Pose& at;
        Moment::Look look;
        float hue, brake;
        bool mine; // the one you drive: its door opens and its wheels are lit
    };
    void drawCar(const Moment& now, const Shown& s);
    void drawDoor(const Moment::Hung& door);
    Prog& paint(Model m) { return m == Model::Kifaru ? car : m == Model::Nyuki ? plain : finch; }
    void drawTraffic(const std::vector<Mover>& some, const Moment& now);
    void lightBars(const Moment& now);
    void lightsInTheAir(const Moment& now);
    void glow(const View& v, V3 p, float size, V3 colour, float heart);
    void streak(const View& v, V3 p, float ground, float width, V3 colour);
};
