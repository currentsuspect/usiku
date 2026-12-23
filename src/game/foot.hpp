#pragma once
#include "sim/car.hpp"
#include "sim/folk.hpp"
#include "sim/traffic.hpp"
/// What the hands ask for while on foot. Held keys first, then presses, which are used up once.
struct FootKeys {
    bool ahead = false, back = false, left = false, right = false, run = false, guard = false;
    float turn = 0, tilt = 0; // looking about, -1..1 from keys
    float dx = 0, dy = 0;     // and in radians from a mouse
    bool jump = false, strike = false, kick = false, reload = false, use = false;
    int arm = 0; // 1..3 takes out that weapon
};
/// The player outside the car: the door, the eye over the shoulder, who is being aimed at, what is being carried.
class Foot {
public:
    explicit Foot(const World& world) : folk(world), w(world) { folk.me().away = true; }
    Folk folk;
    std::vector<Prop> props;
    enum class Door : uint8_t { In, Leaving, Out, Walking, Opening, Entering };
    Door door = Door::In;
    float swing = 0;          // 0 in the seat .. 1 on your feet
    float leaf = 0, side = 1; // the car's door: how far open 0..1, and on which side, 1 right
    static float angle(float leaf) { return 1.15f * smooth(0, 1, leaf); }
    float yaw = 0, pitch = -.08f;
    int target = -1;
    long cash = 0; // picked up since somebody last looked
    bool taken = false;
    bool out() const { return door != Door::In; }
    bool steady() const { return door == Door::Out; } // on your feet, and yours to move
    bool leave(const Car& car);                       // false: too fast, or no room
    bool enter(const Car& car);                       // false: too far away
    float gap(const Car& car) const;                  // metres to the car
    void stand(V3 at, float face);                    // put down somewhere, out of the car
    void reset();                                     // back in the seat, everyone else gone
    void step(FootKeys& keys, const Car& car, const Traffic& traffic, float dt, const std::vector<Car*>& others = {},
              const std::vector<Mover>* parked = nullptr);
    V3 facing() const { return {-std::sin(yaw), 0, -std::cos(yaw)}; }
    V3 gaze() const { return {-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}; }

private:
    const World& w;
    float reach = 0, hang = 0, idle = 0, walked = 0, flick = 0, rested = 0;
    bool running = false, shift = false; // running: one press starts it, standing still ends it
    V3 from, aim{0, 0, -1};
    V3 seat(const Car& car) const { return car.pos + car.right() * (side * .38f) - car.up() * .5f; }
    void hinge(const Car& car, float dt);
    void tell(News::What what, const Car& car, float size);
    V3 handle(const Car& car) const;
    V3 beside(const Car& car, float s) const;
    bool room(V3 at) const;
    void look(const FootKeys& keys, float dt);
};
