// Builds tiles the way the game does while driving and says how heavy they are and how long they take.
#include "render/pieces.hpp"
#include "render/tilemesh.hpp"

#include <chrono>
#include <cstdio>
#include <set>
namespace {
/// Cutting a square up must lose nothing, and every corner of a piece must lie inside one of that piece's boxes: a hole
/// there would make a building vanish.
bool cutsWell(const Shape& whole) {
    std::vector<Vtx> v = whole.v;
    std::vector<unsigned> i = whole.i;
    const Pieces pieces = cut(v, i);
    std::multiset<std::array<unsigned, 3>> before, after;
    for (size_t k = 0; k + 2 < whole.i.size(); k += 3)
        before.insert({whole.i[k], whole.i[k + 1], whole.i[k + 2]});
    bool ok = true;
    for (const Piece& p : pieces) {
        for (int k = p.first; k < p.first + p.count; ++k) {
            const V3 at = v[i[size_t(k)]].p;
            bool inside = false;
            for (int b = p.boxFirst; b < p.boxFirst + p.boxCount && !inside; b += 36) {
                const V3 lo = v[i[size_t(b)]].p, hi = v[i[size_t(b)] + 7].p; // corners 0 and 7
                inside = at.x > lo.x && at.y > lo.y && at.z > lo.z && at.x < hi.x && at.y < hi.y && at.z < hi.z;
            }
            ok &= inside && p.gap(at) == 0;
            if (k % 3 == 0)
                after.insert({i[size_t(k)], i[size_t(k) + 1], i[size_t(k) + 2]});
        }
    }
    return ok && before == after;
}
} // namespace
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
            if (d != Detail::Far && !cutsWell(m.main)) {
                printf("FAIL %s is cut up wrongly\n", p.name);
                ok = false;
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
