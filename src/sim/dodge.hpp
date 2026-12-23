#pragma once
#include "sim/car.hpp"

#include <unordered_map>
/// Passers-by have places of their own to be, but not under a car. Each one who has to jump is remembered until they
/// are back where they were going.
class Dodge {
public:
    struct Step {
        V3 off, vel;    // away from where they would have been
        float side = 0; // which way they chose, and stick to
        float rest = 0; // seconds since anything last came at them
    };
    struct Threat { // something that will not stop for them
        V3 p, f, vel;
        float half = .92f, longHalf = 2.12f;
    };
    static constexpr float kLook = 1.05f, kRoom = .75f, kLeap = 6.8f; // seconds ahead, metres clear, metres a second
    /// `who`: a number that stays theirs. `home`: where they would be without all this. Returns where they are.
    V3 step(int who, V3 home, const std::vector<Threat>& cars, float dt) {
        const auto known = steps.find(who);
        const V3 at = known == steps.end() ? home : home + known->second.off;
        V3 push;
        float side = known == steps.end() ? 0 : known->second.side;
        bool near = false;
        for (const Threat& c : cars) {
            const V3 d = at - c.p;
            const float v = std::hypot(c.vel.x, c.vel.z);
            if (v < .7f || std::fabs(d.y) > 2.5f || std::fabs(d.x) + std::fabs(d.z) > 8 + v * kLook * 1.5f)
                continue;
            const V3 go{c.vel.x / v, 0, c.vel.z / v}, right{-go.z, 0, go.x};
            // A car going sideways is as wide as it is long
            const float turn = std::fabs(dot(c.f, right)), wide = c.half + (c.longHalf - c.half) * turn + kRoom,
                        x = dot(d, right), z = dot(d, go);
            if (z < -c.longHalf - .6f || z > c.longHalf + v * kLook || std::fabs(x) > wide)
                continue;
            if (side == 0 || !near)
                side = side == 0 ? (x >= 0 ? 1.f : -1.f) : (std::fabs(x) > .6f ? (x >= 0 ? 1.f : -1.f) : side);
            push = right * side;
            near = true;
        }
        if (!near && known == steps.end())
            return home;
        if (known == steps.end())
            leapt.push_back(at);
        Step& s = steps[who];
        s.side = near ? side : 0;
        s.rest = near ? 0 : s.rest + dt;
        V3 want; // stand a moment, look after it, then stroll back
        if (near)
            want = push * kLeap;
        else if (s.rest > 1.4f)
            want = s.off * (-1.2f / std::max(.3f, len(s.off)));
        s.vel = mix(s.vel, want, 1 - std::exp(-dt * (near ? 16 : 7)));
        s.off += s.vel * dt;
        s.off.y = 0;
        if (!near && s.rest > 1.4f && len(s.off) < .06f) {
            steps.erase(who);
            return home;
        }
        return home + s.off;
    }
    const Step* of(int who) const {
        const auto k = steps.find(who);
        return k == steps.end() ? nullptr : &k->second;
    }
    void forget() { steps.clear(); }
    std::vector<V3> leapt; // who has just had to; the reader clears it

private:
    std::unordered_map<int, Step> steps;
};
