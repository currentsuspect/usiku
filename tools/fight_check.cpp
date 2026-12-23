// Fights, with somebody ordinary at the keys: are they winnable, are they a fight, and does everything stay standing?
#include "game/jobs.hpp"

#include <algorithm>
#include <cstdio>
namespace {
int bad = 0;
void need(bool ok, const char* what) {
    printf("%s  %s\n", ok ? "  ok" : "FAIL", what);
    bad += !ok;
}
unsigned seed = 7;
float rnd() {
    seed = seed * 1664525u + 1013904223u;
    return float(seed >> 8) / 16777216.f;
}
/// A person who has played for an hour: hits when near, blocks about half of what is coming, a fifth of a second late.
struct Hands {
    float wait = 0, block = 0;
    bool seen = false, will = false;
    void operator()(Foot& f, FootKeys& k, float dt) {
        Body& b = f.folk.me();
        k.ahead = k.back = k.left = k.right = k.run = k.guard = false;
        wait -= dt;
        const Body* near = nullptr;
        for (const Body& o : f.folk.all)
            if (o.side && !o.out && (!near || len(o.pos - b.pos) < len(near->pos - b.pos)))
                near = &o;
        if (!near)
            return;
        const V3 d = near->pos - b.pos;
        const float far = std::hypot(d.x, d.z);
        f.yaw = std::atan2(-d.x, -d.z);
        const Arm best = b.rounds[2] + b.spare[2] ? Arm::Shotgun : b.rounds[1] + b.spare[1] ? Arm::Pistol : Arm::Fists;
        if (b.arm != best)
            k.arm = int(best) + 1;
        if (b.arm != Arm::Fists) {
            k.guard = far < (b.arm == Arm::Shotgun ? 12 : 30);
            k.ahead = !k.guard;
            if (k.guard && b.steady > .45f && wait <= 0) {
                k.strike = true;
                wait = .3f + .2f * rnd();
            }
            return;
        }
        bool coming = false;
        for (const Body& o : f.folk.all)
            coming |= o.side && o.striking() && !o.struck && o.t > .2f && len(o.pos - b.pos) < 2;
        if (coming && !seen)
            will = rnd() < .5f;
        seen = coming;
        if (coming && will) {
            k.guard = true;
            return;
        }
        if (far > 1.9f) {
            k.ahead = true;
            k.run = far > 6;
        } else if (wait <= 0) {
            (rnd() < .2f ? k.kick : k.strike) = true;
            wait = .16f + .16f * rnd();
        }
    }
};
struct Tale {
    bool won = false;
    float health = 0, seconds = 0, worst = 0;
    int hits = 0;
};
Tale fight(const World& world, V3 at, int fists, int pistols, int shotguns, float skill, Arm mine) {
    Foot f(world);
    Car car;
    car.place(world, at + V3{40, 0, 0}, {0, 0, -1});
    Traffic none;
    f.stand(at, 0);
    Body& b = f.folk.me();
    if (mine != Arm::Fists) {
        b.arm = mine;
        b.rounds[size_t(mine)] = info(mine).holds;
        b.spare[size_t(mine)] = 60;
    }
    for (int i = 0; i < fists + pistols + shotguns; ++i) {
        const float a = float(i) * 1.7f, r = i < fists ? 7.f : 14.f;
        f.folk.add(at + V3{std::cos(a) * r, 0, std::sin(a) * r}, a,
                   i < fists             ? Arm::Fists
                   : i < fists + pistols ? Arm::Pistol
                                         : Arm::Shotgun,
                   i < fists + pistols ? 70.f : 150.f, skill, i);
    }
    Hands hands;
    FootKeys k;
    Tale t;
    while (t.seconds < 150) {
        hands(f, k, .01f);
        f.step(k, car, none, .01f);
        t.seconds += .01f;
        for (const News& n : f.folk.news)
            t.hits += n.what == News::Hit && n.who == 0;
        f.folk.news.clear();
        for (const Body& o : f.folk.all) {
            const float h = world.height(o.pos.x, o.pos.z);
            t.worst = std::max(t.worst, h - o.pos.y);
            if (!std::isfinite(o.pos.x + o.pos.y + o.pos.z) || o.pos.y > h + 6)
                t.worst = 99;
        }
        if (f.folk.me().out || !f.folk.standing())
            break;
    }
    t.won = !f.folk.standing() && !f.folk.me().out;
    t.health = f.folk.me().health;
    return t;
}
} // namespace
int main(int argc, char** argv) { // which fight, or all of them
    const int only = argc > 1 ? atoi(argv[1]) : -1;
    const World world;
    const std::vector<Place> spots = places(world);
    // The pavement along from the garage, an ordinary street: its own door is under a roof, among benches and a lift
    const Place& home = spots[0];
    const Road& road = world.roads[size_t(home.road.road)];
    const RoadPoint& here = road.at(home.road.i + 15);
    const float side = dot(home.door - here.p, here.right) > 0 ? 1.f : -1.f;
    V3 yard = here.p + here.right * (side * (road.half + 1.2f));
    yard.y = world.height(yard.x, yard.z);
    struct Case {
        const char* what;
        int fists, pistols, shotguns;
        float skill;
        Arm mine;
        float least, most; // how often an ordinary player should win
    };
    const Case cases[] = {
        {"three at Reli Yard, fists", 3, 0, 0, .15f, Arm::Fists, .80f, 1},
        {"five at the depot, one pistol, fists", 4, 1, 0, .3f, Arm::Fists, .35f, .97f},
        {"six at the salt works, with a pistol", 3, 3, 0, .45f, Arm::Pistol, .50f, .99f},
        {"six at the crossing, with a pistol", 3, 2, 1, .45f, Arm::Pistol, .35f, .97f},
    };
    for (const Case& c : cases) {
        if (only >= 0 && only != int(&c - cases))
            continue;
        constexpr int N = 24;
        int won = 0;
        float health = 0, seconds = 0, worst = 0;
        for (int i = 0; i < N; ++i) {
            seed = unsigned(i * 7919 + 13);
            for (int s = 0; s < i; ++s)
                rnd();
            const Tale t = fight(world, yard + V3{float(i % 3) * .3f, 0, float(i % 5) * .2f}, c.fists, c.pistols,
                                 c.shotguns, c.skill, c.mine);
            won += t.won;
            health += t.won ? t.health : 0;
            seconds += t.seconds;
            worst = std::max(worst, t.worst);
        }
        const float share = float(won) / N;
        printf("      %s: won %.0f%%, %.0f health left, %.0f seconds\n", c.what, double(share * 100),
               double(won ? health / float(won) : 0), double(seconds / N));
        need(share >= c.least && share <= c.most, "hard enough, and fair");
        need(seconds / N > 6 && seconds / N < 90, "over neither at once nor never");
        need(worst < .6f, "everyone stayed on the ground");
    }
    return bad != 0;
}
