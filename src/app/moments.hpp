#pragma once
#include "game/game.hpp"
/// The moments the music should hit: go!, and a chase that has just begun. It says how many seconds are left until
/// then, once for each, and 0 the rest of the time.
class Moments {
public:
    struct Now {
        float count = 0;    // seconds until a race begins, 0 when none is about to
        bool chase = false; // the police are after you
        bool drive = true;  // you are at the wheel
        bool busy = false;  // in a race
    };
    struct Beat {
        float in = 0;
        bool gently = false; // a chase takes the song as it finds it, when that is good enough
    };
    static constexpr float kSirens = 3.2f; // from the first siren until it hits
    static constexpr float kRest = 240;    // at least this long between two chases that get one
    static Now of(const Game& g) {
        const bool grid = g.race && g.race->stage == Race::Stage::Grid,
                   count = g.rivalry.state == Rivalry::State::Count;
        return {grid    ? g.race->countdown
                : count ? g.rivalry.left
                        : 0,
                g.police.state != Police::State::Quiet, !g.foot.out(), g.race != nullptr || g.rivalry.on()};
    }
    Beat step(const Now& n, float dt) {
        rest += dt;
        const bool grid = n.count > was + .5f, sirens = n.chase && !chased;
        was = n.count, chased = n.chase;
        if (grid && n.drive)
            return {n.count, false};
        if (sirens && n.drive && !n.busy && rest > kRest) {
            rest = 0;
            return {kSirens, true};
        }
        return {};
    }

private:
    float was = 0, rest = kRest;
    bool chased = false;
};
