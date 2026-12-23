#pragma once
#include <cstdint>
/// What things are made of, for whoever has to know how they sound when they are hit.
enum class Stuff : uint8_t {
    Stone,   // houses, walls, rocks
    Steel,   // poles, rails, tanks: thick, and it rings
    Panel,   // the skin of a car: thin, and it folds
    Wood,    // posts and planks
    Crate,   // thin boards nailed together, and market stalls
    Plastic, // chairs, bins, jerrycans
    Rubber,
    Soft,  // fruit, baskets, cloth, thatch
    Tree,  // a trunk, and everything that hangs on it
    Flesh, // a fist or a foot on somebody
    Glass,
    Gravel, // the bits that come off
    Thud,   // the weight of a car, felt more than heard
    Count
};
