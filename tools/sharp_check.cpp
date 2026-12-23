// The picture's sharpness, against a make-believe graphics card that saves power the way real ones do.
#include "render/sharpness.hpp"

#include <cstdio>
namespace {
int bad = 0;
void need(bool ok, const char* what, float n) {
    printf("%s  %s (%.3f)\n", ok ? "  ok" : "FAIL", what, double(n));
    bad += !ok;
}
struct Told {
    float scale = 0, least = 1, late = 0, changes = 0; // over the second half
};
/// `fixed` and `area`: milliseconds at full clock that do not, and that do, depend on the size of the picture.
Told play(float fixed, float area, float seconds, Sharpness& s) {
    Told r;
    float clock = 1, t = 0, frames = 0;
    while (t < seconds) {
        const float card = (fixed + area * s.scale * s.scale) / clock;
        const float shown = std::max(1.f, std::ceil(card / Sharpness::kFrame - .001f)) * Sharpness::kFrame;
        // Time to spare: slower. None, or a frame that missed its turn on the screen: faster, as Intel's driver does
        const float busy = card / shown;
        clock = std::clamp(clock * (busy > .90f || shown > Sharpness::kFrame * 1.2f ? 1.10f
                                    : busy < .75f                                   ? .95f
                                                                                    : 1.f),
                           .32f, 1.f);
        const bool changed = s.judge(card, shown);
        t += shown * .001f;
        if (t > seconds * .5f)
            r.late += shown > Sharpness::kFrame * 1.2f, r.changes += changed, ++frames,
                r.least = std::min(r.least, s.scale);
    }
    r.scale = s.scale;
    r.late /= frames;
    return r;
}
} // namespace
int main() {
    { // the laptop this is made on: ten milliseconds for a full picture at full clock
        Sharpness s;
        const Told r = play(4, 6, 60, s);
        need(r.least > .99f, "a card that manages the full picture is given the full picture", r.least);
        need(r.late < .05f, "and hardly a frame is late", r.late);
    }
    { // blurred during a heavy moment, it comes back
        Sharpness s;
        play(8, 22, 10, s);
        const float low = s.scale;
        const Told r = play(4, 6, 60, s);
        need(low < .8f && r.scale > .99f, "after a heavy moment the picture comes back", r.scale);
    }
    { // twice too slow: smaller, on time, and not forever trying
        Sharpness s;
        const Told r = play(6, 24, 120, s);
        need(r.scale < .75f && r.scale > .56f, "a card that cannot gets a smaller one, no smaller than it needs",
             r.scale);
        need(r.late < .08f, "which is then on time", r.late);
        need(r.changes < 12, "without swelling and shrinking all the time", r.changes);
    }
    { // a little too slow, now and then: one frame in eight is late, and that is a stutter
        Sharpness s;
        int late = 0;
        for (int i = 0; i < 3600; ++i) {
            const bool heavy = i % 8 == 0 && 17.5f * s.scale * s.scale > Sharpness::kFrame;
            late += heavy && i > 600;
            s.judge(heavy ? 17.5f : 15.5f, heavy ? 33.3f : 16.7f);
        }
        need(late < 60, "a stutter now and then is answered too, late frames in fifty seconds", float(late));
    }
    { // one hitch, while land is being made, says nothing about the card
        Sharpness s;
        for (int i = 0; i < 1200; ++i)
            s.judge(i % 300 == 0 ? 30.f : 12.f, i % 300 == 0 ? 50.f : 16.7f);
        need(s.scale > .99f, "a single hitch does not blur the picture", s.scale);
    }
    { // late because of the processor: a smaller picture would not help
        Sharpness s;
        for (int i = 0; i < 600; ++i)
            s.judge(5, 33);
        need(s.scale > .99f, "nothing is blurred for what is not the card's fault", s.scale);
    }
    return bad != 0;
}
