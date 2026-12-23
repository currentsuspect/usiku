#pragma once
#include "sim/car.hpp"

#include <array>
#include <map>
#include <string>
/// What the player owns and has done. Saved as plain text, so a broken save can be read and mended by hand.
enum class Part : uint8_t { Engine, Turbo, Gearbox, Tyres, Suspension, Brakes, Weight, Count };
constexpr int kParts = int(Part::Count), kTop = 6; // each part goes from 0, as it left the factory, to 6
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
    std::array<int, kParts> parts{};
    int neon = 0;                   // the light under the car: 0 none, else one of kGlows
    float hue = 0, km = 0, sky = 0; // sky: the time of day it was, see Weather
    std::map<std::string, Result> results;
    std::map<std::string, int> jobs;   // how often each was done
    std::map<std::string, int> tapes;  // 1: heard of, 2: found
    std::map<std::string, int> dares;  // the best speed or points at each
    std::map<std::string, int> rivals; // how often each was beaten
    int pistol = 0, shotgun = 0;       // rounds owned; a weapon with none left stays at home
    // Settings live here too: one file to keep
    int quality = 1, volume = 8;
    bool automatic = true, fullscreen = true;

    int level() const; // from reputation, starting at 1
    static long repFor(int level);
    long price(Part p) const; // of the next step, 0 when there is none
    bool buy(Part p);
    CarSpec spec() const;
    float rating() const; // one number for how quick the car is, 100 when stock
    /// Remembers a finish and returns true when it is a new best.
    bool finish(const std::string& event, const Result& r);
    bool save(const std::string& file) const; // writes beside the old file, then swaps, so a power cut loses nothing
    bool load(const std::string& file);
};
