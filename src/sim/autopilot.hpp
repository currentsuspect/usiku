#pragma once
#include "sim/car.hpp"
/// A tester with on/off keys who decides about 12 times a second. Used by the drive test and by `--demo`.
struct Autopilot {
    int skill = 0;
    float push = 0.75f, wait = 0, lane = 0;
    Keys k;
    const Keys& operator()(const Track& T, const Car& c, float dt) {
        wait -= dt;
        if (wait > 0)
            return k;
        wait = 1 / 12.f;
        const float v = c.speed();
        const int here = c.hint;
        k = {};
        float limit = 99;
        for (int a = 0; a < 70; ++a) {
            const float cu = std::fabs(T.at(here + a).curve), vc = std::sqrt(10.6f * push / std::max(cu, 1e-4f));
            limit = std::min(limit, std::sqrt(vc * vc + 2 * 7.5f * float(a) * 2));
        }
        k.gas = v < limit;
        k.brake = v > limit + 1.5f;
        const RoadPoint& aim = T.at(here + int(4 + v * 0.42f));
        const V3 head = v > 4 ? norm(c.vel + c.fwd() * 2) : c.fwd();
        const float err = -cross(head, norm(aim.p + aim.right * lane - c.pos)).y;
        const float cu = T.at(here + int(v * 0.25f)).curve, ask = err - (-c.om.y - cu * v) * 0.11f;
        k.right = ask > 0.028f;
        k.left = ask < -0.028f;
        if (skill && std::fabs(cu) > 1 / 60.f && v > 11) {
            if (std::fabs(c.drift()) < 0.22f) {
                k.hand = true;
                k.right = cu > 0;
                k.left = cu < 0;
            } else if (v < limit + 5) {
                k.gas = true;
                k.brake = false;
            }
        }
        return k;
    }
};
