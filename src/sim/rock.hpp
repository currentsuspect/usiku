#pragma once
#include <algorithm>
#include <cmath>
/// A body on its engine. It turns over with a kick, trembles while it idles, and dips one shoulder when somebody
/// touches the pedal. Only for the eyes: the tyres know nothing of it.
struct Rock {
    float roll = 0, rate = 0; // radians to one side, and how fast that changes
    float lift = 0;           // metres, up and down
    void step(bool running, float rpm, float idle, float speed, float dt) {
        if (dt <= 0)
            return;
        dt = std::min(dt, .05f);
        const float twist = running && ran ? std::clamp((rpm - was) / dt, -9000.f, 9000.f) : 0;
        if (running != ran)
            rate += running ? .55f : -.30f; // it catches, and it dies
        ran = running, was = rpm;
        beat = std::fmod(beat + dt * std::min(rpm, 2400.f) / 60 * .5f, 64.f);
        const float still = running ? std::exp(-speed * .45f) * std::exp(-std::max(0.f, rpm - idle) * .0011f) : 0;
        // Half the speed of the crank, and never quite even: one cylinder is lazier than the rest
        const float t = beat * 6.2831853f,
                    uneven = std::sin(t) + .5f * std::sin(t * .5f + 1) + .3f * std::sin(t * .25f);
        const float want = twist * 2.6e-6f * std::exp(-speed * .06f) + uneven * .0034f * still;
        const int n = 1 + int(dt * 240);
        const float h = dt / float(n);
        for (int i = 0; i < n; ++i) {
            rate += ((want - roll) * kSpring * kSpring - rate * kSpring * .55f) * h;
            roll += rate * h;
        }
        roll = std::clamp(roll, -.035f, .035f);
        lift = .0016f * still * std::sin(t + .7f);
    }

private:
    static constexpr float kSpring = 34; // rad/s
    float was = 0, beat = 0;
    bool ran = false;
};
