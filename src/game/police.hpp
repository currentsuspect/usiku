#pragma once
#include "game/garage.hpp"
#include "sim/autopilot.hpp"

#include <functional>
#include <memory>
/// The police. They only know what they have seen: a patrol has to have you in sight to care, buildings hide you, and a
/// chase ends when nobody has seen you for long enough. Their cars are as real as yours.
class Police {
public:
    Model against = Model::Kifaru; // what they are after
    enum class State : uint8_t { Quiet, Chase, Search };
    struct Cop {
        Car car;
        Hands hands;
        Autopilot driver;
        Route route;
        bool sees = false, wreck = false;
        float look = 0, plan = 0, stuck = 0, over = 0, gone = 0; // gone: seconds of being no use to anybody
        int beat = 0;                                            // a patrol's next errand
    };
    std::vector<std::unique_ptr<Cop>> cops;
    State state = State::Quiet;
    float heat = 0;   // 0 .. 5
    float hidden = 0; // seconds since anybody saw you
    float caught = 0; // 0 .. 1, how nearly they have you
    float pot = 0;    // reputation you are carrying: yours if you get away
    V3 last, going;   // where they saw you last, and which way you went
    V3 guess() const { return last + going * std::min(4.5f, 2.5f + hidden * .5f); } // where you would be by now
    enum class News : uint8_t {
        None,
        Spotted,
        Hotter,
        Lost,
        Escaped,
        Busted
    } news = News::None;               // the reader clears it
    long won = 0, fine = 0, prize = 0; // from the end of the last chase; the game takes `won` and `fine`
    int stars() const { return int(std::ceil(heat - .001f)); }
    float patience() const { return 9 + 5 * float(stars()); } // how long to stay hidden
    /// Something they would write down, if one of them saw it. `loud`: heard over this many metres, seen or not.
    void crime(V3 at, float much, float loud = 0);
    /// `where`: the player, in the car or out of it.
    void step(const World& world, Car& player, V3 where, bool afoot, int level, float dt);
    void clear();
    static bool clearView(const World& world, V3 from, V3 to);
    /// A bit of road round `near`, `least` to `most` metres away, where a car can appear without anyone at `where`
    /// seeing it happen. One try; `draw` gives numbers from 0 to 1.
    static bool corner(const World& world, V3 near, V3 where, V3 facing, float least, float most,
                       const std::function<float()>& draw, RoadPoint& at, float& half);
    static constexpr size_t kMost = 4;

private:
    float patrolIn = 20, more = 0, think = 0, chased = 0, sinceCrime = 9;
    bool met = false; // one of them has had you in sight since this began
    unsigned seed = 4711;
    float random();
    bool call(const World& world, V3 near, V3 where, V3 facing, float least, float most, int level);
    void drive(const World& world, Cop& c, const Car& player, V3 where, bool afoot, float dt);
    void watch(const World& world, const Car& player, V3 where, bool afoot, float dt);
    void over(News how);
};
