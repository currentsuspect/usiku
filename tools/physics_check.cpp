// Is the car in the world, and are you? Every push a car gets has to come from a tyre that had it to give, a crash
// never makes speed, and somebody on foot starts, stops, turns and leans on walls like a person with weight.
#include "game/foot.hpp"
#include "render/stance.hpp"

#include <cstdio>
#include <functional>
namespace {
int failures = 0;
void need(bool ok, const char* what, float got) {
    printf("%s  %s: %.3f\n", ok ? "  ok" : "FAIL", what, double(got));
    failures += !ok;
}
constexpr float dt = 1 / 400.f;
World W;
/// How much of what the four tyres could give together the car has just had, 1 = all of it. What tyres can do for the
/// way a car goes and the way it turns is a trade: this looks at that trade from every side.
float asked(const Car& before, const Car& c) {
    const V3 dv = (c.vel - before.vel) * (c.s.mass / dt) + before.vel * (c.s.drag * before.speed()), mid = before.pos;
    const float turning =
        (dot(c.om, c.up()) - dot(before.om, before.up())) * c.s.iy / dt + dot(before.om, before.up()) * 220;
    float worst = 0;
    for (int way = 0; way < 16; ++way)
        for (float k : {0.f, .3f, .6f, 1.f, 2.f, 5.f, -.3f, -.6f, -1.f, -2.f, -5.f}) {
            const float a = float(way) * .3927f;
            const V3 u{std::cos(a), 0, std::sin(a)};
            float most = 400; // rolling, and rounding
            for (int i = 0; i < 4; ++i) {
                const V3 r = c.w[i].contact - mid;
                most += 1.44f * 1.05f * c.w[i].load * std::hypot(u.x + k * r.z, u.z - k * r.x);
            }
            worst = std::max(worst, (dot(dv, u) + k * turning) / most);
        }
    return worst;
}
Car rolling(float speed) {
    Car c;
    const RoadPoint& r = W.roads[0].at(200);
    c.place(W, r.p, r.dir);
    for (int i = 0; i < 200; ++i)
        c.step(W, {}, dt);
    c.vel = c.fwd() * speed;
    for (Wheel& w : c.w)
        w.spin = speed / c.s.radius;
    c.gear = speed > 25 ? 3 : 2;
    return c;
}
void driving() {
    struct Turn {
        const char* name;
        float speed;
        std::function<Keys(float)> keys;
    };
    for (const Turn& t :
         {Turn{"into a corner", 18, [](float s) { return Keys{.gas = s > .8f, .left = true}; }},
          Turn{"handbrake round", 16, [](float s) { return Keys{.gas = s > .5f, .right = true, .hand = s < .5f}; }},
          Turn{"left, then right", 24, [](float s) { return Keys{.gas = true, .left = s < .7f, .right = s > .7f}; }}}) {
        Car c = rolling(t.speed);
        Hands h;
        h.gear = c.gear;
        float most = 0, much = 0;
        int n = 0;
        for (float s = 0; s < 1.6f; s += dt, ++n) {
            const Car was = c;
            c.step(W, h(t.keys(s), c, dt), dt);
            const float a = c.crash > 0 ? 0 : asked(was, c);
            most = std::max(most, a);
            much += a;
        }
        printf("      %s: on average %.2f, ends at %.0f km/h, %.2f rad off its path\n", t.name, double(much / float(n)),
               double(c.speed() * 3.6f), double(c.drift()));
        need(most < 1.02f, "the tyres could give all that was asked of them", most);
    }
}
/// The nearest building to the road's start, with a clear run at one of its sides.
Solid wall(V3& out) {
    for (int at = 250;; at += 5) {
        std::vector<Solid> near;
        W.solids(W.roads[0].at(at).p, 30, near);
        for (const Solid& s : near)
            for (V3 n : {s.x, s.x * -1, s.z, s.z * -1}) {
                const bool wide = std::fabs(dot(n, s.x)) > .5f;
                if (s.round || (wide ? s.d : s.w) < 4 || s.top < 3)
                    continue;
                const float half = wide ? s.w : s.d;
                bool clear = true;
                for (float m = 3; m < 14 && clear; m += 1) {
                    std::vector<Solid> in;
                    W.solids(s.o + n * (half + m), 3, in);
                    clear = in.empty() || (in.size() == 1 && len(in[0].o - s.o) < .1f);
                }
                if (clear) {
                    out = n;
                    return s;
                }
            }
    }
}
void crashing(const Solid& s, V3 n) {
    const float half = std::fabs(dot(n, s.x)) > .5f ? s.w : s.d;
    for (float off : {0.f, .35f, .9f, 1.2f}) { // straight on, to nearly along it
        Car c;
        const V3 along{-n.z, 0, n.x}, way = norm(n * -std::cos(off) + along * std::sin(off));
        c.place(W, s.o + n * (half + 6) - along * (std::tan(off) * 4), way);
        for (int i = 0; i < 200; ++i)
            c.step(W, {}, dt);
        c.vel = way * 22;
        for (Wheel& w : c.w)
            w.spin = 22 / c.s.radius;
        auto energy = [&] {
            const V3 o = c.q.inv(c.om);
            return .5f * c.s.mass * dot(c.vel, c.vel) +
                   .5f * (c.s.ix * o.x * o.x + c.s.iy * o.y * o.y + c.s.iz * o.z * o.z);
        };
        float jump = 0, made = 0, back = 0, dip = 0;
        for (float t = 0; t < 1.2f; t += dt) {
            const float was = energy(), fall = c.vel.y;
            const V3 at = c.pos;
            const unsigned hits = c.blow.count;
            c.step(W, {.clutch = true}, dt);
            jump = std::max(jump, len(c.pos - at - c.vel * dt));
            if (c.blow.count != hits)
                made = std::max(made, (energy() - was) / 1000 - std::fabs(fall));
            back = std::max(back, dot(c.vel, n));
            dip = std::max(dip, -c.fwd().y);
        }
        printf("      %2.0f degrees off: leaves at %.0f km/h, away from the wall at %.0f, nose down %.2f\n",
               double(off * 57.3f), double(c.speed() * 3.6f), double(back * 3.6f), double(dip));
        need(jump < .13f, "it is stopped, not moved, m in one step", jump);
        need(made < 2, "a crash makes no speed, kJ", made);
        need(off > .1f || (dip > .05f && dip < .30f), "head on, the nose dives and the tail comes up", dip);
        need(back < (off > .1f ? 3.6f : 2.6f), "and steel bends more than it bounces, m/s", back);
    }
}
void walking(const Solid& s, V3 n) {
    const float half = std::fabs(dot(n, s.x)) > .5f ? s.w : s.d, step = .01f;
    const Traffic none;
    Car away;
    away.place(W, s.o + n * (half + 200), n);
    const float in = std::atan2(n.x, n.z); // looking at the wall
    {                                      // against it
        Foot f(W);
        f.stand(s.o + n * (half + .6f), in);
        FootKeys k;
        for (int i = 0; i < 80; ++i)
            k.ahead = true, f.step(k, away, none, step);
        const Body& b = f.folk.me();
        float legs = 0, was = b.stride;
        const V3 at = b.pos;
        for (int i = 0; i < 100; ++i) {
            k.ahead = true, f.step(k, away, none, step);
            legs += std::fabs(std::remainder(b.stride - was, 1.f));
            was = b.stride;
        }
        need(legs * 1.5f < len(b.pos - at) + .1f, "nobody walks on the spot against a wall, m", legs * 1.5f);
    }
    // Open ground: starting, stopping, coming round
    Foot f(W);
    const V3 way = W.roads[0].at(200).dir;
    f.stand(W.roads[0].at(200).p, std::atan2(-way.x, -way.z));
    FootKeys k;
    Body& b = f.folk.me();
    float go = 0, stop = 0, slide = 0;
    Steps feet;
    auto stands = [&] {
        Stance s = stanceOf(b, 0, 0, 0);
        feet.hold(b, b.pos, b.face, s, step);
        return s;
    };
    Stance s1 = stands();
    auto run = [&](int steps, float& most, auto press) {
        for (int i = 0; i < steps; ++i) {
            const V3 v = b.vel;
            const Stance s0 = s1;
            const V3 p0 = b.pos;
            const float f0 = b.face;
            press();
            f.step(k, away, none, step);
            most = std::max(most, std::hypot(b.vel.x - v.x, b.vel.z - v.z) / step);
            s1 = stands();
            for (int e = 0; e < 2; ++e)
                if (s0.foot[e].y < kAnkle + .004f && s1.foot[e].y < kAnkle + .004f) {
                    const V3 d = b.pos + swung(s1.foot[e], b.face) - p0 - swung(s0.foot[e], f0);
                    slide += std::hypot(d.x, d.z);
                }
        }
    };
    float stroll = 0, halt = 0;
    run(60, stroll, [&] { k.ahead = true; });
    run(60, halt, [&] { k.ahead = false; });
    slide = 0;
    run(200, go, [&] { k.ahead = k.run = true; });
    printf("      running at %.1f m/s\n", double(b.pace));
    const V3 at = b.pos;
    run(150, stop, [&] { k.ahead = k.run = false; });
    printf("      sets off at %.1f m/s2 walking, %.1f running, stops at %.1f, %.1f; in %.2f m\n", double(stroll),
           double(go), double(halt), double(stop), double(len(b.pos - at)));
    need(stop < 15.5f, "a runner needs room to stop, m/s2", stop);
    slide = 0;
    float dull = 0;
    b.wish = {};
    run(150, dull, [&] {
        k.guard = true;
        k.turn = 1;
    });
    printf("      turned round %.1f rad on the spot\n", double(b.face));
    need(slide < .25f, "feet do not skate when you turn on the spot, m", slide);
}
} // namespace
int main() {
    driving();
    V3 n;
    const Solid s = wall(n);
    crashing(s, n);
    walking(s, n);
    return failures != 0;
}
