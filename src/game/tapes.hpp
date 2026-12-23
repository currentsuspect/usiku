#pragma once
#include "game/career.hpp"
#include "world/world.hpp"
/// Radio cassettes somebody left all over the land. The car radio crackles near one, harder the closer you are; the
/// rest is looking. Three to a region.
struct Tape {
    const char *id, *title, *region, *clue;
    float x, z, away; // where, and at least this many metres from the tarmac
    V3 at;
    float turn = 0;
};
class Tapes {
public:
    explicit Tapes(const World& world);
    static constexpr float kRange = 170, kHeard = 130;
    static constexpr long kPay = 300, kRep = 20, kSetPay = 2000, kSetRep = 120, kAllPay = 20000, kAllRep = 800;
    std::vector<Tape> all;
    const Tape* near = nullptr; // the closest one not yet found, while it can be heard
    float signal = 0;           // 0 .. 1 beside it
    const Tape* got = nullptr;  // the last one picked up, `since` seconds ago
    const Tape* told = nullptr; // the last one somebody told you about, `toldAgo` seconds ago
    float since = 99, toldAgo = 99;
    long paid = 0;
    bool fresh = false; // something worth saving has happened; whoever saves clears it
    void step(V3 at, bool afoot, Career& me, float dt);
    void hint(V3 at, Career& me); // somebody grateful points out the nearest one you have not heard of
    int found(const Career& me, const char* region = nullptr) const;
    int count(const char* region = nullptr) const;
    /// Where to draw the circle on the map: it lies somewhere inside.
    static constexpr float kCircle = 60;
    V3 circle(const Tape& t) const;
};
