// The small things that go on round a car without anybody asking: metal cooling down, breath from a cold exhaust, soot
// from a lorry pulling away, and the edge of the tarmac going under one axle and then the other.
#include "app/street.hpp"

#include <utility>
void Street::little(const Game& g, Effects& fx, Speaker* speaker, V3 ear, V3 right, float dt) {
    if (dt <= 0)
        return;
    const Car& car = g.car;
    if (const bool now = g.first.seized() && g.first.ended <= 0; std::exchange(gone, now) != now && speaker)
        speaker->foley.play(Sfx::Handbrake, 1, 0, 3); // the switch, somewhere at the back
    const bool runs = !g.foot.out();
    rock.step(runs, runs ? car.rpm : 0, car.s.idle, car.speed(), dt);
    auto chance = [&](int k) { return hash2(int(g.time * 1000), k); };
    if (cooling.step(runs, clamp01((car.rpm - 1500) / 4000) * (.4f + .6f * car.load), chance(3), dt) && speaker) {
        const V3 d = car.pos + car.fwd() * (car.s.front * .8f) - ear;
        const float l = len(d);
        if (l < 14)
            speaker->foley.play(Sfx::Tick, .45f + .55f * chance(5), dot(d, right) / std::max(l, .5f), l);
    }
    // You can see it breathe until it moves off, and best in cold wet air
    const float cold = std::max(g.sky.night(), g.sky.rain) * smooth(5, 2, car.speed());
    if (runs && cold > .05f && (breath -= dt * (.7f + car.rpm / 2500)) < 0) {
        breath = .17f;
        const Fittings& at = fittings(g.me.mine().model);
        const V3 pipe = car.pos + car.right() * at.pipe.x + car.up() * at.pipe.y - car.fwd() * at.pipe.z;
        fx.breath(pipe, car.vel * .5f - car.fwd() * (.8f + car.rpm / 4000), 1.1f, .06f, .10f * cold);
    }
    // A lorry pulling away tells the whole street
    if ((soot -= dt) < 0) {
        soot = .09f;
        for (const Mover& m : g.traffic.all)
            if (m.ride == Ride::Lorry && m.v > .4f && m.v < 9 && m.dip < -.004f && len(m.pos - ear) < 90) {
                const V3 side = norm(cross(m.fwd, m.up));
                fx.breath(m.pos + m.up * 2.75f + m.fwd * 1.75f + side * .95f, m.vel * .55f + V3{0, 1.5f, 0}, .22f, .13f,
                          .42f * smooth(9, 4, m.v));
            }
    }
    if (runs)
        push += g.traffic.air(car, dt);
    // Off the edge of the road, or back on to it: first the front wheels, then the back ones
    for (int i = 0; i < 4; ++i) {
        const Wheel& w = car.w[i];
        const int hard = w.surface == Surface::Tarmac || w.surface == Surface::Paving;
        float& rest = edge[size_t(i / 2)];
        if (w.touching && std::exchange(under[size_t(i)], hard) != hard && rest <= 0 && runs && speaker &&
            car.speed() > 4) {
            rest = .12f;
            speaker->impacts.hit(Stuff::Thud, .06f + .20f * smooth(4, 32, car.speed()), i & 1 ? .35f : -.35f, 1);
        }
    }
    for (float& e : edge)
        e -= dt;
}
