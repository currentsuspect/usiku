// Inside Mama Wanjiru's garage: your other cars, somebody else's on the lift, and a door from each of yours on the
// wall.
#include "app/street.hpp"
void Street::home(const Game& g, Moment& now) {
    const Bay& b = g.world.bay;
    if (!b.on || len(now.view.eye - b.o) > 220)
        return;
    bool lift = false;
    size_t n = 0;
    for (const Game::Kept& k : g.inside()) {
        const Owned& mine = g.me.cars[k.which];
        Car& c = stored[n++];
        c.s = factory(mine.model);
        c.q = Quat::yaw(std::atan2(-b.z.x, -b.z.z));
        c.pos = g.world.floor(k.lift ? -.1f : 7.8f, k.lift ? -3.2f : -1.1f);
        // On the ground its springs carry it; in the air the wheels hang
        const float down[] = {c.s.mass * 2.45f / c.s.kF, c.s.mass * 2.45f / c.s.kR};
        for (size_t i = 0; i < 4; ++i)
            c.w[i].comp = k.lift ? 0 : down[i / 2];
        c.pos.y += k.lift ? 1.96f : c.s.radius - c.s.hub + c.s.rest - (down[0] + down[1]) / 2 + .05f;
        now.parked.push_back({Pose(c, 0), mine.hue, {mine.model, &mine.wear}});
        lift |= k.lift;
    }
    if (!lift) { // somebody else's, another one every night
        Mover m;
        m.ride = Ride::Saloon;
        m.look = g.night() & 3;
        m.fwd = b.z;
        m.pos = g.world.floor(-.1f, -3.2f) + V3{0, 1.28f, 0};
        now.visitors.push_back(m);
    }
    // Where the wall was left free: hersGarage in landmarks.cpp
    static constexpr float place[][2] = {{-5.31f, 1.95f}, {-9.12f, 1.95f}, {-9.12f, 3.20f}};
    for (size_t i = 0; i < std::min(std::size(place), g.me.cars.size()); ++i)
        now.hung.push_back(
            {g.me.cars[i].model, g.me.cars[i].hue, b.at(place[i][0], 8.03f) + V3{0, place[i][1], 0}, b.z});
    // She is always here. Nobody at the bench stands still for long
    const V3 at = g.work.keeper, to = now.middle - at;
    for (const Moment::Waiting& w : now.waiting)
        if (len(w.at - at) < .5f)
            return;
    static constexpr Say does[] = {Say::Point, Say::Point, Say::Hips, Say::Point, Say::Rest, Say::Fold};
    const bool bench = b.ahead(at) < 0, seen = g.foot.out() && len(to) < 4;
    busy.speaks(seen ? Say::Hips : bench ? does[size_t(now.time / 3.4f) % std::size(does)] : Say::Fold, 0, now.dt);
    const V3 look = seen ? to : bench ? b.z * -1.f : b.z;
    now.waiting.push_back({at, std::atan2(-look.x, -look.z), 1, &busy});
}
