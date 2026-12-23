#pragma once
#include <algorithm>
#include <cmath>
/// Decides how large a picture the graphics card can manage, from the one thing a player can see: frames that come
/// late. How long the card says it took proves little. With time to spare it slows its own clock to save power, and a
/// picture made smaller for that gives it still more to spare: it would end up blurred and no faster.
class Sharpness {
public:
    static constexpr float kFrame = 1000 / 60.f, kLeast = .55f;
    float scale = 1;
    /// After each frame: milliseconds the card worked on one, and since the last one was shown. True: a new size.
    bool judge(float card, float between) {
        if (between <= 0 || between > 120) // loading, or the window was away
            return false;
        const float s = between * .001f;
        const bool missed = between > kFrame * 1.2f && card > kFrame * .75f; // late, and the card is the reason
        late +=
            ((missed ? 1.f : 0.f) - late) * (1 - std::exp(-s / 1.1f)); // the share of late ones, over a second or so
        work += (card - work) * (1 - std::exp(-s / .35f));
        since += s;
        wait = std::max(0.f, wait - s);
        if (late > .11f && since > .5f && scale > kLeast) {
            if (tried) // the last step up was one too many: leave it longer before the next
                patience = std::min(patience * 2, 120.f);
            wait = patience;
            return to(scale * std::clamp(std::sqrt(kFrame * .9f / std::max(work, 1.f)), .80f, .95f), false);
        }
        if (since > 4) // it held
            tried = false;
        return late < .03f && since > 1.5f && wait <= 0 && scale < 1 && to(scale * 1.07f, true);
    }

private:
    float late = 0, work = 0, since = 0, wait = 0, patience = 4;
    bool tried = false;
    bool to(float s, bool up) {
        scale = std::clamp(s, kLeast, 1.f);
        late = since = 0;
        tried = up;
        return true;
    }
};
