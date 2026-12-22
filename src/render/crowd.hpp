#pragma once
#include "render/tilemesh.hpp"
#include "sim/traffic.hpp"
/// Other people's vehicles: right is x, up is y from the road, and they look along -z.
Shape vehicle(Ride ride, int look);
constexpr int kRides = 5, kLooks = 4;
/// Everyone within sight, posed for this moment. They turn to look as you pass, and cheer when you go by sideways.
void drawPeople(const std::vector<const Person*>& people, V3 eye, V3 car, float slide, float time, Shape& out);
void drawBirds(V3 eye, float time, Shape& out);
