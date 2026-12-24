// Other people's vehicles: they lie into bends or lean out of them, dip for the brakes, and say where they are going.
#include "sim/litter.hpp"
#include "sim/rock.hpp"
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
    { // The body moves on its engine: a kick when it catches, a tremble at idle, a shoulder down for the pedal
        Rock b;
        const float tick = 1 / 60.f;
        auto run = [&](bool on, float from, float to, float speed, float seconds) {
            float most = 0;
            for (float t = 0; t < seconds; t += tick)
                b.step(on, mix(from, to, t / seconds), 900, speed, tick), most = std::max(most, std::fabs(b.roll));
            return most;
        };
        need(run(false, 0, 0, 0, 1) == 0, "a car that is off stands still", 0);
        const float starts = run(true, 900, 900, 0, .5f);
        run(true, 900, 900, 0, 2);
        const float idles = run(true, 900, 900, 0, 2), blip = run(true, 900, 5000, 0, .4f);
        run(true, 5000, 3000, 30, 2);
        const float cruise = run(true, 3000, 3000, 30, 2);
        run(false, 0, 0, 0, 3);
        need(starts > .006f && starts < .03f, "it catches with a kick, radians", starts);
        need(idles > .002f && idles < .008f, "trembles while it idles", idles);
        need(blip > idles * 1.7f && blip <= .035f, "dips a shoulder when you touch the pedal", blip);
        need(cruise < .0006f, "is quiet on the move", cruise);
        need(std::fabs(b.roll) < 1e-4f, "and is still again when it is off", b.roll);
    }
    { // A lorry coming the other way is felt once, away from it; one you overtake is not
        auto meets = [&](float theirs, float side, int& times) {
            Traffic f;
            Car c;
            c.place(w, {0, 0, 0}, {0, 0, -1});
            c.vel = {0, 0, -30};
            Mover m;
            m.ride = Ride::Lorry, m.half = 1.15f, m.vel = {0, 0, theirs}, m.pos = c.pos + V3{side, 0, -40};
            f.all.push_back(m);
            float sum = 0;
            times = 0;
            for (int i = 0; i < 1500; ++i) {
                f.all[0].pos += f.all[0].vel * dt;
                c.pos += c.vel * dt;
                const V3 a = f.air(c, dt);
                times += len(a) > 0, sum += a.x;
            }
            return sum;
        };
        int once = 0, never = 0, far = 0;
        const float push = meets(25, 3, once);
        meets(-20, 3, never), meets(25, 9, far);
        need(once == 1 && push < -.5f && push > -1.4f, "a lorry going by pushes you away from it, once", double(push));
        need(never == 0 && far == 0, "but not one you overtake, or one across the road", never + far);
    }
    { // Leaves get up behind a car and lie down again, and never in the rain or for somebody crawling along
        auto along = [&](float speed, float dry, float after) {
            Litter l;
            float high = 0, fast = 0;
            V3 p = r.at(60).p;
            int up = 0;
            for (float t = 0; t < 4 + after; t += dt) {
                const bool drives = t < 4;
                p += r.at(60).dir * (drives ? speed * dt : 0);
                l.step(w, {{p, r.at(60).dir, r.at(60).right, r.at(60).dir * (drives ? speed : 0)}}, dry, dt);
                for (const Litter::Scrap& s : l.all)
                    if (s.age < 20 && s.down <= 0)
                        high = std::max(high, s.p.y - w.height(s.p.x, s.p.z)), fast = std::max(fast, len(s.v));
                up = drives ? std::max(up, l.up()) : l.up();
            }
            return std::array<float, 3>{float(up), high, fast};
        };
        const auto quick = along(25, 1, 0), slow = along(5, 1, 0), wet = along(25, 0, 0), later = along(25, 1, 9);
        need(quick[0] >= 6, "leaves are up behind a car at 90", double(quick[0]));
        need(quick[1] > .2f && quick[1] < 2, "as high as its boot, metres", double(quick[1]));
        need(quick[2] < 24, "and they are left behind, metres a second", double(quick[2]));
        need(slow[0] == 0 && wet[0] == 0, "none for a crawl, and none that stick to a wet road",
             double(slow[0] + wet[0]));
        need(later[0] == 0, "and all of them come down", double(later[0]));
    }
    return bad != 0;
}
