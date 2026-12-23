#include "render/crowd.hpp"
// The things on the pavement, close enough to be worth looking at. Each is a few blocks and tubes in its own frame.
namespace {
using Kind = Loose::Kind;
const V3 kPlastic[] = {{.42f, .035f, .025f}, {.03f, .13f, .36f}, {.50f, .33f, .03f}, {.045f, .24f, .10f}};
const V3 kFruit[] = {{.75f, .30f, .02f}, {.16f, .34f, .04f}, {.60f, .05f, .03f}, {.72f, .52f, .06f}};
/// A block with an underside too: these end up on their heads.
void solid(Builder& b, const Frame& f, V3 lo, V3 hi, V3 c) {
    b.block(f, lo, hi, c);
    b.face(f(lo.x, lo.y, lo.z), f(hi.x, lo.y, lo.z), f(hi.x, lo.y, hi.z), f(lo.x, lo.y, hi.z), c * .8f);
}
void crate(Builder& b, const Frame& f, V3 h) {
    const V3 wood{.27f, .15f, .065f}, dark{.12f, .065f, .03f};
    solid(b, f, {-h.x + .02f, -h.y, -h.z + .02f}, {h.x - .02f, h.y - .05f, h.z - .02f}, dark);
    for (int k = 0; k < 3; ++k) { // slats, with the dark showing between them
        const float y = -h.y + .015f + float(k) * .115f;
        solid(b, f, {-h.x, y, -h.z}, {h.x, y + .085f, h.z}, wood * (.85f + .15f * float(k)));
    }
}
void basket(Builder& b, const Frame& f, V3 h, unsigned look, bool near) {
    const V3 weave{.34f, .20f, .075f}, band = kPlastic[look & 3];
    const int n = near ? 9 : 6;
    b.tube(f(0, -h.y, 0), f(0, h.y * .55f, 0), h.x * .72f, h.x, weave, n);
    b.tube(f(0, -h.y * .15f, 0), f(0, h.y * .15f, 0), h.x * .90f, h.x * .96f, band, n);
    b.ball(f(0, h.y * .45f, 0), {h.x * .88f, h.y * .62f, h.x * .88f}, kFruit[(look >> 2) & 3] * .6f, n, 3);
    if (near)
        for (int k = 0; k < 6; ++k) {
            const float a = float(k) * 1.047f, r = k ? h.x * .52f : 0;
            b.ball(f(std::cos(a) * r, h.y * (k ? .82f : 1.06f), std::sin(a) * r), {.075f, .07f, .075f},
                   kFruit[(look >> 2) & 3], 6, 4);
        }
}
void chair(Builder& b, const Frame& f, V3 h, unsigned look) {
    const V3 c = kPlastic[look & 3] * 1.1f;
    const float seat = -h.y + .42f;
    solid(b, f, {-h.x, seat, -h.z}, {h.x, seat + .035f, h.z}, c);
    solid(b, f, {-h.x, h.y - .30f, h.z - .035f}, {h.x, h.y, h.z}, c);
    for (float x : {-1.f, 1.f}) {
        b.tube(f(x * (h.x - .02f), -h.y, -h.z + .02f), f(x * (h.x - .04f), seat, -h.z + .05f), .016f, .022f, c * .8f,
               4);
        b.tube(f(x * (h.x - .02f), -h.y, h.z), f(x * (h.x - .03f), h.y - .1f, h.z - .02f), .016f, .022f, c * .8f, 4);
        solid(b, f, {x * h.x - .02f, seat + .19f, -h.z + .04f}, {x * h.x + .02f, seat + .215f, h.z}, c * .9f);
    }
}
} // namespace
void drawLoose(const std::vector<Loose::Item>& items, const View& view, Shape& s) {
    Builder b{s};
    for (const Loose::Item& t : items) {
        const float far = len(t.pos - view.eye);
        if (far > (t.kind == Kind::Fruit || t.kind == Kind::Plank ? 45.f : 95.f) || !view.sees(t.pos, .8f))
            continue;
        const bool near = far < 28;
        const V3 h = Loose::half(t.kind);
        const Frame f{t.pos, t.q.rot({1, 0, 0}), t.q.rot({0, 1, 0}), t.q.rot({0, 0, 1})};
        const int n = near ? 9 : 6;
        switch (t.kind) {
        case Kind::Bin: {
            const V3 c = kPlastic[(t.look >> 1) & 3] * .55f;
            b.tube(f(0, -h.y, 0), f(0, h.y - .10f, 0), h.x * .80f, h.x * .96f, c, n);
            b.tube(f(0, h.y - .12f, 0), f(0, h.y - .05f, 0), h.x, h.x, c * 1.5f, n);
            b.ball(f(0, h.y - .06f, 0), {h.x * .92f, .06f, h.x * .92f}, c * 1.25f, n, 3);
            break;
        }
        case Kind::Crate:
            crate(b, f, h);
            break;
        case Kind::Chair:
            chair(b, f, h, t.look);
            break;
        case Kind::Cone:
            solid(b, f, {-h.x, -h.y, -h.z}, {h.x, -h.y + .035f, h.z}, {.05f, .04f, .04f});
            b.tube(f(0, -h.y + .03f, 0), f(0, -.04f, 0), .135f, .088f, {.75f, .13f, .02f}, n);
            b.tube(f(0, -.04f, 0), f(0, .10f, 0), .090f, .062f, {.80f, .78f, .72f}, n);
            b.tube(f(0, .10f, 0), f(0, h.y, 0), .062f, .024f, {.75f, .13f, .02f}, n);
            break;
        case Kind::Basket:
            basket(b, f, h, t.look, near);
            break;
        case Kind::Can: { // a jerrycan
            const V3 c = t.look & 4 ? V3{.55f, .38f, .03f} : V3{.03f, .12f, .30f};
            solid(b, f, {-h.x, -h.y, -h.z}, {h.x, h.y - .10f, h.z}, c);
            solid(b, f, {-h.x * .8f, h.y - .10f, -h.z}, {h.x * .8f, h.y - .05f, .02f}, c * .85f);
            solid(b, f, {-.018f, h.y - .035f, -h.z + .02f}, {.018f, h.y, .04f}, c * .7f);
            b.tube(f(0, h.y - .10f, h.z - .06f), f(0, h.y - .01f, h.z - .03f), .032f, .032f, {.55f, .05f, .03f}, 6);
            break;
        }
        case Kind::Tyre: {
            const V3 rubber{.022f, .020f, .022f};
            for (int k = 0; k < 2 * n; ++k) { // a ring of short fat pieces
                const float a = 3.14159265f * float(k) / float(n), c = 3.14159265f * float(k + 1) / float(n);
                b.tube(f(std::cos(a) * .22f, 0, std::sin(a) * .22f), f(std::cos(c) * .22f, 0, std::sin(c) * .22f), .09f,
                       .09f, rubber * (k & 1 ? 1.f : 1.5f), 5);
            }
            break;
        }
        case Kind::Box:
            solid(b, f, {-h.x, -h.y, -h.z}, {h.x, h.y, h.z}, {.36f, .23f, .12f});
            solid(b, f, {-h.x - .002f, -h.y - .002f, -.028f}, {h.x + .002f, h.y + .002f, .028f}, {.52f, .39f, .22f});
            break;
        case Kind::Fruit:
            b.ball(t.pos, h, kFruit[(t.look >> 2) & 3], near ? 7 : 5, near ? 5 : 3);
            break;
        case Kind::Plank:
            solid(b, f, {-h.x, -h.y, -h.z}, {h.x, h.y, h.z}, {.30f, .17f, .07f});
            break;
        case Kind::Count:
            break;
        }
    }
}
