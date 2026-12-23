#pragma once
#include "core/vec.hpp"

#include <algorithm>
/// The eye behind the car has a weight of its own and hangs on springs. The car pulls away from it on the gas, comes
/// back to it on the brakes, moves out to the side in a turn and bounces in front of it on a bad road.
struct Sway {
    V3 off{}, rate{}; // where the eye is against where it would sit bolted to the car, metres in the world
    void cut(V3 vel) {
        off = rate = {};
        last = vel;
    }
    void step(V3 vel, float dt) {
        if (dt <= 0)
            return;
        V3 shove = last - vel;
        last = vel;
        if (len(shove) > 80) // moved by hand, not by the road
            shove = {};
        rate = rate + shove;
        dt = std::min(dt, .06f);
        const int n = 1 + int(dt * 120);
        const float h = dt / float(n);
        for (int i = 0; i < n; ++i) {
            const V3 pull{off.x * kFlat * kFlat, off.y * kTall * kTall, off.z * kFlat * kFlat},
                rub{rate.x * kFlat * 1.5f, rate.y * kTall * 1.1f, rate.z * kFlat * 1.5f};
            rate = rate - (pull + rub) * h;
            off = off + rate * h;
        }
        const float flat = std::hypot(off.x, off.z), most = 1.25f;
        if (flat > most)
            off.x *= most / flat, off.z *= most / flat;
        off.y = std::clamp(off.y, -.30f, .30f);
    }

private:
    static constexpr float kFlat = 4.1f, kTall = 13; // rad/s: slow along the road, quick up and down
    V3 last{};
};
