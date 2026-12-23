#pragma once
#include "world/world.hpp"
/// Somewhere worth a name: it is on the map, the guide can lead there, and jobs send people to it.
struct Place {
    const char *id, *name, *about;
    float x, z;
    V3 door;        // on foot: beside the road, facing it
    float face = 0; // which way someone standing at the door looks
    Spot road;
};
/// All of them, with their doors found on the real ground.
std::vector<Place> places(const World& world);
