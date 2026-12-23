// Other people's vehicles: they lie into bends or lean out of them, dip for the brakes, and say where they are going.
#include "sim/traffic.hpp"

#include <cstdio>
#include <map>
namespace {
int bad = 0;
void need(bool ok, const char* what, double n) {
    printf("%s  %s (%.3f)\n", ok ? "  ok" : "FAIL", what, n);
    bad += !ok;
}
} // namespace
int main() {
    static World w;
    constexpr float dt = 1 / 100.f;
    Traffic all;
    Car me;
    const Road& r = w.roads[size_t(w.roadNamed("Uhuru Avenue"))];
    me.place(w, r.at(60).p + r.at(60).right * 40, r.at(60).dir); // off the road, watching
    std::vector<Car*> cars{&me};
    int into = 0, bikes = 0, outof = 0, vans = 0, down = 0, brakes = 0, told = 0, turns = 0, idle = 0, straight = 0;
    float most = 0, van = 0, quick = 0, nose = 0;
    for (int tick = 0; tick < 150 * 100; ++tick) {
        std::map<const void*, Mover> was;
        for (const Mover& m : all.all)
            was[&m] = m;
        all.step(w, cars, dt);
        for (const Mover& m : all.all) {
            const auto it = was.find(&m);
            if (it == was.end() || len(it->second.pos - m.pos) > 1 || it->second.ride != m.ride)
                continue;
            const Mover& b = it->second;
            const float aside = m.v * cross(b.fwd, m.fwd).y / dt; // + turning left
            quick = std::max(quick, std::fabs(m.lean - b.lean) / dt);
            if (m.ride == Ride::Boda) {
                most = std::max(most, std::fabs(m.lean));
                if (std::fabs(aside) > 1.2f && std::fabs(m.lean) > .02f)
                    ++bikes, into += aside * m.lean < 0;
            } else {
                van = std::max(van, std::fabs(m.lean));
                if (std::fabs(aside) > 1.2f && std::fabs(m.lean) > .004f)
                    ++vans, outof += aside * m.lean > 0;
            }
            const float pull = (m.v - b.v) / dt;
            nose = std::max(nose, std::fabs(m.dip));
            if (pull < -2.5f && std::fabs(m.dip) > .002f)
                ++brakes, down += m.dip > 0;
            const size_t here = size_t(m.along / World::kStep);
            const bool shy = m.ride == Ride::Boda && (m.look & 1);
            if (!shy && here + 10 < m.line.size() && m.line[here].turn == 0 && m.line[here + 10].turn != 0)
                ++turns, told += m.blink != 0;
            bool any = false;
            for (size_t k = here; k < std::min(m.line.size(), here + 20); ++k)
                any |= m.line[k].turn != 0;
            if (!any)
                ++straight, idle += m.blink != 0;
        }
    }
    need(bikes > 100 && into > bikes * .9, "motorbikes lie into a bend, share of the time", double(into) / bikes);
    need(most > .15f && most < .6f, "as far as it asks for, and no further, radians", most);
    need(vans > 100 && outof > vans * .8, "everything else leans out of it", double(outof) / vans);
    need(van > .02f && van < .16f, "but nobody falls over, radians", van);
    need(brakes > 100 && down > brakes * .85, "noses go down for the brakes", double(down) / brakes);
    need(nose < .12f, "and not into the road, radians", nose);
    need(quick < 2.5f, "nobody is thrown about, radians a second", quick);
    need(turns > 100 && told == turns, "they indicate twenty metres before they turn", double(told) / turns);
    need(straight > 100 && idle == 0, "and not when they are going straight on", idle);
    return bad != 0;
}
