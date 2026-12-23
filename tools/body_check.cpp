// Bodies: skin faces outwards, feet that are down stay down, and nothing jumps when somebody changes their mind.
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
    // Everybody keeps their place in memory however many arrive: a fight holds on to them
    const Body* first = &folk.me();
    for (int i = 0; i < 100; ++i)
        folk.add(folk.me().pos + V3{float(i), 0, 20}, 0, Arm::Fists, 100, .5f, 3);
    need(first == &folk.me(), "a crowd arriving moves nobody who is already here", float(folk.all.size()));
    return bad != 0;
}
