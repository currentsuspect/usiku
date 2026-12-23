// Chiriku, the finch, and also anybody who never stops talking: Wanjiku's. Low, two doors, a long roof. One door, the
// lights over the screen and the rail at the back are off her uncle's matatu. Paint and glass are the shader's (FINCH).
#include "render/curves.hpp"
using namespace curves;
namespace {
const std::vector<Row> kBody = {
    {-1.98f, .66f, .27f, .46f, .55f}, {-1.90f, .76f, .20f, .55f, .645f}, {-1.45f, .835f, .15f, .655f, .755f},
    {-.85f, .835f, .14f, .70f, .80f}, {.2f, .83f, .14f, .74f, .84f},     {1.0f, .86f, .16f, .80f, .90f},
    {1.62f, .84f, .22f, .85f, .95f},  {1.88f, .78f, .33f, .87f, .97f},   {1.93f, .74f, .38f, .86f, .96f}};
const std::vector<Row> kHouse = {{-.86f, .68f, .55f, .80f, 0},   {-.36f, .70f, .565f, 1.06f, 0},
                                 {.02f, .705f, .57f, 1.205f, 0}, {.55f, .70f, .565f, 1.235f, 0},
                                 {1.15f, .69f, .55f, 1.205f, 0}, {1.66f, .67f, .53f, 1.13f, 0},
                                 {1.86f, .66f, .52f, .985f, 0}};
const V3 kCopper{.62f, .235f, .085f}, kDark{.016f, .016f, .018f}, kChrome{.42f, .40f, .36f};
} // namespace
Shape chirikuBody() {
    Shape s;
    Builder b{s};
    const Frame f;
    const V3 lamp{1.9f, 1.6f, 1.1f}, yellow{1.7f, 1.05f, .25f}, red{1.f, .035f, .02f}, amber{1.3f, .5f, .06f},
        pink{.80f, .075f, .30f};
    shell(b, kBody, kHouse);
    auto box = [&](V3 lo, V3 hi, V3 c, float k) {
        b.block(f, {std::min(lo.x, hi.x), lo.y, lo.z}, {std::max(lo.x, hi.x), hi.y, hi.z}, c, k);
    };
    for (float e : {-1.f, 1.f}) {
        for (float x : {.385f, .57f}) { // four round eyes in a copper beak
            const bool out = x > .5f;
            b.tube({e * x, .50f, -1.95f}, {e * x, .50f, -2.045f}, .083f, .080f, kCopper, 16, kind::Metal);
            b.ball({e * x, .50f, -2.040f}, {out ? .070f : .060f, out ? .070f : .060f, .024f}, out ? lamp : yellow, 12,
                   6, kind::Lit);
        }
        box({e * .752f, .60f, .42f}, {e * .845f, .625f, .56f}, kChrome, kind::Metal);
        for (int i = 0; i < 3; ++i) // three feathers of light each side
            box({e * (.47f + .095f * float(i)), .60f, 1.945f},
                {e * (.525f + .095f * float(i)), .87f - .05f * float(i), 1.985f}, i == 2 ? amber : red, kind::Lit);
        b.tube({e * .13f, .27f, 1.75f}, {e * .13f, .275f, 2.07f}, .050f, .055f, kCopper, 12, kind::Metal);
        b.tube({e * .72f, .87f, -.36f}, {e * .83f, .90f, -.36f}, .014f, .012f, kDark, 5, kind::Matt);
        b.ball({e * .88f, .915f, -.36f}, {.075f, .052f, .045f}, pink, 9, 6, kind::Gloss);
    }
    b.tube({-.68f, .50f, -1.985f}, {.68f, .50f, -1.985f}, .030f, .030f, kCopper, 9, kind::Metal);
    for (int i = 0; i < 4; ++i)
        box({-.27f, .335f + .038f * float(i), -2.035f}, {.27f, .348f + .038f * float(i), -1.98f}, kDark, kind::Matt);
    box({-.66f, .235f, -2.045f}, {.66f, .275f, -1.90f}, kDark, kind::Matt);
    for (int i = -2; i <= 2; ++i)
        b.ball({.19f * float(i), 1.225f - .005f * float(i * i), .03f}, {.060f, .040f, .045f},
               i & 1 ? V3{1.5f, .20f, .75f} : V3{1.4f, .75f, .10f}, 10, 6, kind::Lit);
    box({-.55f, 1.120f, 1.62f}, {.55f, 1.150f, 1.93f}, pink, kind::Gloss); // the tail
    const V3 rail[] = {{-.70f, .74f, 1.97f}, {-.72f, .80f, 2.02f}, {-.60f, 1.06f, 1.97f}, {-.56f, 1.11f, 1.88f}};
    for (int i = 0; i < 3; ++i) // bent out, so that a hand fits behind it
        b.tube(rail[i], rail[i + 1], .017f, .017f, kChrome, 8, kind::Metal);
    box({-.60f, .30f, 1.94f}, {.60f, .42f, 1.985f}, kDark, kind::Matt);
    box({-.24f, .44f, -2.065f}, {.24f, .54f, -2.045f}, {.62f, .60f, .55f}, kind::Plain);
    box({-.24f, .44f, 1.970f}, {.24f, .54f, 1.990f}, {.70f, .50f, .05f}, kind::Plain);
    for (Vtx& v : s.v)
        v.p.y -= .48f;
    return s;
}
Shape chirikuWheel(const CarSpec& spec) { // eight copper spokes
    Shape s;
    Builder b{s};
    const float R = spec.radius, W = .105f, lip = R * .70f;
    b.tube({-W, 0, 0}, {W, 0, 0}, R, R, {.022f, .021f, .022f}, 26, kind::Matt);
    auto disc = [&](float x, float r0, float r1, V3 c, float k, float dish) {
        for (int i = 0; i < 26; ++i) {
            const float a = 6.2831853f * float(i) / 26, q = 6.2831853f * float(i + 1) / 26;
            auto p = [&](float t, float r, float out) { return V3{out, std::cos(t) * r, std::sin(t) * r}; };
            b.face(p(a, r0, x), p(a, r1, x + dish), p(q, r1, x + dish), p(q, r0, x), c, k);
        }
    };
    disc(-W, .001f, R, {.013f, .013f, .013f}, kind::Matt, 0);
    disc(W + .002f, .001f, R, {.026f, .025f, .026f}, kind::Matt, 0);
    disc(W + .004f, R * .05f, lip, {.010f, .010f, .011f}, kind::Matt, 0);
    disc(W + .010f, lip * .94f, lip * 1.06f, kCopper * 1.1f, kind::Gloss, .008f);
    for (int i = 0; i < 8; ++i) {
        const float a = .7853982f * float(i), w = .024f;
        const V3 o{0, std::cos(a), std::sin(a)}, side{0, -std::sin(a), std::cos(a)},
            in = V3{W + .022f, 0, 0} + o * (R * .10f), out = V3{W + .014f, 0, 0} + o * lip;
        b.face(in - side * w, out - side * (w * .8f), out + side * (w * .8f), in + side * w, kCopper, kind::Gloss);
    }
    b.ball({W + .014f, 0, 0}, {.022f, R * .13f, R * .13f}, kCopper * .8f, 10, 6, kind::Gloss);
    return s;
}
