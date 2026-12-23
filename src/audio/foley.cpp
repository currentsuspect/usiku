#include "audio/foley.hpp"
using namespace asnd;
namespace {
enum Type { Silent, Tone, Air, Rumble, Blast }; // a falling note, a band of noise, dull noise, a pressure wave
struct Layer {
    Type type = Silent;
    float wait = 0, amp = 0, hz = 0, to = 0, q = 1, rise = 0, fall = 0; // times in seconds; blast: fall is its push
};
using Recipe = std::array<Layer, 6>;
const Recipe& recipe(Sfx s) {
    static const std::array<Recipe, size_t(Sfx::Count)> all = [] {
        std::array<Recipe, size_t(Sfx::Count)> r{};
        auto set = [&](Sfx k, Recipe v) { r[size_t(k)] = v; };
        // heel, then the ball of the foot
        set(Sfx::StepHard, {{{Tone, 0, .10f, 150, 90, 1, .001f, .018f},
                             {Air, 0, .16f, 1900, 1200, .9f, .001f, .012f},
                             {Air, .055f, .10f, 3100, 2300, .8f, .004f, .020f},
                             {Rumble, 0, .20f, 380, 260, .7f, .001f, .022f}}});
        set(Sfx::StepSoft, {{{Rumble, 0, .30f, 420, 240, .7f, .004f, .035f},
                             {Air, .01f, .09f, 2600, 1500, .5f, .010f, .040f},
                             {Air, .05f, .06f, 4200, 3000, .5f, .008f, .030f}}});
        set(Sfx::Swing,
            {{{Air, 0, .22f, 380, 1100, 1.1f, .050f, .045f}, {Air, .03f, .08f, 2400, 1500, .7f, .04f, .04f}}});
        set(Sfx::Punch, {{{Blast, 0, 0.75f, 0, 0, 1, 0, .0042f},
                          {Tone, 0, 0.55f, 130, 52, 1, .001f, .060f},
                          {Rumble, 0, 2.24f, 900, 350, .7f, .001f, .028f},
                          {Air, 0, 1.1f, 2300, 1400, .6f, .001f, .012f},
                          {Air, .012f, 0.5f, 5200, 3600, .6f, .004f, .030f}}}); // cloth
        set(Sfx::Kick, {{{Blast, 0, 0.95f, 0, 0, 1, 0, .0060f},
                         {Tone, 0, 0.75f, 105, 42, 1, .001f, .090f},
                         {Rumble, 0, 2.56f, 700, 260, .7f, .001f, .045f},
                         {Air, 0, 0.8f, 1800, 1100, .6f, .001f, .018f}}});
        set(Sfx::Grunt, {{{Tone, 0, .10f, 168, 104, 1, .015f, .075f},
                          {Air, 0, .22f, 620, 470, 5, .015f, .075f},
                          {Air, 0, .12f, 1250, 980, 6, .015f, .060f}}});
        set(Sfx::Fall, {{{Tone, 0, 0.55f, 88, 40, 1, .002f, .080f},
                         {Rumble, 0, 2.4f, 480, 200, .7f, .003f, .070f},
                         {Rumble, .11f, 1.28f, 600, 260, .7f, .003f, .050f},
                         {Air, .02f, 0.6f, 3400, 2000, .5f, .01f, .08f}}});
        set(Sfx::Pistol, {{{Blast, 0, 2.2f, 0, 0, 1, 0, .0011f},
                           {Blast, .0015f, 1.3f, 0, 0, 1, 0, .0048f},
                           {Air, 0, 6.5f, 3600, 1700, .5f, .0004f, .016f},
                           {Rumble, .002f, 4.16f, 1500, 320, .7f, .001f, .075f},
                           {Tone, 0, 0.7f, 170, 55, 1, .001f, .045f},
                           {Air, .045f, 0.5f, 4600, 4200, 5, .001f, .012f}}}); // the slide coming back
        set(Sfx::Shotgun, {{{Blast, 0, 2.6f, 0, 0, 1, 0, .0021f},
                            {Blast, .002f, 2.2f, 0, 0, 1, 0, .0085f},
                            {Air, 0, 6.0f, 2300, 900, .5f, .0006f, .030f},
                            {Rumble, .003f, 6.4f, 1100, 180, .7f, .002f, .14f},
                            {Tone, 0, 1.1f, 110, 36, 1, .001f, .090f}}});
        set(Sfx::Dry, {{{Air, 0, .28f, 3900, 3900, 6, .0005f, .008f}, {Air, 0, .14f, 1700, 1700, 5, .0005f, .010f}}});
        set(Sfx::Reload, {{{Air, 0, .26f, 2100, 1900, 5, .001f, .018f},
                           {Air, .28f, .20f, 1500, 1500, 4, .002f, .022f},
                           {Rumble, .28f, .30f, 700, 500, .8f, .001f, .020f},
                           {Air, .52f, .30f, 2900, 2600, 5, .001f, .016f},
                           {Air, .59f, .34f, 2300, 2100, 5, .001f, .022f}}});
        set(Sfx::Shell, {{{Tone, .32f, .035f, 4700, 4650, 1, .0005f, .035f},
                          {Tone, .43f, .024f, 5100, 5050, 1, .0005f, .030f},
                          {Tone, .49f, .014f, 4900, 4880, 1, .0005f, .025f}}});
        set(Sfx::Hit, {{{Air, 0, .60f, 2700, 1300, .7f, .0005f, .016f},
                        {Rumble, 0, .55f, 1000, 420, .7f, .001f, .030f},
                        {Air, .03f, .12f, 5200, 3800, .5f, .010f, .070f}}});
        set(Sfx::Zip, {{{Air, 0, .55f, 5600, 1700, 1.6f, .004f, .030f}, {Blast, 0, .5f, 0, 0, 1, 0, .0005f}}});
        set(Sfx::Door, {{{Air, 0, 0.8f, 1900, 1700, 4, .001f, .015f},
                         {Rumble, .26f, 3.04f, 420, 190, .8f, .001f, .050f},
                         {Tone, .26f, 0.55f, 96, 62, 1, .001f, .070f},
                         {Air, .262f, 0.8f, 1500, 1200, 2, .001f, .025f}}});
        set(Sfx::Pickup, {{{Tone, 0, .10f, 587, 587, 1, .004f, .070f},
                           {Tone, .06f, .12f, 880, 880, 1, .004f, .130f},
                           {Rumble, 0, .22f, 700, 400, .7f, .002f, .025f}}});
        set(Sfx::Cash, {{{Tone, 0, .07f, 1175, 1175, 1, .002f, .09f},
                         {Tone, .07f, .08f, 1568, 1568, 1, .002f, .16f},
                         {Air, 0, .10f, 5200, 4200, .8f, .004f, .05f},
                         {Air, .05f, .08f, 4300, 5200, .8f, .004f, .05f}}});
        // a kalimba-like phrase: open fifths, so it sits with any song on the radio
        set(Sfx::Done, {{{Tone, 0, .13f, 294, 294, 1, .003f, .30f},
                         {Tone, .11f, .13f, 440, 440, 1, .003f, .30f},
                         {Tone, .22f, .13f, 587, 587, 1, .003f, .35f},
                         {Tone, .33f, .15f, 880, 880, 1, .003f, .55f},
                         {Tone, .33f, .06f, 1762, 1762, 1, .002f, .20f}}});
        set(Sfx::Failed, {{{Tone, 0, .15f, 294, 294, 1, .004f, .22f},
                           {Tone, .16f, .15f, 247, 247, 1, .004f, .25f},
                           {Tone, .32f, .18f, 196, 194, 1, .004f, .50f}}});
        set(Sfx::Move, {{{Tone, 0, .030f, 720, 690, 1, .001f, .018f}, {Air, 0, .025f, 2600, 2400, 1, .001f, .008f}}});
        set(Sfx::Accept,
            {{{Tone, 0, .050f, 587, 587, 1, .002f, .05f}, {Tone, .045f, .055f, 880, 880, 1, .002f, .10f}}});
        set(Sfx::Splash,
            {{{Air, 0, .40f, 1100, 2400, .5f, .012f, .13f}, {Rumble, 0, .40f, 500, 260, .7f, .006f, .09f}}});
        // the crack, then the hills handing it on
        set(Sfx::Thunder, {{{Rumble, 0, 1.6f, 900, 120, .7f, .012f, .22f},
                            {Rumble, .10f, 2.2f, 240, 70, .7f, .10f, .75f},
                            {Rumble, .55f, 1.8f, 170, 60, .7f, .25f, 1.0f},
                            {Rumble, 1.25f, 1.3f, 130, 50, .7f, .35f, 1.3f}}});
        set(Sfx::Clatter, {{{Air, 0, .55f, 1500, 900, 2.2f, .001f, .030f},
                            {Air, .045f, .38f, 2100, 1300, 2.6f, .001f, .022f},
                            {Air, .10f, .26f, 1250, 900, 2.4f, .001f, .026f},
                            {Rumble, 0, .45f, 420, 200, .7f, .001f, .035f}}});
        set(Sfx::Bong, {{{Tone, 0, .30f, 196, 188, 1, .001f, .11f},
                         {Tone, 0, .16f, 431, 418, 1, .001f, .06f},
                         {Rumble, 0, .55f, 600, 220, .7f, .001f, .045f},
                         {Air, .07f, .20f, 1500, 900, 2, .001f, .03f}}});
        // a crackle with two notes of somebody's song in it, never quite tuned in
        set(Sfx::Static, {{{Air, 0, .30f, 2600, 2200, 1.4f, .002f, .020f},
                           {Air, .035f, .22f, 3900, 3000, 1.8f, .001f, .012f},
                           {Air, .07f, .26f, 1900, 1700, 2.2f, .003f, .045f},
                           {Tone, .03f, .10f, 880, 880, 1, .006f, .050f},
                           {Tone, .10f, .10f, 1175, 1175, 1, .006f, .080f},
                           {Air, .13f, .14f, 3100, 2700, 1.6f, .002f, .030f}}});
        return r;
    }();
    return all[size_t(s)];
}
/// Brings each to the loudness it should have beside the engine: its peak, close by, out of 1.
const float kLoud[] = {4.89f, 5.01f, 4.00f, 3.66f, 3.37f, 6.24f, 1.69f,  2.63f, 2.41f, 28.57f, 4.83f, 3.00f, 9.02f,
                       7.89f, 0.84f, 2.58f, 2.69f, 1.40f, 1.57f, 25.02f, 3.60f, 3.75f, 1.00f,  7.50f, 3.90f, 2.40f};
static_assert(std::size(kLoud) == size_t(Sfx::Count));
} // namespace
Foley::Foley(float rate) : R(rate) {
    street.make(R, .071f, 2600, .42f);
    vol.time(.05f, R);
}
void Foley::play(Sfx what, float size, float pan, float gap) {
    const unsigned i = in.load(std::memory_order_relaxed);
    if (i - out.load(std::memory_order_acquire) >= queue.size())
        return;
    queue[i % queue.size()] = {what, size, pan, gap};
    in.store(i + 1, std::memory_order_release);
}
void Foley::start(const Order& o) {
    const float near = 1 / (1 + o.gap * .09f), detune = 1 + .07f * dice(), louder = 1 + .15f * dice();
    for (const Layer& l : recipe(o.what)) {
        if (l.type == Silent)
            continue;
        Voice& v = voices[next];
        next = (next + 1) % voices.size();
        v = Voice{};
        v.type = l.type;
        // sound walks: a shot across the valley is seen first
        v.wait = l.wait * (1 + .06f * dice()) + o.gap / 343;
        const bool note = l.type == Tone && l.hz == l.to; // tuned things stay in tune
        v.amp = l.amp * kLoud[size_t(o.what)] * o.size * near * louder;
        v.hz = l.hz * (note ? 1 : detune);
        v.to = l.to * (note ? 1 : detune);
        v.rise = std::max(.0003f, l.rise);
        v.fall = l.fall * (1 + .12f * dice());
        v.pan = std::clamp(o.pan, -1.f, 1.f) * std::min(1.f, o.gap / 3);
        v.far = std::min(1.f, o.gap / 90);
        v.band.set(std::max(30.f, v.hz), l.q, R);
    }
}
void Foley::render(float* out2, int frames, float volume) {
    unsigned o = out.load(std::memory_order_relaxed);
    const unsigned end = in.load(std::memory_order_acquire);
    for (; o != end; ++o)
        start(queue[o % queue.size()]);
    out.store(o, std::memory_order_release);
    for (int f = 0; f < frames; ++f) {
        float l = 0, r = 0, room = 0;
        for (Voice& v : voices) {
            if (!v.type)
                continue;
            if (v.wait > 0) {
                v.wait -= 1 / R;
                continue;
            }
            const float a = v.age;
            v.age += 1 / R;
            if (a > v.rise + v.fall * 8) {
                v.type = Silent;
                continue;
            }
            const float up = std::min(1.f, a / v.rise), down = std::exp(-std::max(0.f, a - v.rise) / v.fall),
                        hz = v.to + (v.hz - v.to) * std::exp(-a / (v.fall * .7f + .002f));
            float x = 0;
            if (v.type == Tone) {
                v.phase += hz / R;
                v.phase -= std::floor(v.phase);
                x = std::sin(2 * kPi * v.phase) * up * down;
            } else if (v.type == Blast) {
                const float q = a / v.fall;
                x = (1 - q) * std::exp(-q) * std::min(1.f, a * 9000);
            } else {
                if ((int(a * R) & 15) == 0)
                    v.band.set(std::max(30.f, hz), v.type == Air ? 1 / v.band.k : .7f, R);
                x = (v.type == Air ? v.band.bp(n()) : v.band.lp(n())) * up * down;
            }
            x *= v.amp;
            const float dry = x * (1 - .6f * v.far);
            l += dry * (1 - .8f * std::max(0.f, v.pan));
            r += dry * (1 + .8f * std::min(0.f, v.pan));
            room += x;
        }
        float a, b;
        street(room * .5f, a, b);
        const float g = vol(volume) * .62f;
        out2[f * 2] = drive(out2[f * 2] + (l + a * .20f) * g);
        out2[f * 2 + 1] = drive(out2[f * 2 + 1] + (r + b * .20f) * g);
    }
}
