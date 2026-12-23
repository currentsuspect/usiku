#pragma once
#include "sim/car.hpp"
/// Drives a car along a route with the same on/off keys a player has, deciding about 12 times a second.
/// The tests use it, and so do the rivals.
struct Autopilot {
    int skill = 0;      // 0 tidy, 1 throws the car sideways
    float push = 0.75f; // how much of the grip it dares to use
    float lane = 0;     // metres right of the middle it aims for
    float wait = 0, stuck = 0, back = 0;
    int at = -1;   // where on the route it is
    float off = 0; // metres right of the route's middle
    Keys k;
    const Keys& operator()(const Route& route, const Car& c, float dt) {
        wait -= dt;
        back -= dt;
        if (wait > 0)
            return k;
        wait = 1 / 12.f;
        at = route.nearest(c.pos, at, &off);
        const float v = c.speed();
        k = {};
        // Fastest speed from which every bend ahead can still be made
        float limit = 99;
        const int far = std::clamp(int(v * v / 14 / World::kStep) + 20, 40, 260); // as far as it takes to stop
        for (int a = 0; a < far; ++a) {
            const float bend = std::fabs(route.at(at + a).curve), grip = 10.6f * push * c.rainGrip;
            float there = std::sqrt(grip / std::max(bend, 1e-4f));
            there *= mix(1.f, .84f, smooth(18, 50, there)); // the faster, the less a car can be asked to turn
            limit = std::min(limit, std::sqrt(there * there + 2 * 7.f * float(a) * World::kStep));
        }
        const bool astray = std::fabs(off) > route.width(at) - .3f;
        if (astray)
            limit = std::min(limit, 11.f); // on the grass: calm down and get back
        k.gas = v < limit && (!astray || std::fabs(c.drift()) < .5f);
        k.brake = v > limit + 1.5f;
        const RoadPoint& aim = route.at(at + int(4 + v * 0.36f));
        const V3 to = norm(aim.p + aim.right * lane - c.pos), head = v > 4 ? norm(c.vel + c.fwd() * 2) : c.fwd();
        const float err = -cross(head, to).y, facing = dot(c.fwd(), to);
        const float bend = route.at(at + int(v * 0.25f)).curve, ask = err - (-c.om.y - bend * v) * 0.11f;
        k.right = ask > 0.028f;
        k.left = ask < -0.028f;
        if (skill && !astray && std::fabs(bend) > 1 / 60.f && v > 11 && v < limit + 6) {
            if (std::fabs(c.drift()) < 0.22f) {
                k.hand = true;
                k.right = bend > 0;
                k.left = bend < 0;
            } else if (v < limit + 5) {
                k.gas = true;
                k.brake = false;
            }
        }
        // Nose in a wall: back out, turning the other way
        stuck = v < 1.2f ? stuck + 1 / 12.f : 0;
        if (stuck > 1.4f || (facing < -.2f && v < 3 && back <= 0))
            back = 1.5f, stuck = 0;
        if (back > 0) {
            const bool left = cross(c.fwd(), to).y < 0;
            k = {.gas = false, .brake = true, .left = left, .right = !left};
        }
        return k;
    }
};
