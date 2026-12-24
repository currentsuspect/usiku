#pragma once
#include "game/garage.hpp"

#include <map>
/// What the player owns and has done. Saved as plain text, so a broken save can be read and mended by hand.
struct PartInfo {
    const char *key, *name, *does;
    int base; // price of the first step, in shillings
};
const PartInfo& info(Part p);
struct Result {
    int place = 0; // best finish, 0: never finished
    float time = 0;
    int score = 0;
};
class Career {
public:
    long money = 15000;
    long rep = 0;
    std::vector<Owned> cars{aunts()}; // the first is always there, however bad things get
    size_t driving = 0;               // which of them is outside
    Owned& mine() { return cars[driving]; }
    const Owned& mine() const { return cars[driving]; }
    bool owns(Model m) const;
    int neon = 0;          // the light under the car: 0 none, else one of kGlows
    float km = 0, sky = 0; // sky: the time of day it was, see Weather
    std::map<std::string, Result> results;
    std::map<std::string, int> jobs;   // how often each was done
    std::map<std::string, int> tapes;  // 1: heard of, 2: found
    std::map<std::string, int> dares;  // the best speed or points at each
    std::map<std::string, int> said;   // what you told people, and what you were told
    std::map<std::string, int> rivals; // how often each was beaten
    int pistol = 0, shotgun = 0;       // rounds owned; a weapon with none left stays at home
    // Settings live here too: one file to keep
    int quality = 1, volume = 8;
    bool automatic = true, fullscreen = true;
    int radio = 7;       // the knob on the radio, 0..10
    std::string station; // what it was tuned to: "off", or whatever the station calls itself

    int level() const; // from reputation, starting at 1
    static long repFor(int level);
    long price(Part p) const; // of the next step, 0 when there is none
    bool buy(Part p);
    CarSpec spec() const; // the one outside, in the state it is in, on a dry road
    float rating() const; // one number for how quick the car is, 100 when stock
    /// Remembers a finish and returns true when it is a new best.
    bool finish(const std::string& event, const Result& r);
    bool save(const std::string& file) const; // writes beside the old file, then swaps, so a power cut loses nothing
    bool load(const std::string& file);
    /// Nobody has played this one yet, or not to the end of the first night.
    bool fresh() const {
        return rep == 0 && km < 1 && cars.size() == 1 && results.empty() && jobs.empty() && tapes.empty() &&
               dares.empty() && said.empty() && rivals.empty();
    }
};
