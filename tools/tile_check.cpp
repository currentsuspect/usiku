// Builds tiles the way the game does while driving and says how heavy they are and how long they take.
#include "render/tilemesh.hpp"

#include <chrono>
#include <cstdio>
int main() {
    static World w;
    struct Place {
        const char* name;
        float x, z;
    };
    const Place places[] = {{"downtown", 40, 40},      {"city edge", 560, 560},  {"old town", 3800, 900},
                            {"highlands", 727, -3000}, {"escarpment", -2700, 0}, {"desert", -4230, 1300},
                            {"river", 1400, 700}};
    bool ok = true;
    for (const Place& p : places)
        for (Detail d : {Detail::Full, Detail::Mid, Detail::Far}) {
            const int tx = w.tileOf(p.x), tz = w.tileOf(p.z);
            const auto t0 = std::chrono::steady_clock::now();
            const TileMesh m = buildTile(w, tx, tz, d);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            for (const Shape* s : {&m.main, &m.close}) {
                for (const Vtx& v : s->v)
                    ok &= std::isfinite(v.p.x + v.p.y + v.p.z + v.n.x + v.n.y + v.n.z + v.u + v.v);
                for (unsigned i : s->i)
                    ok &= i < s->v.size();
            }
            printf("%-11s %s: %6zu triangles + %6zu small ones, %3zu lamps, %3zu people, %5.1f ms\n", p.name,
                   d == Detail::Full  ? "full"
                   : d == Detail::Mid ? "mid "
                                      : "far ",
                   m.main.i.size() / 3, m.close.i.size() / 3, m.lamps.size(), m.people.size(), ms);
            ok &= m.main.i.size() / 3 < (d == Detail::Full ? 60000u : d == Detail::Mid ? 14000u : 1500u);
        }
    puts(ok ? "tiles are sound" : "PROBLEM: a tile is broken or too heavy");
    return !ok;
}
