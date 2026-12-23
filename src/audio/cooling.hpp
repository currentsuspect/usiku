#pragma once
#include <algorithm>
#include <cmath>
/// Hot metal with the engine off shrinks back, a little at a time: quick ticks at first, then further and further
/// apart, until it is as cold as the night.
struct Cooling {
    float heat = .5f; // 0 cold .. 1 after a hard drive
    /// `work`: 0..1, how hard the engine is being driven. `luck`: 0..1, a new one every time. True when it ticks.
    bool step(bool running, float work, float luck, float dt) {
        const float to = running ? .42f + .58f * work : 0;
        heat += (to - heat) * (1 - std::exp(-dt / (running ? 45.f : 38.f)));
        if (running) {
            wait = .9f; // it takes a moment to begin
            return false;
        }
        if (heat < .12f || (wait -= dt) > 0)
            return false;
        wait = (.10f + .055f / (heat * heat)) * (.45f + 1.3f * luck);
        return true;
    }

private:
    float wait = 1;
};
