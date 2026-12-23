#pragma once
#include "game/career.hpp"
#include "game/events.hpp"
#include "sim/autopilot.hpp"

#include <memory>
struct Rival {
    std::string name;
    Car car;
    Hands hands;
    Autopilot driver;
    float hue = 0;
    Model model = Model::Kifaru;
};
/// Somebody's way round the course.
struct Progress {
    int at = 0;      // nearest place on the route
    float done = 0;  // samples covered since the line, counting laps
    float time = 0;  // when they finished, 0 until then
    float lost = 0;  // seconds far away from the route
    float still = 0; // seconds without getting anywhere
    float best = 0;  // the furthest they have been
    float lateral = 0;
};
class Race {
public:
    enum class Stage : uint8_t { Grid, Running, Over };
    Race(const World& world, const Event& event, Car& player,
         Model model = Model::Kifaru); // they bring what you bring
    bool valid() const { return route.p.size() > 60; }
    /// One simulation step for everyone except the player's own car, which the caller has moved already.
    void step(const World& world, Car& player, float dt);
    const Event& event;
    Route route;
    std::vector<std::unique_ptr<Rival>> rivals;
    std::vector<Progress> all; // the player first
    Stage stage = Stage::Grid;
    float countdown = 3.6f, time = 0, target = 0; // target: seconds to beat, or points to reach
    float score = 0, slide = 0, slideIdle = 9;    // slide: the one going on now
    int place() const;                            // the player's, from 1
    int lap() const;
    float whole() const {
        return float(route.p.size()) * float(route.loop ? event.laps : 1) - (route.loop ? 0.f : float(kStartLine + 12));
    }
    float share() const { return std::clamp(all[0].done / whole(), 0.f, 1.f); }
    bool won() const;
    long prize() const;
    long reputation() const;
    /// Where to put a car that asks to be put back.
    void putBack(const World& world, Car& car, int who) const; // 0: the player

private:
    void follow(Progress& p, const Car& c, float dt);
};
