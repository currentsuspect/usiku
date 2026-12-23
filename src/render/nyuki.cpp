// Nyuki, the bee: a short tall car with a rack on its roof. The paint, the stripes and where the glass is are worked
// out by the shader (kCarF, PLAIN); this is only its shape. Heights here are from the road.
#include "render/curves.hpp"
using namespace curves;
namespace {
const std::vector<Row> kBody = { // z, half, floor, belt, top
    {-1.66f, .60f, .30f, .56f, .66f}, {-1.60f, .69f, .24f, .64f, .75f}, {-1.25f, .735f, .19f, .70f, .84f},
    {-.72f, .745f, .18f, .75f, .90f}, {.4f, .75f, .18f, .78f, .92f},    {1.2f, .745f, .20f, .80f, .93f},
    {1.60f, .71f, .27f, .79f, .92f},  {1.66f, .66f, .32f, .74f, .88f}};
const std::vector<Row> kHouse = { // z, foot half, roof half, height
    {-.88f, .64f, .55f, .90f, 0},  {-.40f, .65f, .57f, 1.24f, 0}, {-.10f, .655f, .58f, 1.36f, 0},
    {.6f, .655f, .58f, 1.385f, 0}, {1.18f, .65f, .56f, 1.34f, 0}, {1.45f, .64f, .54f, 1.18f, 0},
    {1.62f, .62f, .52f, .92f, 0}};
} // namespace
Shape nyukiBody() {
    Shape s;
    Builder b{s};
    const Frame f;
    const V3 black{.016f, .016f, .018f}, chrome{.42f, .40f, .36f}, lamp{1.9f, 1.6f, 1.1f}, red{1.f, .035f, .02f},
        amber{1.3f, .5f, .06f};
    shell(b, kBody, kHouse);
    auto round = [&](V3 p, float r, float way, V3 c) {
        b.ball(p + V3{0, 0, way * .012f}, {r, r, .03f}, c, 14, 6, kind::Lit);
    };
    for (float e : {-1.f, 1.f}) {
        round({e * .47f, .615f, -1.655f}, .104f, -1, lamp);
        b.tube({e * .47f, .615f, -1.62f}, {e * .47f, .615f, -1.668f}, .128f, .122f, chrome, 18, kind::Metal);
        auto box = [&](V3 lo, V3 hi, V3 c, float k) {
            b.block(f, {std::min(e * lo.x, e * hi.x), lo.y, lo.z}, {std::max(e * lo.x, e * hi.x), hi.y, hi.z}, c, k);
        };
        box({.60f, .60f, 1.655f}, {.70f, .80f, 1.70f}, red, kind::Lit);
        box({.60f, .80f, 1.655f}, {.70f, .86f, 1.70f}, amber, kind::Lit);
        box({.744f, .70f, .22f}, {.765f, .725f, .38f}, chrome, kind::Metal);
        b.tube({e * .66f, .94f, -.46f}, {e * .77f, .97f, -.46f}, .014f, .012f, black, 5, kind::Matt);
        b.ball({e * .82f, .985f, -.46f}, {.075f, .052f, .045f}, chrome * .8f, 9, 6, kind::Gloss);
        b.tube({e * .52f, 1.45f, -.10f}, {e * .52f, 1.45f, .92f}, .014f, .014f, black, 5, kind::Matt);
    }
    for (int i = 0; i < 4; ++i)
        b.block(f, {-.32f, .545f + .04f * float(i), -1.72f}, {.32f, .560f + .04f * float(i), -1.66f}, black,
                kind::Matt);
    b.tube({-.72f, .36f, -1.70f}, {.72f, .36f, -1.70f}, .045f, .045f, chrome, 9, kind::Metal);
    b.tube({-.72f, .38f, 1.73f}, {.72f, .38f, 1.73f}, .045f, .045f, chrome, 9, kind::Metal);
    b.block(f, {-.24f, .40f, -1.765f}, {.24f, .50f, -1.745f}, {.62f, .60f, .55f}, kind::Plain);
    b.block(f, {-.24f, .44f, 1.725f}, {.24f, .54f, 1.745f}, {.70f, .50f, .05f}, kind::Plain);
    b.tube({.40f, .25f, 1.5f}, {.40f, .25f, 1.80f}, .024f, .024f, chrome, 8, kind::Metal);
    for (float z : {-.05f, .85f}) // the rack, and what it always carries
        b.tube({-.58f, 1.45f, z}, {.58f, 1.45f, z}, .014f, .014f, black, 5, kind::Matt);
    b.tube({.08f, 1.455f, .42f}, {.08f, 1.56f, .42f}, .24f, .24f, {.024f, .024f, .026f}, 18, kind::Matt);
    b.tube({.08f, 1.455f, .42f}, {.08f, 1.575f, .42f}, .19f, .19f, {.30f, .28f, .25f}, 18, kind::Matt);
    b.ball({.08f, 1.572f, .42f}, {.21f, .014f, .21f}, {.05f, .05f, .05f}, 14, 4, kind::Gloss);
    b.ball({.08f, 1.580f, .42f}, {.15f, .016f, .15f}, {.34f, .31f, .28f}, 14, 4, kind::Gloss);
    for (Vtx& v : s.v)
        v.p.y -= .48f;
    return s;
}
Shape nyukiWheel(const CarSpec& spec) { // axle along x, outer face at +x: pressed steel, painted once
    Shape s;
    Builder b{s};
    const float R = spec.radius, W = .082f;
    const V3 rubber{.022f, .021f, .022f}, metal{.46f, .43f, .38f};
    b.tube({-W, 0, 0}, {W, 0, 0}, R, R, rubber, 26, kind::Matt);
    auto disc = [&](float x, float r0, float r1, V3 c, float k, float dish) {
        for (int i = 0; i < 26; ++i) {
            const float a = 6.2831853f * float(i) / 26, q = 6.2831853f * float(i + 1) / 26;
            auto p = [&](float t, float r, float out) { return V3{out, std::cos(t) * r, std::sin(t) * r}; };
            b.face(p(a, r0, x), p(a, r1, x + dish), p(q, r1, x + dish), p(q, r0, x), c, k);
        }
    };
    disc(-W, .001f, R, rubber * .6f, kind::Matt, 0);
    disc(W + .002f, R * .68f, R, rubber, kind::Matt, 0);
    disc(W - .010f, R * .10f, R * .70f, metal, kind::Gloss, .014f);
    for (int i = 0; i < 8; ++i) {
        const float a = .7854f * float(i);
        b.ball({W, std::cos(a) * R * .48f, std::sin(a) * R * .48f}, {.006f, .022f, .022f}, {.016f, .016f, .018f}, 7, 5,
               kind::Matt);
    }
    b.ball({W, 0, 0}, {.028f, R * .20f, R * .20f}, metal * 1.2f, 10, 6, kind::Gloss);
    return s;
}
