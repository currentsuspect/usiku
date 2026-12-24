#pragma once
#include "sim/car.hpp"

#include <vector>
enum class Ride : uint8_t { Matatu, Boda, Lorry, Saloon, TukTuk };
/// Someone else on the road. They follow lines made of points two metres apart, and always know the next 60 m or more.
struct Mover {
    struct Node {
        V3 p;
        int gate = -1;    // the junction that starts here, if one does
        int release = -1; // the junction that ends here
        int turn = 0;     // -1 on a way off to the left, 1 to the right
    };
    Ride ride = Ride::Saloon;
    int look = 0;
    float half = .9f, longHalf = 2.2f, mass = 1300, cruise = 14;
    std::vector<Node> line;
    float along = 0;              // metres travelled past line[0]
    int road = 0, i = 0, dir = 1; // where the line has been planned up to
    float v = 0, off = 0, offV = 0, yaw = 0, yawV = 0, brake = 0, horn = 0, calm = 0, turn = 0, waited = 0;
    float lean = 0, leanV = 0, dip = 0, dipV = 0; // how the body sits on its springs: + to its right, + nose down
    int blink = 0;                                // which indicators are going: -1 left, 1 right
    V3 pos, vel, fwd{0, 0, -1}, up{0, 1, 0};
};
/// Everyone else. They keep left, stop at red lights, give way, slow down for bends and shops, brake for you, and hoot.
/// Only the ones near the player exist: they are made out of sight and forgotten far behind.
class Traffic {
public:
    std::vector<Mover> all;
    float hit = 0; // how hard the last knock with the player was, fading
    V3 hitAt;
    /// `cars` are the ones with real physics; the first is the player's. `walker` is the player on foot, or null.
    void step(const World& world, std::vector<Car*>& cars, float dt, const V3* walker = nullptr);
    void clear() {
        all.clear();
        holds.clear();
    }
    /// Something big coming the other way pushes a wall of air in front of it: what that does to whoever sits in `car`,
    /// metres a second, in the one step in which they pass each other.
    V3 air(const Car& car, float dt) const;
    bool green(int junction, bool northSouth) const; // what a traffic light shows
    float density = 1, clock = 0;

private:
    struct Hold {
        int axis = -1;
        float until = -1;
    };
    std::vector<Hold> holds;
    unsigned seed = 9173;
    float spawnWait = 0;
    const V3* afoot = nullptr;
    float random();
    void spawn(const World& world, V3 player, V3 ahead);
    bool plan(const World& world, Mover& m);
    float wanted(const World& world, Mover& m, size_t self, const std::vector<Car*>& cars);
    void move(Mover& m, float dt);
    void sit(Mover& m, V3 was, float pull, float dt);
    void meet(Mover& m, Car& c);
};
