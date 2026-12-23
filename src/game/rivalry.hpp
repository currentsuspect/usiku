#pragma once
#include "game/career.hpp"
#include "game/places.hpp"
#include "game/race.hpp"
class Police;
/// Somebody with a name, a part of the country that is theirs, and an opinion of you.
struct Driver {
    const char *id, *name, *home, *about;
    float x, z, reach, hue; // where they cruise, and how their car is painted
    int level, parts;       // the name you need before they bother with you; how far their car has been built
    float push;             // how much of the grip they dare to use
    long stake;
    Part gift;            // what they hand over once you have beaten them for good
    const char* hail[3];  // before the first, the second and the third time
    const char* again[3]; // when they won the last one
    const char* ever[3];  // when there is nothing left to prove
    const char *beaten[2], *gloats[3], *respect;
};
const std::vector<Driver>& drivers();
std::string greets(const Driver& d, const Career& me); // what they say to you, after everything there has been
void remember(const Driver& d, Career& me, bool won);
/// The people you keep meeting. One at a time cruises near you on their own ground; pull up beside them and there is
/// a race to somewhere, for money, through whatever traffic and police happen to be about. No line, no grid.
class Rivalry {
public:
    static constexpr int kEnough = 3; // wins until they have nothing left to prove
    static constexpr float kBeside = 17, kLost = 700, kCount = 3;
    enum class State : uint8_t { None, Cruising, Beside, Count, Racing };
    enum class News : uint8_t { None, Seen, Won, Lost, Beaten } news = News::None; // the last thing that happened
    float since = 99;                                                              // and how many seconds ago
    State state = State::None;
    std::unique_ptr<Rival> them;
    const Driver* who = nullptr;
    const Driver* last = nullptr; // who the news is about
    std::string goal;             // what the finish is called
    Route way;
    float left = 0;                   // seconds of the count
    float mine = 1e9f, theirs = 1e9f; // metres still to go
    bool on() const { return state == State::Count || state == State::Racing; }
    /// Somebody beside you who would race you right now. They will not wait while you owe the police an explanation.
    const Driver* asking(const Car& player, bool afoot, bool busy) const;
    bool accept(const World& world, const std::vector<Place>& spots, const Career& me);
    /// `free`: the player is out for a drive and nothing else is going on.
    void step(const World& world, Car& player, bool afoot, bool free, const std::vector<struct Mover>& traffic,
              Career& me, float dt);
    // A friend rather than a rival: comes up from behind on the road you are both on, stays beside you while you talk,
    // and races for nothing but the pleasure of it
    bool friendly = false;
    bool join(const World& world, const Car& player, const Career& me, Spot to, std::string name);
    void dare();              // beside you: the count begins
    void part();              // and goes her own way
    void forfeit(Career& me); // gave up, or was stopped
    void clear();
    bool appear(const World& world, const Car& player, const Career& me); // one try

private:
    float lean = 1, lost = 0; // which side of you, and how long you have been off the road you shared
    float wait = 25, think = 0, gone = 0, stuck = 0, plan = 0, shy = 0, away = 0, gained = 1e9f;
    bool settled = false; // driving along the road, and about to go on doing so
    int at = -1;
    unsigned seed = 90121;
    float random();
    void beside(const Car& player, const std::vector<struct Mover>& traffic, Keys& k, float dt);
    void cruise(const World& world, const Car& player, Keys& k, float dt);
    void finish(Career& me, bool won);
};
