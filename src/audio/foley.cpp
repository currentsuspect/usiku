#include "audio/foley.hpp"
using namespace asnd;
namespace {
float mixed(float a, float b, float k) {
    return a + (b - a) * std::min(1.f, std::max(0.f, k));
}
// a falling note, a band of noise, dull noise, a pressure wave, and grit: many small stones, each its own click
enum Type { Silent, Tone, Air, Rumble, Blast, Grit };
struct Layer {
    Type type = Silent;
    float wait = 0, amp = 0, hz = 0, to = 0, q = 1, rise = 0, fall = 0; // times in seconds; blast: fall is its push
    float grain = 0;                                                    // grit: how many stones a second
};
using Recipe = std::array<Layer, 8>;
const Recipe& recipe(Sfx s) {
    static const std::array<Recipe, size_t(Sfx::Count)> all = [] {
        std::array<Recipe, size_t(Sfx::Count)> r{};
        auto set = [&](Sfx k, Recipe v) { r[size_t(k)] = v; };
        // A step is weight first: a dull knock you feel more than hear. Then the heel's edge, then the sole rolling
        // down over whatever lies there, which is not a hiss but a great many small stones, and the toe leaving.
        set(Sfx::StepHard, {{{Rumble, 0, 1.50f, 290, 130, .7f, .0015f, .020f},
                             {Air, 0, .70f, 560, 380, 1.1f, .0010f, .014f},
                             {Air, .001f, .035f, 2100, 1500, .8f, .0008f, .005f},
                             {Grit, .012f, .50f, 2300, 1700, .8f, .020f, .030f, 900},
                             {Rumble, .095f, .55f, 240, 130, .7f, .006f, .020f},
                             {Grit, .100f, .42f, 3000, 2300, .8f, .012f, .028f, 700}}});
        set(Sfx::StepSoft, {{{Rumble, 0, 1.70f, 170, 80, .7f, .004f, .030f},
                             {Rumble, .004f, .30f, 520, 300, .7f, .006f, .022f},
                             {Grit, .006f, .95f, 1300, 900, .7f, .016f, .040f, 1500},
                             {Rumble, .100f, .60f, 230, 120, .7f, .010f, .028f},
                             {Grit, .105f, .60f, 1700, 1200, .7f, .018f, .034f, 1100}}});
        set(Sfx::StepGrass, {{{Rumble, 0, 1.40f, 140, 75, .7f, .006f, .032f},
                              {Air, .002f, .060f, 1900, 1400, .5f, .030f, .040f},
                              {Grit, .010f, .42f, 3600, 2600, .6f, .030f, .040f, 2600},
                              {Air, .110f, .038f, 2600, 3400, .5f, .035f, .035f},
                              {Rumble, .105f, .45f, 190, 110, .7f, .010f, .025f}}});
        set(Sfx::StepSand, {{{Rumble, 0, 1.20f, 130, 70, .7f, .008f, .035f},
                             {Grit, .004f, 1.0f, 1900, 1300, .6f, .022f, .050f, 4200},
                             {Air, .010f, .045f, 900, 650, .5f, .030f, .045f},
                             {Grit, .110f, .70f, 2300, 1700, .6f, .024f, .045f, 3200}}});
        set(Sfx::Swing,
            {{{Air, 0, .22f, 380, 1100, 1.1f, .050f, .045f}, {Air, .03f, .08f, 2400, 1500, .7f, .04f, .04f}}});
        set(Sfx::Grunt, {{{Tone, 0, .10f, 168, 104, 1, .015f, .075f},
                          {Air, 0, .22f, 620, 470, 5, .015f, .075f},
                          {Air, 0, .12f, 1250, 980, 6, .015f, .060f}}});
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
        set(Sfx::Zip, {{{Air, 0, .55f, 5600, 1700, 1.6f, .004f, .030f}, {Blast, 0, .5f, 0, 0, 1, 0, .0005f}}});
        // Handle, then the lock lets go, then the hinge takes the weight
        set(Sfx::Latch, {{{Air, 0, .5f, 1300, 1150, 3, .001f, .009f},
                          {Air, .060f, 1.0f, 2100, 1800, 2.5f, .0006f, .008f},
                          {Rumble, .061f, 0.9f, 520, 260, .7f, .001f, .018f},
                          {Tone, .061f, .07f, 415, 410, 1, .0008f, .022f},
                          {Air, .075f, .5f, 3000, 2700, 2, .0006f, .006f},
                          {Air, .13f, .025f, 520, 700, 5, .08f, .08f}}});
        // A sheet of steel with air behind it meets rubber, then the lock drops in, and the panel rings for a moment
        set(Sfx::Door, {{{Rumble, 0, 5.2f, 175, 70, .7f, .0025f, .052f},
                         {Tone, 0, .34f, 88, 58, 1, .002f, .055f},
                         {Rumble, .001f, 3.6f, 760, 380, .7f, .0015f, .020f},
                         {Tone, .002f, .16f, 236, 232, 1, .001f, .050f},
                         {Tone, .002f, .11f, 391, 386, 1, .001f, .036f},
                         {Air, .011f, 1.5f, 1700, 1400, 2, .0006f, .009f},
                         {Air, .019f, .8f, 2800, 2400, 2.5f, .0006f, .006f},
                         {Grit, .030f, .8f, 1500, 1100, .8f, .004f, .040f, 260}}});
        set(Sfx::Seat, {{{Rumble, 0, 1.6f, 190, 95, .7f, .020f, .050f},
                         {Air, 0, .055f, 950, 600, .6f, .040f, .060f},
                         {Grit, .020f, .30f, 1500, 1000, .7f, .040f, .070f, 700},
                         {Tone, .055f, .020f, 330, 285, 1, .012f, .030f},
                         {Air, .16f, .030f, 1300, 800, .6f, .050f, .050f}}});
        // Thin steel on thin steel, none of it in tune with the rest, then the lot of it landing in a palm
        set(Sfx::Keys, {{{Tone, 0, .10f, 4310, 4290, 1, .0004f, .050f},
                         {Tone, .012f, .08f, 5870, 5850, 1, .0004f, .036f},
                         {Air, .001f, .16f, 7200, 6400, 2.5f, .0005f, .010f},
                         {Tone, .046f, .07f, 6740, 6720, 1, .0004f, .030f},
                         {Air, .047f, .13f, 5600, 5200, 3, .0005f, .012f},
                         {Rumble, .052f, .55f, 420, 220, .7f, .002f, .016f},
                         {Tone, .094f, .045f, 5120, 5100, 1, .0004f, .024f},
                         {Grit, .070f, .30f, 5200, 4200, 1.2f, .010f, .040f, 420}}});
        // Plastic along plastic, the spring gives, it drops on to the reels, and a second later the motor takes up the
        // slack
        set(Sfx::Cassette, {{{Grit, 0, .55f, 2100, 1500, .8f, .050f, .060f, 900},
                             {Rumble, .24f, 2.0f, 360, 170, .7f, .0012f, .024f},
                             {Air, .241f, .9f, 2300, 1900, 2.2f, .0006f, .010f},
                             {Tone, .242f, .06f, 640, 628, 1, .0006f, .020f},
                             {Rumble, .36f, 1.1f, 520, 240, .7f, .001f, .016f},
                             {Air, .361f, .5f, 3200, 2800, 2.5f, .0005f, .006f},
                             {Tone, .75f, .016f, 118, 131, 1, .16f, .16f}}});
        set(Sfx::Tick, {{{Tone, 0, .10f, 5260, 5180, 1, .0003f, .006f},
                         {Tone, .0002f, .05f, 3310, 3290, 1, .0003f, .010f},
                         {Air, 0, .22f, 4300, 3900, 4, .0003f, .003f}}});
        // A pawl over the teeth of its ratchet, slower as the cable takes the strain
        set(Sfx::Handbrake, {{{Air, 0, .55f, 1900, 1800, 3, .0006f, .006f},
                              {Air, .038f, .62f, 1980, 1850, 3, .0006f, .006f},
                              {Air, .080f, .70f, 2060, 1900, 3, .0006f, .006f},
                              {Air, .128f, .78f, 2150, 1950, 3, .0006f, .007f},
                              {Air, .186f, .90f, 2240, 2000, 3, .0006f, .008f},
                              {Rumble, .186f, .9f, 420, 210, .7f, .001f, .018f},
                              {Tone, .150f, .012f, 196, 214, 1, .040f, .030f}}});
        // A crate: the boards take the strain, something shifts inside, and it is off the ground
        set(Sfx::Pickup, {{{Rumble, 0, 1.5f, 260, 130, .7f, .004f, .040f},
                           {Tone, .002f, .10f, 243, 236, 1, .002f, .030f},
                           {Tone, .004f, .06f, 411, 402, 1, .002f, .022f},
                           {Grit, .010f, .9f, 1500, 1000, .8f, .030f, .060f, 420},
                           {Rumble, .15f, .9f, 420, 210, .7f, .003f, .028f},
                           {Air, .16f, .10f, 1300, 1700, 2, .040f, .050f}}});
        // Notes counted off with a thumb, and two coins
        set(Sfx::Cash, {{{Air, 0, .26f, 2400, 3900, .8f, .012f, .018f},
                         {Air, .075f, .30f, 2600, 4200, .8f, .012f, .018f},
                         {Air, .145f, .34f, 2300, 4500, .8f, .012f, .024f},
                         {Grit, .010f, .50f, 4200, 3600, .8f, .050f, .070f, 900},
                         {Tone, .20f, .050f, 3140, 3130, 1, .0006f, .050f},
                         {Tone, .245f, .040f, 3730, 3720, 1, .0006f, .070f}}});
        // a kalimba-like phrase: open fifths, so it sits with any song on the radio
        set(Sfx::Done, {{{Tone, 0, .13f, 294, 294, 1, .003f, .30f},
                         {Tone, .11f, .13f, 440, 440, 1, .003f, .30f},
                         {Tone, .22f, .13f, 587, 587, 1, .003f, .35f},
                         {Tone, .33f, .15f, 880, 880, 1, .003f, .55f},
                         {Tone, .33f, .06f, 1762, 1762, 1, .002f, .20f}}});
        set(Sfx::Failed, {{{Tone, 0, .15f, 294, 294, 1, .004f, .22f},
                           {Tone, .16f, .15f, 247, 247, 1, .004f, .25f},
                           {Tone, .32f, .18f, 196, 194, 1, .004f, .50f}}});
        // A brush, dry, flicked once over rough paper
        set(Sfx::Move, {{{Air, 0, .10f, 1500, 3400, .7f, .010f, .014f},
                         {Grit, .003f, .22f, 3100, 2300, .8f, .008f, .018f, 1800}}});
        // A stamp: the pad, the table under it, and the ink letting go
        set(Sfx::Accept, {{{Rumble, 0, 1.3f, 300, 120, .7f, .0015f, .026f},
                           {Air, 0, .16f, 1250, 800, .8f, .001f, .010f},
                           {Tone, .001f, .07f, 147, 138, 1, .002f, .040f},
                           {Air, .060f, .06f, 1900, 3300, 1.2f, .014f, .016f}}});
        set(Sfx::Splash,
            {{{Air, 0, .40f, 1100, 2400, .5f, .012f, .13f}, {Rumble, 0, .40f, 500, 260, .7f, .006f, .09f}}});
        set(Sfx::Pass,
            {{{Air, 0, .34f, 1500, 520, .7f, .045f, .050f}, {Rumble, .012f, .60f, 520, 210, .7f, .040f, .070f}}});
        // the crack, then the hills handing it on
        set(Sfx::Thunder, {{{Rumble, 0, 1.6f, 900, 120, .7f, .012f, .22f},
                            {Rumble, .10f, 2.2f, 240, 70, .7f, .10f, .75f},
                            {Rumble, .55f, 1.8f, 170, 60, .7f, .25f, 1.0f},
                            {Rumble, 1.25f, 1.3f, 130, 50, .7f, .35f, 1.3f}}});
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
const float kLoud[] = {1.9f,  1.6f,  4.00f, 6.24f, 0.60f, 0.45f, 8.50f, 4.83f, 3.00f, 5.20f,
                       0.84f, 2.58f, 1.70f, 1.40f, 1.57f, 5.0f,  7.5f,  3.75f, 3.0f,  1.00f,
                       2.40f, 1.6f,  1.0f,  1.1f,  1.5f,  1.6f,  1.6f,  1.0f,  1.0f};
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
    const bool step =
        o.what == Sfx::StepHard || o.what == Sfx::StepSoft || o.what == Sfx::StepGrass || o.what == Sfx::StepSand;
    // Walking, the foot rolls from heel to toe; running it comes down almost whole. No two steps weigh the same, and
    // nobody's left foot is their right.
    const float roll = step ? mixed(1.12f, .28f, (o.size - .35f) * 1.9f) : 1, foot = step && (left = !left) ? .93f : 1;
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
        v.wait += l.wait * (roll - 1);
        v.grain = l.grain * (1 + .3f * dice()) / R;
        v.amp = (step ? 1 + .30f * dice() : 1) * l.amp * kLoud[size_t(o.what)] * o.size * near * louder;
        v.hz = l.hz * (note ? 1 : detune * foot);
        v.to = l.to * (note ? 1 : detune * foot);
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
                    v.band.set(std::max(30.f, hz), v.type == Rumble ? .7f : 1 / v.band.k, R);
                if (v.type == Grit) { // most of the time nothing, now and then a stone, big or small
                    const float a1 = .5f + .5f * n(), size = n();
                    x = v.band.bp(a1 < v.grain ? size * size * size * 2.6f : 0) * up * down;
                } else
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
