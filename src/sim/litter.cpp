#include "sim/litter.hpp"
void Litter::step(const World& w, const std::vector<Passing>& by, float dry, float dt) {
    for (const Passing& c : by) {
        const float speed = len(c.vel);
        if (dry <= 0 || speed < 7 || dt <= 0)
            continue;
        auto luck = [&](int k) { return hash2(int(count), 300 + k); };
        ++count;
        const V3 land = w.biome(c.p.x, c.p.z);
        const float wood = w.forest(c.p.x, c.p.z), lies = dry * (1 - land.y) * (.35f + .65f * std::max(wood, land.x));
        if (luck(0) > dt * 30 * c.much * lies * smooth(7, 26, speed))
            continue;
        const float side = luck(1) * 2 - 1, k = luck(9);
        Scrap& s = all[next++ % all.size()];
        s = {};
        s.p = c.p - c.way * (c.tail + .5f * luck(2)) + c.across * (side * 1.1f);
        s.p.y = w.height(s.p.x, s.p.z) + .05f;
        s.aside = c.across;
        // The hole a car leaves in the air drags them along behind it, and throws them up and out
        s.v = c.vel * (.50f + .38f * luck(3)) + c.across * (side * (.6f + 1.6f * luck(4))) +
              V3{0, (1.6f + 2.6f * luck(5)) * smooth(5, 30, speed), 0};
        s.turn = 6.28f * luck(6), s.spin = 7 + 13 * luck(7), s.size = .040f + .040f * luck(8), s.age = 0;
        s.colour = land.x > .5f && k > .82f ? V3{.80f, .76f, .66f}
                   : wood > .5f && k > .55f ? V3{.16f, .27f, .07f}
                   : k > .4f                ? V3{.52f, .27f, .07f}
                                            : V3{.34f, .15f, .06f};
    }
    for (Scrap& s : all) {
        if (s.down > kLies || s.age > 20)
            continue;
        s.age += dt;
        const float floor = w.height(s.p.x, s.p.z) + .03f;
        if (s.down > 0 || (s.p.y <= floor && s.v.y < 0)) {
            s.down += dt, s.p.y = floor, s.v = {};
            continue;
        }
        // Next to no weight and a great deal of drag: the air stops them at once, then they rock their way down
        s.v = s.v * std::exp(-dt * 1.3f);
        s.v.y -= 2.6f * dt;
        s.v += s.aside * (std::sin(s.age * 6 + s.turn) * 2.2f * dt);
        s.p += s.v * dt;
        s.turn += s.spin * std::exp(-s.age * .5f) * dt;
    }
}
int Litter::up() const {
    int n = 0;
    for (const Scrap& s : all)
        n += s.age < 20 && s.down <= 0;
    return n;
}
