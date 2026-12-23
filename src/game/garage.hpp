#pragma once
#include "sim/wear.hpp"

#include <string>
#include <vector>
/// The cars themselves, and everything that belongs to one of them: what was built into it, what it has been through,
/// and the book it is written in.
enum class Model : uint8_t { Kifaru, Nyuki, Chiriku, Count };
constexpr int kModels = int(Model::Count);
struct ModelInfo {
    const char *key, *name, *animal, *story;
    float dear; // what mending it costs, beside a Nyuki
};
const ModelInfo& info(Model m);
CarSpec factory(Model m);
enum class Part : uint8_t { Engine, Turbo, Gearbox, Tyres, Suspension, Brakes, Weight, Count };
constexpr int kParts = int(Part::Count), kTop = 6; // each part goes from 0, as it left the factory, to 6
using Parts = std::array<int, kParts>;
inline Parts every(int step) {
    Parts p;
    p.fill(step);
    return p;
}
CarSpec built(Model m, const Parts& parts);
/// One line of the book. Later the police, buyers and rivals read the same lines.
struct Line {
    enum class What : uint8_t { Given, Crash, Won, Lost, Escaped, Caught, Mended, Delivered, Count } what = What::Given;
    int night = 1;
    int much = 0; // kilometres an hour, or what was paid
    std::string about;
};
std::string words(const Line& l);
struct Owned {
    Model model = Model::Nyuki;
    Parts parts{};
    float hue = 0, km = 0;
    Wear wear{};
    std::vector<Line> book{};
    static constexpr size_t kPages = 80; // the oldest lines fall out
    void write(Line l);
};
Owned aunts(); // the one everybody starts with
/// Something the yard can do for a car, worked out from the state it is in.
struct Repair {
    enum class What : uint8_t { Straighten, Front, Rear, Pads, Engine, Beat, Paint } what;
    const char *name, *why;
    long cost;
    bool night; // it has to stay until tomorrow
};
std::vector<Repair> repairs(const Owned& car);
void mend(Owned& car, Repair::What what);
