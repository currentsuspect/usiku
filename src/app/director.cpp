#include "app/director.hpp"
namespace {
constexpr float kRadian = .0174533f;
View between(const View& a, const View& b, float k, float aspect) {
    k = k * k * (3 - 2 * k);
    return View(mix(a.eye, b.eye, k), norm(mix(a.dir, b.dir, k)), {0, 1, 0}, 2 * std::atan(mix(a.tanY, b.tanY, k)),
                aspect, .10f, 5200);
}
V3 flat(V3 v) {
    return norm(V3{v.x, 0, v.z});
}
} // namespace
View Director::look(const Game& g, V3 eye, V3 at, float degrees, float aspect) const {
    // A wall or a car in the way: come forward until there is none
    eye = at + (eye - at) * std::max(.2f, g.foot.folk.sight(at, eye, .10f));
    eye.y = std::max(eye.y, g.world.height(eye.x, eye.z) + .25f);
    const float w = degrees / 40 * .0042f; // a hand is never quite still
    const V3 sway{(std::sin(time * .83f) + .5f * std::sin(time * 1.9f + 1)) * w,
                  (std::sin(time * 1.07f + 2) + .4f * std::sin(time * 2.3f)) * w, std::sin(time * .71f + 4) * w};
    return View(eye, norm(at - eye) + sway, {0, 1, 0}, degrees * kRadian, aspect, .10f, 5200);
}
View Director::talk(const Game& g, float aspect) {
    const Talk& t = g.talk;
    const V3 me = g.foot.folk.me().pos, them = t.them, mid = (me + them) * .5f, a = flat(them - me);
    const V3 n = V3{-a.z, 0, a.x} * side;
    const float slow = held / (held + 7), my = 1.60f, their = 1.55f; // slow: every picture closes in, ever slower
    auto up = [](float y) { return V3{0, y, 0}; };
    switch (t.shot()) {
    case Shot::Them: // over your shoulder
        return look(g, me - a * (.62f - .22f * slow) + n * .56f + up(1.63f), them + up(their - .10f) - n * .02f, 31,
                    aspect);
    case Shot::Me:
        return look(g, them + a * (.62f - .22f * slow) + n * .56f + up(1.60f), me + up(my - .10f) - n * .02f, 31,
                    aspect);
    case Shot::Close:
        return look(g, them - a * (1.02f - .16f * slow) + n * (.46f - .10f * slow) + up(their + .02f),
                    them + up(their - .03f) + n * .07f, 27, aspect);
    case Shot::Hands:
        return look(g, mid + n * (.90f - .20f * slow) - a * .22f + up(1.36f), mid + up(1.13f) + a * .02f, 30, aspect);
    case Shot::Car: {
        const V3 c = flat(g.car.pos - mid), r{-c.z, 0, c.x};
        const float s = dot(r, n) > 0 ? 1.f : -1.f;
        return look(g, mid - c * (1.7f - .5f * slow) + r * (s * (1.25f + .35f * slow)) + up(1.70f),
                    g.car.pos + up(.25f), 38, aspect);
    }
    case Shot::Wide:
        return look(g, mid + n * (3.4f + 1.6f * slow) - a * (1.6f + slow) + up(1.75f + 1.0f * slow), mid + up(1.05f),
                    40, aspect);
    case Shot::Both:
        break;
    }
    return look(g, mid + n * (2.30f - .45f * slow) - a * (.55f - .40f * slow) + up(1.48f), mid + up(1.26f), 36, aspect);
}
/// Her garage from over the road, then the car inside it, then two people under the edge of the roof.
View Director::arrive(const Game& g, float aspect) const {
    const float t = g.first.age;
    const Bay& b = g.world.bay;
    const V3 door = g.talk.them, me = g.foot.folk.me().pos, out = flat(me - door), c = g.car.pos, f = flat(g.car.fwd()),
             left = flat(b.x) * -1.f;
    auto up = [](float y) { return V3{0, y, 0}; };
    if (t < 5.2f) {
        const float k = smooth(0, 5.2f, t);
        return look(g, b.at(mix(-19, -9, k), mix(23, 17, k)) + up(mix(7.5f, 2.6f, k)),
                    b.at(mix(3, .5f, k), 7) + up(mix(4.2f, 3.1f, k)), 50, aspect);
    }
    if (t < 9.3f) { // along the side of it, from the lamps to the roof
        const float k = smooth(5.0f, 9.6f, t);
        return look(g, c + left * mix(2.7f, 2.9f, k) + f * mix(3.4f, -.9f, k) + up(mix(-.05f, 1.25f, k)),
                    c + f * mix(1.3f, -.35f, k) + up(mix(.0f, .55f, k)), 40, aspect);
    }
    const float k = smooth(9.0f, 14.5f, t);
    const V3 mid = (door + me) * .5f;
    return look(g, mid + out * mix(4.6f, 2.0f, k) - left * mix(2.6f, 1.9f, k) + up(mix(1.9f, 1.52f, k)),
                mid + up(1.28f), 38, aspect);
}
int Director::part(const Night& n) {
    const float on = n.age - Night::kStir - Night::kDark;
    return on < 0 ? 0 : on < 4.6f ? 1 : on < 9 ? 2 : 3;
}
/// In the dark behind you; then low in front of it, looking into its lamps; the dial, through the windscreen; and
/// both of you from further off, for when it stops.
View Director::alone(const Game& g, float aspect) const {
    const V3 me = g.foot.folk.me().pos, c = g.car.pos, f = flat(g.car.fwd()), r{-f.z, 0, f.x}, to = flat(c - me),
             n{-to.z, 0, to.x};
    const float slow = held / (held + 7), s = dot(me - c, r) > 0 ? -1.f : 1.f; // across the car from you
    auto up = [](float y) { return V3{0, y, 0}; };
    switch (part(g.first)) {
    case 0:
        return look(g, me - to * (1.9f - .3f * slow) + n * .55f + up(1.72f), c + up(.12f), 38, aspect);
    case 1:
        return look(g, c + f * (5.2f - 1.2f * slow) + r * (s * 1.5f) + up(.05f), c + f * 1.2f + up(.10f), 34, aspect);
    case 2:
        return look(g, c + f * (2.7f - .5f * slow) + r * (s * .85f) + up(1.05f), c + f * .3f + up(.38f), 34, aspect);
    default:
        return look(g, me - to * (2.6f + .5f * slow) - n * .9f + up(1.62f), mix(c, me, .3f) + up(.30f), 38, aspect);
    }
}
View Director::frame(const Game& g, const View& play, float real, float aspect) {
    const bool on = g.held() && g.first.beat != Night::Beat::Page;
    time += real;
    in += ((on ? 1.f : 0.f) - in) * (1 - std::exp(-real * 6));
    if (in < .001f)
        in = 0;
    if (on && !was) {
        from = play;
        enter = g.first.watching() ? 99.f : 0.f;
        // The side with more room, and not into a wall
        const V3 me = g.foot.folk.me().pos, a = flat(g.talk.them - me), n{-a.z, 0, a.x},
                 mid = (me + g.talk.them) * .5f + V3{0, 1.4f, 0};
        const float r = g.foot.folk.sight(mid, mid + n * 4, .1f), l = g.foot.folk.sight(mid, mid - n * 4, .1f);
        side = r >= l ? 1.f : -1.f;
        cut = -1;
    }
    if (!on && was)
        back = 0;
    was = on;
    back += real;
    enter += real;
    if (on) {
        const bool seized = g.first.seized();
        if (const int now = g.first.watching() ? 0 : seized ? part(g.first) : g.talk.cuts; now != cut)
            cut = now, held = 0;
        held += real;
        last = g.first.watching() ? arrive(g, aspect) : seized ? alone(g, aspect) : talk(g, aspect);
        if (enter < .55f)
            return between(from, last, enter / .55f, aspect);
        return last;
    }
    return back < .9f ? between(last, play, back / .9f, aspect) : play;
}
