#pragma once
#include "game/career.hpp"
#include "sim/traffic.hpp"
#include "world/world.hpp"
/// Things to do without anybody asking. Lines painted across the road that time you, bends that want to be taken
/// sideways, the great sights of the land, and passing too close to other people. Three stars each, one for a sight;
/// the stars change the car.
struct Dare {
    enum Kind : uint8_t { Fast, Slide, Sight } kind;
    const char *id, *name, *about, *road;
    int from, to;            // road samples; a line is a single one
    std::array<int, 3> need; // km/h or points for each star
    V3 at;                   // filled in: the line, the middle of the bend, or the thing itself
    int way = -1;            // filled in: which road that is
    float reach = 0;         // of a sight: how close is there
};
class Dares {
public:
    explicit Dares(const World& world);
    std::vector<Dare> all;
    static constexpr std::array<long, 3> kPay{400, 900, 2000}, kRep{30, 60, 120};
    static constexpr long kSightPay = 500, kSightRep = 40, kAllPay = 50000;
    static constexpr int kNeon = 6, kWheels = 18, kFire = 34; // stars that change the car
    int stars(const Dare& d, const Career& me) const;
    int stars(const Career& me) const;
    int most() const;
    const Dare* ahead = nullptr; // the one coming up on this road, or being done
    float metres = 0;            // to it
    bool doing = false;
    float points = 0; // of the bend being done
    struct Outcome {
        const Dare* dare = nullptr;
        int score = 0, had = 0, now = 0, total = 0; // stars before and after, and altogether
        bool best = false;
        long paid = 0;
        float since = 99;
    } last;
    bool fresh = false;                  // something worth saving has happened; whoever saves clears it
    int close = 0;                       // cars passed within a hand's width, one after the other
    float closeFor = 0, closeSince = 99; // seconds left for the next one, and since the last
    long closePaid = 0;                  // what the chain that just ended was worth
    float closeEnded = 99;
    static long worth(int chain) { return 20L * std::min(chain, 20) * (std::min(chain, 20) + 1) / 2; }
    void step(const Car& car, bool driving, const std::vector<Mover>& others, float knock, Career& me, float dt);
    void seen(V3 at, Career& me); // on foot or not
    void reset();                 // the car was put somewhere else

private:
    const World& w;
    V3 was;
    bool have = false;
    float done = 0, idle = 0; // of a bend
    void judge(const Dare& d, int score, Career& me);
    void pass(const Car& car, const std::vector<Mover>& others, float knock, Career& me, float dt);
};
