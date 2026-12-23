// Follows the guide from every place to every other one, as a point sliding along the line, and holds it to what it
// says.
#include "game/guide.hpp"
#include "game/places.hpp"

#include <cstdio>
int main() {
    const World w;
    const auto all = places(w);
    int bad = 0;
    auto need = [&](bool ok, const char* what, const std::string& where) {
        if (!ok && ++bad < 25)
            printf("  FAILED: %s (%s)\n", what, where.c_str());
    };
    for (const Place& p : all) {
        need(p.road.road >= 0, "the place has no road", p.id);
        need(!w.ground(p.door.x, p.door.z).road, "the door stands in the road", p.id);
        std::vector<Solid> s;
        w.solids(p.door, 3, s);
        for (const Solid& o : s) {
            const V3 d = p.door - o.o;
            need(o.round ? std::hypot(d.x, d.z) > o.w + .3f
                         : std::fabs(dot(d, o.x)) > o.w + .3f || std::fabs(dot(d, o.z)) > o.d + .3f,
                 "the door is inside something", p.id);
        }
        printf("%-10s %-22s %6.0f %6.0f  %s\n", p.id, p.name, p.door.x, p.door.z, w.placeName(p.door.x, p.door.z));
    }
    int turns = 0, trips = 0;
    float far = 0;
    for (const Place& a : all)
        for (const Place& b : all) {
            if (&a == &b)
                continue;
            const std::string trip = std::string(a.id) + " to " + b.id;
            Guide g(w);
            const RoadPoint& q = w.at(a.road);
            g.to(q.p, q.dir, b.door, b.name);
            need(g.route.p.size() > 5, "no way found", trip);
            if (g.route.p.size() <= 5)
                continue;
            ++trips;
            const Route line = g.route;
            far = std::max(far, line.length());
            const V3 end = line.p.back().p;
            need(std::hypot(end.x - b.door.x, end.z - b.door.z) < 45, "the line ends somewhere else", trip);
            Guide::Turn told;
            int toldAt = -1;
            float last = 1e9f;
            for (int i = 2; i < int(line.p.size()) - 8; i += 2) {
                g.update(line.at(i).p, line.at(i).dir, .25f);
                need(g.left <= last + 5, "the distance grows", trip);
                last = g.left;
                if (g.next.way && g.next.way != 2 && g.next.metres < 70 && toldAt < 0)
                    told = g.next, toldAt = i + int(g.next.metres / World::kStep);
                if (toldAt >= 0 && i > toldAt + 9) { // it said a turn was here: was it, and that way?
                    const float bend = cross(line.at(toldAt - 7).dir, line.at(toldAt + 9).dir).y;
                    need(told.way * bend < -.2f, "told to turn the wrong way", trip);
                    toldAt = -1;
                    ++turns;
                }
            }
            need(g.found == 1, "it lost its own line", trip);
        }
    { // take a wrong street: it finds another way instead of sulking
        Guide g(w);
        const RoadPoint& q = w.at(all[0].road);
        g.to(q.p, q.dir, all[7].door, all[7].name);
        const V3 lost{q.p.x + 260, 0, q.p.z + 130};
        for (int i = 0; i < 20; ++i)
            g.update(lost, {1, 0, 0}, .25f);
        need(g.found == 2, "a wrong turn is not noticed once", "reroute");
        need(g.route.p.size() > 5 && std::hypot(g.route.p[0].p.x - lost.x, g.route.p[0].p.z - lost.z) < 80,
             "the new way does not start here", "reroute");
    }
    printf("%d trips, the longest %.1f km, %d turns told, %d faults\n", trips, far / 1000, turns, bad);
    return bad != 0;
}
