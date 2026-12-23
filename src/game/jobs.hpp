#pragma once
#include "game/career.hpp"
#include "game/foot.hpp"
#include "game/guide.hpp"
#include "game/places.hpp"
/// Work that people give you: go there, carry this, get it back from them. All of it is a table, see jobs.cpp.
struct Task {
    enum What : uint8_t { Fetch, Beat, Bring } what;
    const char *place, *say; // where, and one line that says what to do
    int fists = 0, pistols = 0, shotguns = 0;
    float skill = .3f;
};
struct Job {
    const char *id, *title, *who, *from;
    int look, level;   // how the giver looks; the level it opens at
    const char* after; // the job that comes before it, or null
    const char *brief, *thanks, *cargo;
    float pace; // km/h it takes to arrive in time, 0 when nobody is counting
    bool fragile;
    long pay, rep;
    Arm gift; // what they also hand you
    std::vector<Task> tasks;
};
const std::vector<Job>& jobs();
/// The job in hand, from the first word to the last coin.
class Work {
public:
    Work(const World& world, const std::vector<Place>& places) : w(world), spots(places) {}
    const Job* now = nullptr;   // being done
    const Job* offer = nullptr; // being talked about
    size_t step = 0;
    float left = 0, whole = 1; // seconds, and how much of the cargo is not broken
    bool loaded = false;       // the cargo is with you
    enum class End : uint8_t { None, Done, Late, Broken, Beaten, Dropped } end = End::None;
    const Job* last = nullptr; // the one that ended
    float since = 9;           // seconds ago
    long paid = 0;
    bool open(const Job& j, const Career& me) const;
    const Place* place(const char* id) const;
    const Place* goal() const { return now ? place(now->tasks[step].place) : nullptr; }
    const Task* task() const { return now ? &now->tasks[step] : nullptr; }
    V3 crate() const { return pile; } // where the thing to fetch stands
    V3 stands(const Job& j) const;    // where its giver waits
    V3 keeper; // where Mama Wanjiru is: at the mouth of her garage when she wants something, or at her bench
    const Job* giver(const Foot& foot, const Career& me) const; // whoever here has work
    void take(Guide& guide, V3 at, V3 facing);
    void drop(End why, Foot& foot, Guide& guide);
    /// The one word F would do right now, or null.
    const char* prompt(const Foot& foot, const Car& car, const Career& me) const;
    /// F was pressed. Returns false when it meant nothing here.
    bool use(Foot& foot, const Car& car, Career& me, Guide& guide);
    void run(Foot& foot, const Car& car, Career& me, Guide& guide, float dt);

private:
    const World& w;
    const std::vector<Place>& spots;
    V3 pile;
    bool set = false; // the people and things of this step are out there
    float crash = 0;
    void next(Foot& foot, Guide& guide, V3 at, V3 facing);
    void stage(Foot& foot);
    V3 clear(V3 near, float from, float to, int n) const;
};
