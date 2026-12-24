#pragma once
#include "game/dares.hpp"
#include "game/guide.hpp"
#include "game/jobs.hpp"
#include "game/night.hpp"
#include "game/places.hpp"
#include "game/police.hpp"
#include "game/race.hpp"
#include "game/rivalry.hpp"
#include "game/tapes.hpp"
#include "sim/loose.hpp"
#include "sim/traffic.hpp"
#include "world/weather.hpp"

#include <optional>
/// A whole evening: the land, the car, everyone on the road, and the race if there is one. No graphics in here.
class Game {
public:
    enum class Mode : uint8_t { Menu, Drive, Race };
    /// How the last race ended. You drive on; this is only said.
    struct Finish {
        const Event* event = nullptr;
        int place = 1, of = 1, level = 0; // level: the new one, when it went up
        bool won = false, home = false, best = false;
        float time = 0;
        long money = 0, rep = 0;
        float since = 99;   // seconds
        bool fresh = false; // whoever makes the noise and the save clears it
    } finish;
    explicit Game(const World& world);
    const World& world;
    Career me;
    Car car;
    Hands hands;
    Traffic traffic;
    Loose loose;
    Weather sky;
    std::vector<Place> spots;
    Guide guide;
    std::unique_ptr<Race> race, past; // past: the one just run, while the others are still about
    Foot foot;
    Work work;
    Talk talk;
    Night first;
    std::optional<Career> kept;         // your own life, put aside while the first night is told again
    void firstNight(bool tape = false); // night.cpp
    bool load(); // the tape goes into the player; false when there is none to put in, or you are not there
    /// What belongs in the save: never what happens in a night that is only being told.
    Career lasting() const;
    /// Somebody is talking, or there is only something to look at: the hands have nothing to do.
    bool held() const {
        return (talk.on() && !talk.chat.rolling) || first.watching() || first.seized() ||
               first.beat == Night::Beat::Page;
    }
    /// In the middle of something: until it is done there are no other races, no dares, no tapes and nowhere else to
    /// go.
    bool busy() const { return race || work.now || rivalry.on() || first.on(); }
    Police police;
    Tapes tapes;
    Dares dares;
    Rivalry rivalry;
    Mode mode = Mode::Menu;
    /// Moves everything on by `dt`; call it often with whatever time has passed.
    void run(const Keys& keys, float dt) {
        FootKeys none;
        run(keys, none, dt);
    }
    void run(const Keys& keys, FootKeys& walk, float dt); // presses in `walk` are taken out as they are used
    float leftover() const { return owed; } // time not yet simulated, for drawing the cars where they would be by now
    float leftoverAfoot() const { return owed + trafficOwed; } // people move in longer steps
    void drive();                                              // out on the open road from here
    bool enter(const Event& e);
    void leave();             // drops the race, back on the open road
    void home();              // parked under the lights, behind the menu
    void wake(unsigned seed); // somewhere, in the middle of something: opening.cpp
    bool asleep = false;      // the car is keeping to the road by itself, until the first key
    const Event* again() const {
        return mode == Mode::Drive && !busy() && finish.since < 12 && !foot.out() ? finish.event : nullptr;
    }
    void putBack();
    void refit();            // after buying parts or mending
    void take(size_t which); // another of your cars, standing where this one stood
    /// Pays for a repair and has it done. False when the money is not there.
    bool repair(const Repair& r);
    int night() const { return 1 + int(sky.time / Weather::kRound); }
    const Event* nearby() const { return near; }                        // the race whose start the car is standing at
    V3 at() const { return foot.out() ? foot.folk.me().pos : car.pos; } // where the player is, in or out of the car
    V3 facing() const { return foot.out() ? foot.facing() : car.fwd(); }
    const char* prompt() const { return !foot.out() ? nullptr : withHer() ? "Talk" : work.prompt(foot, car, me); }
    /// A car of yours that stands in the garage while you drive another. Those that need work are up on the lift.
    struct Kept {
        size_t which;
        bool lift;
    };
    std::vector<Kept> inside() const;
    static constexpr float kLane = 4.4f; // the free place in the bay, from its middle line
    bool yard = false;                   // she is looking at your cars; whoever draws opens that page and clears it
    const Driver* challenger() const;    // somebody beside you who wants to race
    bool challenge();                    // yes to them
    const Place* doorstep() const;       // your own garage, when you have stopped in it with nothing else to do
    const Job* lead = nullptr;           // somebody who could use you, said once the last thing is over
    float leadSince = 99;                // seconds ago
    void accept(bool yes);               // the answer to an offered job
    bool use();                          // the F key: in, out, talk, lift, hand over
    float down = 0;                      // seconds since the player was knocked out, 0 while standing
    bool woke = false;                   // just came to at the clinic; whoever draws clears it
    long lost = 0;                       // what that cost
    bool nicked = false;                 // just let go by the police, with `lost` paid; whoever draws clears it
    bool open(const Event& e) const { return me.level() >= e.level; }
    float slide = 0, slideAge = 9, slideShown = 0; // the slide going on, seconds since it ended, and the points to show
    float gas = 0, brake = 0, time = 0;
    V3 startOf(const Event& e) const;
    std::vector<Car*> cars();
    static constexpr float kStep = 1 / 400.f;

private:
    float owed = 0, trafficOwed = 0, lookWait = 0, wasHit = 0;
    size_t heard = 0; // how much of what happened on foot the police have been told
    const Event* near = nullptr;
    std::vector<V3> starts;
    Autopilot idler;
    Route way;
    float cruise = 20;
    bool roll(float which, float where, bool other, float pace);
    Keys drift();
    void step(const Keys& keys, FootKeys& walk);
    void afoot(FootKeys& walk, float dt);
    void pockets(bool save);
    void law();
    void score();
    void close();
    void tonight(float dt);  // night.cpp
    void keeper();           // home.cpp: where Mama Wanjiru stands
    void opened();           // the first night is over, one way or another
    void homeward(float dt); // night.cpp: from the end of the tape to the end of the night
    bool withHer() const;    // near enough to talk, about nothing in particular
    void company(float dt);
    void point();                      // to whoever has work you have not done
    CarSpec asBuilt;                   // the car outside before wear
    float crashed = 99, crashedAt = 0; // seconds since the last crash in the book, and how fast that was
    void wear(float dt);
    void write(Line::What what, std::string about, long much = 0);
    std::string here() const { return world.placeName(at().x, at().z); }
};
