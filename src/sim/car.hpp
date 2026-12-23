#pragma once
#include "world/world.hpp"
// The car, as a real one: four sprung wheels, tyres that build grip as they slip, an engine with weight, a clutch,
// a gearbox and a limited-slip differential. Nothing in here fakes a drift; the keyboard help is all in `Hands`.
struct Controls {
    float throttle = 0, brake = 0, steer = 0, handbrake = 0;
    float aid = 0; // turning moment asked of the stability system, newton metres, + right
    int gear = 1;
    bool clutch = false;
}; // steer: wheel angle in radians, + right

struct CarSpec { // Working name "Kifaru": rear drive, straight six, one turbo.
    float mass = 1340, ix = 1750, iy = 1950, iz = 520;
    float front = 1.24f, rear = 1.36f, track = 0.77f, hub = 0.19f; // from the centre of mass, metres
    float radius = 0.33f, wheelI = 1.25f, rest = 0.463f, travel = 0.225f;
    float kF = 27000, kR = 25000, cF = 2900, cR = 2750, barF = 10800, barR = 6400; // soft enough to lean on
    float muF = 1.42f, muR = 1.40f, peakAngle = 0.125f, peakSlip = 0.105f, slideGrip = 0.90f;
    float aid = 12000; // the most the stability system can turn the car with, as uneven braking does in a real one
    float idle = 900, redline = 7300, engineI = 0.17f, torque = 470;
    // Close enough together that there is always another change coming: at 62, 94, 126, 161 and 196 km/h
    float gears[7] = {-3.1f, 0, 3.25f, 2.20f, 1.63f, 1.28f, 1.05f};
    float top = 0.87f, final = 4.1f;
    float brake = 5700, brakeFront = 0.72f, hand = 3600, lsdPre = 60, lsd = 0.55f;
    float drag = 0.42f, lift = 0.30f;
    V3 door{-.60f, .66f, 1.13f};         // its hinge and its back edge, behind the middle; its top, above the road
    float wide = .92f, longHalf = 2.12f; // half its size, for whatever it runs into
    bool bench = false; // for tests: an endless level sheet of dry tarmac under it instead of the world
    float hold[4] = {1, 1, 1, 1}, pull = 0; // what wear leaves of each tyre, and how far off true the front points
};
struct Wheel {
    float spin = 0, turn = 0, comp = 0, load = 0, lagX = 0, lagY = 0, slip = 0, slipX = 0,
          slipY = 0; // slip: 1 = the peak of grip
    V3 contact;
    float ground = 1, drag = .012f; // what the tyre has: dust and mud come on, and wear off, over some metres
    bool touching = false, road = true;
    Surface surface = Surface::Tarmac;
};
struct Car {
    CarSpec s;
    V3 pos, vel, om;
    Quat q;
    Wheel w[4]; // front left, front right, rear left, rear right
    float rpm = 900, boost = 0, load = 0, steer = 0, clutchHold = 0, wound = 0, limiter = 0;
    int gear = 1;
    float shifting = 0;
    Spot here;                  // the nearest bit of road
    float rainGrip = 1;         // what rain leaves of a hard road's grip
    float rough = 0;            // how lively the ground is under it, 0 smooth .. 1 open country
    float water = 0, crash = 0; // crash: how hard the last knock was, 0..1, fading
    V3 crashAt;
    struct Blow {                  // the last clear knock, for the ear; `count` goes up with each
        float hard = 0, speed = 0; // speed: metres a second, straight into it
        Stuff on = Stuff::Stone;
        V3 at;
        unsigned count = 0;
    } blow;
    void struck(float speed, Stuff on, V3 at);
    float scrape = 0;
    V3 scrapeAt;
    void place(const World& world, V3 at, V3 dir);
    void step(const World& world, const Controls& c, float dt);
    V3 fwd() const { return q.rot({0, 0, -1}); }
    V3 right() const { return q.rot({1, 0, 0}); }
    V3 up() const { return q.rot({0, 1, 0}); }
    void knock(V3 arm, V3 n, float depth, float bounce, Stuff on);
    float speed() const { return len(vel); }
    float ahead() const { return dot(vel, fwd()); }
    /// Angle between where the car points and where it goes, + when the nose is left of its path.
    float drift() const {
        const float a = ahead();
        return speed() < 3 ? 0 : std::atan2(dot(vel, right()), std::fabs(a));
    }
    float ratio(int g) const { return (g == 6 ? s.top : s.gears[g + 1]) * s.final; }

private:
    float ringing = 0; // a new knock must stand out from the last
    std::vector<Solid> near;
    V3 nearAt{1e9f, 0, 0};
    void rails(const World& world, V3& force, V3& torque);
    void walls(const World& world);
};
void collide(Car& a, Car& b);
struct Keys {
    bool gas = false, brake = false, left = false, right = false, hand = false, up = false, down = false;
};
/// Turns on/off keys into the hands and feet of a decent driver.
struct Hands {
    float steer = 0, wheel = 0, arms = 0, held = 0, lazy = 0, gas = 0, brk = 0, hand = 0, aid = 0;
    bool automatic = true;
    int gear = 1;
    float wait = 0;
    bool wasUp = false, wasDown = false;
    Controls operator()(const Keys& k, const Car& c, float dt);
    void reset() { *this = Hands{.automatic = automatic}; }
};
