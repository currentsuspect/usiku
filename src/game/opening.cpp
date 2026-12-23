// Where an evening begins. Not always at the same kerb: the world was going on, and you are in the middle of it.
#include "game/game.hpp"
namespace {
struct Dice {
    unsigned s;
    float operator()() { // 0..1
        s = s * 1664525u + 1013904223u;
        unsigned x = s ^ (s >> 15);
        x *= 0x2c1b3c6du;
        x ^= x >> 12;
        return float(x & 0xffffff) / float(0x1000000);
    }
    int upTo(int n) { return std::min(n - 1, int((*this)() * float(n))); }
};
} // namespace
void Game::wake(unsigned seed) {
    home();
    Dice d{seed * 2654435761u + 77u};
    for (int i = 0; i < 4; ++i)
        d();
    if (d() < .5f && roll(d(), d(), d() < .5f, d()))
        return;
    std::vector<const Place*> there;
    for (const Place& p : spots)
        if (p.road.road >= 0)
            there.push_back(&p);
    const Place& p = *there[size_t(d.upTo(int(there.size())))];
    const Road& r = world.roads[size_t(p.road.road)];
    const RoadPoint& at = r.at(p.road.i);
    const float s = dot(p.door - at.p, at.right) > 0 ? 1.f : -1.f; // pulled up on that side, facing with the traffic
    const RoadPoint& q = r.at(p.road.i + (d() < .5f ? 5 : -5));
    car.place(world, q.p + q.right * (s * (r.half - 1.1f)), q.dir * (s > 0 ? -1.f : 1.f));
    if (d() < .25f)
        return; // sitting in it, engine running
    const int what = d.upTo(5);
    const V3 kerb = norm(V3{at.right.x * s, 0, at.right.z * s});
    if (what == 0) { // leaning on the car, watching the street go by
        foot.stand(car.pos + kerb * 1.27f, std::atan2(-kerb.x, -kerb.z));
        foot.folk.me().habit = Habit::Lean;
    } else {
        foot.stand(p.door, p.face + (what == 3 ? 2.6f : what == 2 ? -.5f : .3f));
        foot.folk.me().habit = Habit(int(Habit::Lean) + what);
    }
    foot.folk.me().settled = 1;
}
/// Already moving: the car goes on by itself until a key is touched.
bool Game::roll(float which, float where, bool other, float pace) {
    std::vector<int> fit;
    for (size_t i = 0; i < world.roads.size(); ++i)
        if (const Road& r = world.roads[i]; r.kind != RoadKind::Track && r.p.size() > 520)
            fit.push_back(int(i));
    if (fit.empty())
        return false;
    const int k = fit[std::min(fit.size() - 1, size_t(which * float(fit.size())))],
              n = int(world.roads[size_t(k)].p.size()), from = 20 + int(where * float(n - 480));
    std::vector<Spot> s;
    for (int i = 0; i < 440; ++i)
        s.push_back({k, other ? from + 439 - i : from + i, 0});
    way = Route(world, s, false);
    if (way.p.size() < 400)
        return false;
    cruise = mix(15.f, 25.f, pace);
    idler = Autopilot{.push = .42f, .lane = -way.width(8) * .45f};
    const RoadPoint& q = way.at(8);
    car.place(world, q.p + q.right * idler.lane, q.dir);
    asleep = true;
    for (int i = 0; i < int(7 / kStep); ++i) // seven seconds ago
        car.step(world, hands(drift(), car, kStep), kStep);
    if (car.speed() > 8 && car.crash <= 0 && car.up().y > .9f)
        return true;
    home();
    return false;
}
/// The keys of a hand that is thinking about something else.
Keys Game::drift() {
    Keys k = idler(way, car, kStep);
    k.hand = false;
    const float v = car.speed();
    if (v > cruise)
        k.gas = false;
    if (idler.at > int(way.p.size()) - 60)
        k.gas = false, k.brake = v > 1;
    const V3 f = car.fwd(), r = car.right();
    for (const Mover& m : traffic.all) { // somebody in the way
        const V3 to = m.pos - car.pos;
        const float ahead = dot(to, f), aside = std::fabs(dot(to, r)), gap = ahead - m.longHalf - 2.2f;
        if (gap > 0 && aside < 1.9f && gap < 4 + v * 1.5f) {
            k.gas = false;
            k.brake = gap < 3 + v * .9f && v > dot(m.vel, f) - .5f && v > .6f;
        }
        const V3 closing = m.vel - car.vel; // and somebody about to be: where you both are at the nearest moment
        const float when = std::clamp(-dot(to, closing) / std::max(1.f, dot(closing, closing)), 0.f, 3.f);
        if (std::fabs(dot(m.vel, r)) > 2 && ahead > 0 && len(to + closing * when) < m.longHalf + 3.2f)
            k.gas = false, k.brake = v > .6f;
    }
    return k;
}
