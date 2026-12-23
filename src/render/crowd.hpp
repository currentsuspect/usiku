#pragma once
#include "render/figure.hpp"
#include "render/tilemesh.hpp"
#include "render/view.hpp"
#include "sim/dodge.hpp"
#include "sim/loose.hpp"
#include "sim/traffic.hpp"
/// Other people's vehicles: right is x, up is y from the road, and they look along -z.
Shape vehicle(Ride ride, int look);
constexpr int kRides = 5, kLooks = 4;
struct Alarm { // the last shot fired: where, and how many seconds ago
    V3 at;
    float age = 99;
};
V3 placeOf(const Person& p, float time, const Dodge& dodge); // where they have walked to by now
/// Everyone within sight, posed for this moment.
void drawPeople(const World& world, const std::vector<const Person*>& people, const View& view, V3 player, float slide,
                float time, const Alarm& alarm, float rain, Dodge& dodge, const std::vector<Dodge::Threat>& cars,
                float dt, Shape& out);
/// Market goods, chairs, bins: whatever stands about and can be knocked over.
void drawLoose(const std::vector<Loose::Item>& items, const View& view, Shape& s);
void drawProps(const std::vector<Prop>& props, float time, Shape& out);
void drawBirds(V3 eye, float time, Shape& out);
