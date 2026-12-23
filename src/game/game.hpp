#pragma once
#include "game/guide.hpp"
#include "game/places.hpp"
#include "game/race.hpp"
#include "sim/traffic.hpp"
/// A whole evening: the land, the car, everyone on the road, and the race if there is one. No graphics in here.
class Game {
public:
    enum class Mode : uint8_t { Menu, Drive, Race, Over };
    explicit Game(const World& world);
    const World& world;
    Career me;
    Car car;
    Hands hands;
    Traffic traffic;
    std::vector<Place> spots;
    Guide guide;
    std::unique_ptr<Race> race;
    Mode mode = Mode::Menu;
    /// Moves everything on by `dt`; call it often with whatever time has passed.
    void run(const Keys& keys, float dt);
    float leftover() const { return owed; } // time not yet simulated, for drawing the cars where they would be by now
    void drive();                           // out on the open road from here
    bool enter(const Event& e);
    void leave(); // drops the race, back on the open road
    void home();  // parked under the lights, behind the menu
    void putBack();
    void refit();                                // after buying parts
    const Event* nearby() const { return near; } // the race whose start the car is standing at
    bool open(const Event& e) const { return me.level() >= e.level; }
    float slide = 0, slideAge = 9, slideShown = 0; // the slide going on, seconds since it ended, and the points to show
    long won = 0, wonRep = 0;                      // from the race just finished
    int levelBefore = 1;
    bool best = false;
    float gas = 0, brake = 0, time = 0;
    /// 0 just after sunset, 1 deep night, back towards 0 before dawn; one round takes 40 minutes.
    float night() const {
        const float t = std::fmod(time + 200, 2400.f) / 2400;
        return smooth(0, .22f, t) * smooth(1, .82f, t);
    }
    V3 startOf(const Event& e) const;
    std::vector<Car*> cars();
    static constexpr float kStep = 1 / 400.f;

private:
    float owed = 0, trafficOwed = 0, lookWait = 0;
    const Event* near = nullptr;
    std::vector<V3> starts;
    Autopilot after{.push = .45f};
    void step(const Keys& keys);
    void score();
    void close();
};
