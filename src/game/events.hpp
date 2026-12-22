#pragma once
#include "world/world.hpp"
enum class Kind : uint8_t { Circuit, Sprint, Duel, Drift, Clock };
struct Event {
    const char *id, *name, *tale;
    Kind kind;
    std::vector<std::pair<float, float>>
        stops; // places the race goes through, in order; a circuit returns to the first
    int laps, rivals;
    float push; // how close to the limit the rivals drive
    int level;  // what the player must be to enter
    long prize, rep;
};
const std::vector<Event>& events();
const char* kindName(Kind k);
/// The start line sits this many samples along a route, so the grid fits behind it.
constexpr int kStartLine = 22;
/// The line a race follows, by the shortest roads between its places.
Route raceRoute(const World& w, const Event& e);
/// Seconds a driver daring `push` of the grip needs for a route, from its bends alone.
float pace(const Route& r, float push, int laps);
