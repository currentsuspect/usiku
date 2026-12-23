// Bodies: skin faces outwards, feet that are down stay down, and nothing jumps when somebody changes their mind.
#include "game/foot.hpp"
#include "render/figure.hpp"

#include <cstdio>
namespace {
int bad = 0;
void need(bool ok, const char* what, float n) {
    printf("%s  %s (%.3f)\n", ok ? "  ok" : "FAIL", what, double(n));
    bad += !ok;
}
/// The share of a shape's surface that is turned inside out.
float insideOut(const Shape& s) {
    float wrong = 0, all = 0;
    for (size_t i = 0; i + 2 < s.i.size(); i += 3) {
        const Vtx &a = s.v[s.i[i]], &b = s.v[s.i[i + 1]], &c = s.v[s.i[i + 2]];
        const V3 n = cross(b.p - a.p, c.p - a.p);
        const float area = len(n);
        all += area;
        if (dot(n, a.n + b.n + c.n) < 0)
            wrong += area;
    }
    return wrong / all;
}
} // namespace
int main() {
    Body b;
    b.wish.look = {0, 0, -1};
    float worst = 0;
    for (int look = 0; look < 40; ++look)
        for (Close d : {Close::Near, Close::Mid, Close::Far}) {
            Shape s;
            drawFigure(s, {}, float(look), stanceOf(b, float(look), 0, 0), lookOf(look), d, Arm(look % 3), 1,
                       look % 5 == 0);
            worst = std::max(worst, insideOut(s));
        }
    need(worst < .06f, "skin faces outwards, everybody, from near and far", worst);
    // A foot on the ground moves back under the body exactly as fast as the body goes forward
    float slide = 0, deep = 0;
    for (float v : {.9f, 1.25f, 2.1f, 3.4f, 4.8f, 6.2f})
        for (float way : {0.f, 1.57f, 3.14f}) { // ahead, sideways, backwards
            if (way > 0 && v > 2.2f)
                continue;
            Body w;
            w.pace = v;
            w.vel = V3{std::sin(way), 0, -std::cos(way)} * v;
            const float dt = .004f;
            Stance was;
            V3 at;
            for (int i = 0; i < 600; ++i) {
                const Stance s = stanceOf(w, 0, 0, 0);
                for (int f = 0; f < 2 && i; ++f)
                    if (s.foot[f].y < kAnkle + 1e-4f && was.foot[f].y < kAnkle + 1e-4f) {
                        const V3 d = s.foot[f] - was.foot[f] + w.vel * dt;
                        slide = std::max(slide, std::hypot(d.x, d.z) / dt / v);
                    }
                for (const V3& p : s.foot)
                    deep = std::max(deep, kAnkle - p.y);
                was = s;
                at += w.vel * dt;
                w.stride += (way > 2 ? -1.f : 1.f) * v / (.95f + .36f * v) * dt;
                w.stride -= std::floor(w.stride);
            }
        }
    need(slide < .10f, "feet on the ground stay where they were put, as a share of the speed", slide);
    need(deep < .005f, "and never sink into it", deep);
    // People walk like people: arm against leg, weight over the foot that carries, a leg that is nearly straight there
    float same = 1e9f, beside = 1e9f, squat = 0, aloft = 0;
    for (float v : {1.25f, 2.0f, 3.4f, 6.2f}) {
        Body w;
        w.pace = v;
        w.vel = {0, 0, -v};
        float arms = 0, over = 0, off = 0;
        for (int i = 0; i < 200; ++i) {
            w.stride = float(i) / 200;
            const Stance s = stanceOf(w, 0, 0, 0);
            arms -= (s.foot[0].z - s.foot[1].z) * (s.hand[0].z - s.hand[1].z);
            const bool down[2] = {s.foot[0].y < kAnkle + .001f, s.foot[1].y < kAnkle + .001f};
            if (down[0] != down[1])
                over += s.pelvis.x * (down[0] ? -1.f : 1.f);
            off += s.foot[0].y > kAnkle + .06f && s.foot[1].y > kAnkle + .06f ? .5f : 0;
            if (v < 2.5f && std::fabs(s.foot[0].z) < .05f && down[0]) {
                const V3 hip = s.pelvis + swung({-.088f, -.045f, 0}, s.hips);
                V3 ankle = s.foot[0];
                const V3 knee = bend(hip, ankle, kThigh, kShin, {0, 0, -1});
                squat = std::max(squat, std::acos(dot(norm(hip - knee), norm(knee - ankle))) * 57.3f);
            }
        }
        same = std::min(same, arms);
        beside = std::min(beside, over);
        if (v > 3)
            aloft = aloft > 0 ? std::min(aloft, off) : off;
    }
    need(same > 0, "each arm swings with the other side's leg, at every pace", same);
    need(beside > 0, "the hips lean over the foot that carries", beside);
    need(squat < 27, "nobody squats their way down the street, degrees of knee", squat);
    need(aloft > 10, "a run has both feet off the ground now and then", aloft);
    // Whatever the body does, hands and head move at a speed a body could
    const World world;
    Folk folk(world);
    folk.me().pos = {10, world.height(10, 60), 60};
    folk.add(folk.me().pos + V3{0, 0, -1.6f}, 3.14f, Arm::Fists, 400, .5f, 3);
    Figures figures;
    Shape out;
    const float dt = 1 / 60.f;
    float quick = 0;
    std::vector<Vtx> before;
    char when[160] = "";
    for (int i = 0; i < 1500; ++i) {
        Body& me = folk.me();
        me.health = 100;
        me.wish.look = {0, 0, -1};
        me.wish.guard = i % 170 > 120;
        me.wish.strike = i % 23 == 0;
        me.wish.kick = i % 97 == 0;
        me.wish.jump = i % 211 == 0;
        for (int k = 0; k < 2; ++k)
            folk.step(dt / 2);
        folk.news.clear();
        out.v.clear();
        out.i.clear();
        figures.draw(out, folk, me.pos + V3{0, 1, 3}, float(i) * dt, dt, 0, 1);
        if (before.size() == out.v.size() && i > 5)
            for (size_t v = 0; v < out.v.size(); ++v)
                if (const float q = len(out.v[v].p - before[v].p) / dt; q > quick) {
                    quick = q;
                    snprintf(when, sizeof when, "at %d: %s, you %d for %.2f s, them %d for %.2f s", i,
                             v < out.v.size() / 2 ? "you" : "them", int(me.act), double(me.t), int(folk.all[1].act),
                             double(folk.all[1].t));
                }
        before = out.v;
    }
    // An arm folded into its own shoulder flips over at the smallest move, so this also finds bad poses
    need(quick < 24, "nothing on a body moves faster than a fast fist, m/s", quick);
    printf("      %s\n", when);
    // One tap runs until you stand still, and left and right bring you round while you do
    for (float way : {-1.f, 1.f}) {
        Foot foot(world);
        Car car;
        car.place(world, {60, 0, 300}, {0, 0, -1});
        const Spot road = world.nearest(0, 200);
        foot.stand(world.at(road).p, 0);
        const Traffic none;
        FootKeys k;
        const float from = foot.yaw;
        float quick2 = 0;
        for (int i = 0; i < 150; ++i) {
            k.ahead = true;
            k.run = i < 10;
            k.left = way < 0 && i > 60;
            k.right = way > 0 && i > 60;
            foot.step(k, car, none, .01f);
            quick2 = std::max(quick2, foot.folk.me().pace);
        }
        need(quick2 > 5, "one tap is enough to run", quick2);
        need((from - foot.yaw) * way > .7f, way < 0 ? "left turns left on the run" : "right turns right on the run",
             from - foot.yaw);
        for (int i = 0; i < 100; ++i)
            k = {}, foot.step(k, car, none, .01f);
        for (int i = 0; i < 100; ++i)
            k = {}, k.ahead = true, foot.step(k, car, none, .01f);
        need(foot.folk.me().pace < 2.3f, "and after standing still it is a walk again", foot.folk.me().pace);
    }
    { // No grooves: from the neck out to the arm the top of the body only ever goes down
        float groove = 0;
        for (int who = 0; who < 40; ++who) {
            const Look l = lookOf(who);
            if (l.hair == Look::Braids || l.top == Look::Hood)
                continue; // hair on the shoulders, and a hood
            Shape body;
            const Stance s = stanceOf(Body{}, 0, 0, 0);
            drawFigure(body, {}, 0, s, l, Close::Near);
            float lowest = 9;
            for (float x = .10f; x < .20f; x += .005f) {
                float top = 0;
                for (size_t t = 0; t + 2 < body.i.size(); t += 3) // where the surface crosses this slice
                    for (size_t e = 0; e < 3; ++e) {
                        const V3 p = body.v[body.i[t + e]].p, q = body.v[body.i[t + (e + 1) % 3]].p;
                        if ((p.x - x) * (q.x - x) < 0)
                            top = std::max(top, mix(p.y, q.y, (x - p.x) / (q.x - p.x)));
                    }
                groove = std::max(groove, top - lowest);
                lowest = std::min(lowest, top);
            }
        }
        need(groove < .006f, "shoulder and trunk are one surface, metres of groove", groove);
    }
    for (bool run : {false, true}) { // ahead, then ahead and left at once
        Folk turner(world);
        turner.me().pos = world.at(world.nearest(0, 200)).p;
        Body& b = turner.me();
        float fold = 0, aslant = 0;
        for (int i = 0; i < 260; ++i) {
            const float a = i < 130 ? 0 : -.785f;
            b.wish.move = {std::sin(a), 0, -std::cos(a)};
            b.wish.look = {0, 0, -1};
            b.wish.run = run;
            turner.step(.01f);
            if (i < 100)
                continue;
            const Stance s = stanceOf(b, 0, 0, 0);
            const V3 up = norm(s.chest - s.pelvis), legs = norm(s.pelvis - (s.foot[0] + s.foot[1]) * .5f);
            fold = std::max(fold, std::fabs(std::asin(up.x) - std::asin(legs.x)) * 57.3f);
            if (run)
                aslant = std::max(
                    aslant, std::acos(std::clamp(dot(norm(V3{b.vel.x, 0, b.vel.z}), b.forward()), -1.f, 1.f)) * 57.3f);
        }
        need(fold < 10, run ? "nobody folds sideways turning on the run, degrees" : "nor walking, degrees", fold);
        if (run)
            need(aslant < 10, "a runner goes where they face, degrees off", aslant);
    }
    { // Standing about, whatever the habit, is slow, and waving is no faster than an arm
        float idle = 0, wave = 0;
        for (int h = 0; h < kHabits; ++h)
            for (int i = 0; i < 4000; ++i) {
                const float t = float(i) * .01f, seed = .2f * float(h) + .05f;
                for (float up : {0.f, 1.f}) {
                    const Stance p = idly(seed, Idle::Stands, t, Body{}, 0, 0, up),
                                 q = idly(seed, Idle::Stands, t + .01f, Body{}, 0, 0, up);
                    float& most = up > 0 ? wave : idle;
                    for (int k = 0; k < 2; ++k)
                        most = std::max(most, len(p.hand[k] - q.hand[k]) / .01f);
                    most = std::max(most, len(p.head - q.head) / .01f);
                }
            }
        need(idle < .6f, "nobody fidgets, metres a second", idle);
        need(wave > .8f && wave < 2, "and children wave like children", wave);
    }
    { // Driven past, people turn to look; nobody spins round in one picture, from whichever side you come
        float spin = 0, looked = 0, ignored = 0;
        for (float face = -3; face < 3.2f; face += .25f)
            for (bool walking : {false, true}) {
                Heed was = heed(face, {5, 0, 60}, walking);
                for (float z = 60; z > -60; z -= 8.3f * dt) {
                    const V3 to{5, 0, z};
                    const Heed h = heed(face, to, walking);
                    spin = std::max(spin, std::fabs(h.face + h.gaze - was.face - was.gaze) / dt);
                    was = h;
                }
            }
        for (float a = -1.5f; a < 1.6f; a += .1f) {
            const Heed h = heed(0, V3{-std::sin(a), 0, -std::cos(a)} * 9.f, false);
            looked = std::max(looked, std::fabs(h.face + h.gaze - a));
        }
        const Heed h = heed(0, {0, 0, 12}, false);
        ignored = std::fabs(h.face) + std::fabs(h.gaze);
        need(spin < 9, "heads turn as you drive past at 30, radians a second", spin);
        need(looked < .01f, "and have found you when you are close", looked);
        need(ignored < .01f, "nobody sees what is behind them", ignored);
    }
    // Everybody keeps their place in memory however many arrive: a fight holds on to them
    const Body* first = &folk.me();
    for (int i = 0; i < 100; ++i)
        folk.add(folk.me().pos + V3{float(i), 0, 20}, 0, Arm::Fists, 100, .5f, 3);
    need(first == &folk.me(), "a crowd arriving moves nobody who is already here", float(folk.all.size()));
    return bad != 0;
}
