#include "audio/impact.hpp"
using namespace asnd;
struct Make {
    float hz[Impacts::kModes];           // where it rings
    float ring, tilt;                    // seconds the lowest one lasts, and how much sooner the high ones go
    float fade;                          // how much weaker each one is than the one below
    float touch;                         // seconds the two stay in contact in a gentle knock
    float dust, dustHz, dustQ, dustFall; // surfaces: loudness, colour and length of the noise
    float folds, foldFor;                // small blows after the first in the hardest hit, and for how long
    float shift;                         // how much the shape, and so the pitch, changes with each of them
    int bounces;
    float body; // below this it is too small to move much air
    float loud;
};
namespace {
constexpr Make kMakes[] = {
    // clang-format off
    // Stone: nothing rings, all crack
    {{170, 296, 455, 690, 1040, 1480, 2130, 2900, 3900, 5200},
     .014f, .55f, .93f, .0011f, 1.1f, 2300, .5f, .011f, 9, .018f, .10f, 0, 190, .37f},
    // Steel: a post or a rail. The high ones are nowhere near a chord, and they last
    {{71, 187, 338, 571, 893, 1327, 1979, 2843, 4021, 5633},
     .22f, .33f, .92f, .0007f, .45f, 3300, .7f, .007f, 4, .05f, .006f, 0, 520, .33f},
    // Panel: folds
    {{88, 141, 217, 322, 468, 655, 934, 1371, 2050, 3120},
     .075f, .50f, .92f, .0020f, .75f, 1500, .5f, .016f, 70, .13f, .22f, 0, 170, .27f},
    // Wood
    {{163, 291, 437, 672, 968, 1391, 1987, 2650, 3480, 4550},
     .040f, .70f, .88f, .0013f, .50f, 1900, .6f, .008f, 7, .04f, .08f, 2, 380, .32f},
    // Crate: boards, each with its own note, coming apart
    {{208, 343, 497, 731, 1012, 1455, 2103, 2790, 3660, 4700},
     .034f, .60f, .90f, .0013f, .70f, 2500, .6f, .009f, 26, .13f, .34f, 3, 260, .29f},
    // Plastic: hollow and short
    {{236, 389, 642, 905, 1290, 1770, 2480, 3300, 4300, 5600},
     .032f, .55f, .84f, .0017f, .40f, 2100, .7f, .008f, 4, .05f, .10f, 4, 420, .30f},
    // Rubber
    {{66, 112, 178, 263, 371, 512, 700, 930, 1250, 1700},
     .030f, .60f, .74f, .0050f, .45f, 620, .6f, .018f, 0, .05f, 0, 3, 130, .28f},
    // Soft
    {{92, 151, 233, 348, 497, 710, 980, 1330, 1800, 2500},
     .012f, .50f, .80f, .0055f, 1.2f, 850, .4f, .030f, 9, .07f, .20f, 0, 220, .28f},
    // Tree: a dull trunk, then the leaves
    {{69, 121, 193, 304, 446, 667, 951, 1360, 1950, 2800},
     .040f, .65f, .80f, .0028f, .85f, 3900, .4f, .050f, 34, .28f, .15f, 0, 120, .21f},
    // Flesh: a slap over a thump
    {{74, 118, 171, 246, 352, 498, 702, 990, 1420, 2100},
     .015f, .50f, .88f, .0030f, 1.2f, 1700, .4f, .012f, 3, .02f, .15f, 0, 200, .26f},
    // Glass
    {{1730, 2390, 3180, 3920, 4850, 5710, 6680, 7820, 9100, 10800},
     .030f, .30f, .97f, .0002f, .50f, 6200, .6f, .006f, 60, .22f, .45f, 0, 1500, .19f},
    // Gravel: bits of it, whatever it was
    {{620, 980, 1410, 1930, 2560, 3240, 4080, 5150, 6400, 7900},
     .008f, .30f, .95f, .0004f, .60f, 3600, .6f, .005f, 40, .30f, .50f, 0, 700, .17f},
    // Thud
    {{43, 61, 84, 117, 158, 214, 290, 395, 540, 740},
     .050f, .60f, .72f, .0080f, .70f, 190, .5f, .035f, 5, .06f, .12f, 0, 50, .38f},
    // clang-format on
};
static_assert(std::size(kMakes) == size_t(Stuff::Count));
} // namespace
Impacts::Impacts(float rate) : R(rate) {
    street.make(R, .063f, 3000, .40f);
    vol.time(.05f, R);
}
void Impacts::hit(Stuff what, float hard, float pan, float gap, float wait) {
    const unsigned i = in.load(std::memory_order_relaxed);
    if (hard <= 0 || i - out.load(std::memory_order_acquire) >= queue.size())
        return;
    queue[i % queue.size()] = {what, std::min(1.f, hard), pan, gap, wait};
    in.store(i + 1, std::memory_order_release);
}
void Impacts::crash(Stuff on, float hard, float pan, float gap) {
    hit(Stuff::Thud, hard, pan, gap);
    hit(Stuff::Panel, hard * (on == Stuff::Soft ? .4f : .8f), pan, gap);
    hit(on, on == Stuff::Panel ? hard * .8f : hard, pan, gap, .004f);
    const bool solid = on == Stuff::Stone || on == Stuff::Steel || on == Stuff::Panel || on == Stuff::Tree;
    if (hard > .30f && on == Stuff::Stone)
        hit(Stuff::Gravel, hard * .8f, pan, gap, .07f);
    if (hard > .35f && on == Stuff::Wood)
        hit(Stuff::Crate, hard * .7f, pan, gap, .03f);
    if (hard > .38f && solid) { // a lamp goes, and some trim
        hit(Stuff::Glass, hard - .15f, pan, gap, .025f);
        hit(Stuff::Plastic, hard * .6f, pan, gap, .19f);
    }
}
/// Another place on the thing, or another shape of it, brings out other notes.
void Impacts::tune(Voice& v, float loose) {
    const Make& m = *v.make;
    for (int i = 0; i < kModes; ++i) {
        const float hz = std::min(R * .42f, m.hz[i] * (1 + loose * dice())), w = 2 * kPi * hz / R;
        const float last = m.ring * std::pow(m.hz[0] / hz, m.tilt), r = std::exp(-1 / (last * R));
        v.a[i] = 2 * r * std::cos(w);
        v.b[i] = -r * r;
        v.in[i] = std::sin(w) * std::pow(m.fade, float(i)) / (1 + m.body * m.body / (hz * hz)) *
                  (.25f + .75f * dice.unit()) * (dice() < 0 ? -1.f : 1.f);
    }
}
void Impacts::strike(Voice& v, float force) {
    const float touch = v.make->touch * (1.35f - .85f * std::min(1.f, force)) * (1 + .2f * dice());
    v.pulse = 0;
    v.pulseStep = 1 / std::max(3.f, touch * R);
    v.pulseAmp = force * 2 * v.pulseStep; // the same push however long it takes
    v.dust = std::min(1.6f, v.dust + force);
}
void Impacts::start(const Order& o) {
    Voice& v = voices[next];
    next = (next + 1) % voices.size();
    v = Voice{};
    v.make = &kMakes[size_t(o.what)];
    const Make& m = *v.make;
    v.hard = o.hard;
    v.wait = o.wait * (1 + .3f * dice()) + o.gap / 343;
    v.amp = m.loud * (.10f + .90f * o.hard) * (1 + .10f * dice()) / (1 + o.gap * .07f);
    const float pan = std::clamp(o.pan, -1.f, 1.f) * std::min(1.f, o.gap / 3);
    v.left = 1 - .8f * std::max(0.f, pan);
    v.right = 1 + .8f * std::min(0.f, pan);
    v.dull = 1 - std::exp(-2 * kPi * 15000 / (1 + o.gap * .07f) / R);
    v.gapB = .085f + .05f * dice.unit() + .05f * o.hard;
    v.bounce = m.bounces ? v.gapB : 1e9f;
    v.ampB = .42f;
    v.life = std::max(m.ring * 7, m.dustFall * 8) + m.foldFor * 5 + (m.bounces ? .8f : 0);
    v.band.set(m.dustHz * (1 + .2f * dice()), m.dustQ, R);
    tune(v, .05f);
    strike(v, .35f + .65f * o.hard);
}
void Impacts::render(float* out2, int frames, float volume) {
    unsigned o = out.load(std::memory_order_relaxed);
    const unsigned end = in.load(std::memory_order_acquire);
    for (; o != end; ++o)
        start(queue[o % queue.size()]);
    out.store(o, std::memory_order_release);
    constexpr int kBlock = 32;
    float l[kBlock], r[kBlock], room[kBlock];
    for (int from = 0; from < frames; from += kBlock) {
        const int many = std::min(kBlock, frames - from);
        std::fill(l, l + many, 0.f);
        std::fill(r, r + many, 0.f);
        std::fill(room, room + many, 0.f);
        const float block = float(many) / R;
        for (Voice& v : voices) {
            if (!v.make)
                continue;
            if (v.wait > 0) {
                v.wait -= block;
                continue;
            }
            const Make& m = *v.make;
            if (v.age > v.life) {
                v.make = nullptr;
                continue;
            }
            // folding: many small blows, thick at first
            const float rate = m.folds * v.hard * v.hard / m.foldFor * std::exp(-v.age / m.foldFor);
            if (v.age > 0 && dice.unit() < rate * block) {
                if (m.shift > .02f)
                    tune(v, m.shift);
                const float u = dice.unit();
                strike(v, v.hard * (.10f + .75f * u * u) * std::exp(-.5f * v.age / m.foldFor));
            }
            if ((v.bounce -= block) < 0) {
                tune(v, .06f);
                strike(v, v.ampB * (.4f + .6f * v.hard) * (.7f + .6f * dice.unit()));
                v.gapB *= .60f + .12f * dice.unit();
                v.ampB *= .58f;
                v.bounce = v.gapB > .018f && v.ampB > .03f ? v.gapB : 1e9f;
            }
            v.age += block;
            const float dies = std::exp(-1 / (m.dustFall * R)), push = 1 + 1.6f * v.hard;
            for (int f = 0; f < many; ++f) {
                float x = 0;
                if (v.pulse < 1) {
                    x = v.pulseAmp * .5f * (1 - std::cos(2 * kPi * v.pulse)) * 60;
                    v.pulse += v.pulseStep;
                }
                float sum = 0;
                for (int i = 0; i < kModes; ++i) {
                    const float y = v.in[i] * x + v.a[i] * v.y1[i] + v.b[i] * v.y2[i];
                    v.y2[i] = v.y1[i];
                    v.y1[i] = y;
                    sum += y;
                }
                sum = drive(sum * push * .35f) / push * 2.86f; // it gives, and stops getting louder
                sum += v.band.bp(n()) * v.dust * m.dust;
                v.dust *= dies;
                v.dulled += v.dull * (sum * v.amp - v.dulled);
                l[f] += v.dulled * v.left;
                r[f] += v.dulled * v.right;
                room[f] += v.dulled;
            }
        }
        for (int f = 0; f < many; ++f) {
            float a, b;
            street(room[f] * .5f, a, b);
            const float g = vol(volume);
            float* q = out2 + (from + f) * 2;
            q[0] = drive(q[0] + (l[f] + a * .22f) * g);
            q[1] = drive(q[1] + (r[f] + b * .22f) * g);
        }
    }
}
