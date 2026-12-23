// Every tape can be stood beside, walked to and driven near; finding them pays once; the save remembers.
#include "game/game.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <set>
namespace {
/// Looks for the nearest place to the hint that can be walked to from the road, on a one metre grid.
bool place(const World& w, const Tape& t, V3& at) {
    constexpr int R = 110, N = 2 * R + 1;
    const size_t n = size_t(N) * size_t(N);
    std::vector<uint8_t> shut(n), seen(n);
    std::vector<float> high(n), room(n, 9);
    auto id = [&](int i, int j) { return size_t(j) * size_t(N) + size_t(i); };
    const float x0 = std::round(t.x) - R, z0 = std::round(t.z) - R;
    std::vector<Solid> solid;
    w.solids({t.x, 0, t.z}, R * 1.5f, solid);
    std::vector<int> open;
    for (int j = 0; j < N; ++j)
        for (int i = 0; i < N; ++i) {
            const Ground g = w.ground(x0 + float(i), z0 + float(j));
            high[id(i, j)] = g.height;
            shut[id(i, j)] = g.water > .15f || g.surface == Surface::Water;
            if (g.road && !shut[id(i, j)])
                open.push_back(j * N + i), seen[id(i, j)] = 1;
        }
    for (const Solid& s : solid) {
        const float reach = (s.round ? s.w : std::hypot(s.w, s.d)) + 3;
        for (int j = std::max(0, int(s.o.z - reach - z0)); j <= std::min(N - 1, int(s.o.z + reach - z0) + 1); ++j)
            for (int i = std::max(0, int(s.o.x - reach - x0)); i <= std::min(N - 1, int(s.o.x + reach - x0) + 1); ++i) {
                const V3 d{x0 + float(i) - s.o.x, 0, z0 + float(j) - s.o.z};
                const float gap = s.round ? std::hypot(d.x, d.z) - s.w
                                          : std::max(std::fabs(dot(d, s.x)) - s.w, std::fabs(dot(d, s.z)) - s.d);
                room[id(i, j)] = std::min(room[id(i, j)], gap);
            }
    }
    for (size_t k = 0; k < open.size(); ++k) {
        const int i = open[k] % N, j = open[k] / N;
        for (auto [di, dj] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
            const int a = i + di, b = j + dj;
            if (a < 0 || b < 0 || a >= N || b >= N || seen[id(a, b)] || shut[id(a, b)] || room[id(a, b)] < .6f ||
                std::fabs(high[id(a, b)] - high[id(i, j)]) > .8f)
                continue;
            seen[id(a, b)] = 1;
            open.push_back(b * N + a);
        }
    }
    float best = 1e9f;
    for (int j = 2; j < N - 2; ++j)
        for (int i = 2; i < N - 2; ++i) {
            const float x = x0 + float(i), z = z0 + float(j), r = room[id(i, j)];
            if (!seen[id(i, j)] || r < 1 || std::fabs(high[id(i + 1, j)] - high[id(i - 1, j)]) > .9f ||
                std::fabs(high[id(i, j + 1)] - high[id(i, j - 1)]) > .9f || w.clear(x, z) < t.away)
                continue;
            // Beside something is better than in the middle of nothing
            const float score = std::hypot(x - t.x, z - t.z) + (r > 3 ? 12.f : 0.f);
            if (score < best)
                best = score, at = {x, w.height(x, z), z};
        }
    return best < 1e8f;
}
} // namespace
int main() {
    int bad = 0;
    auto need = [&](bool ok, const std::string& what, double n) {
        printf("%s  %s (%.2f)\n", ok ? "  ok" : "FAIL", what.c_str(), n);
        bad += !ok;
    };
    const World world;
    const Tapes tapes(world);
    std::set<std::string> names;
    int lost = 0, tight = 0, wet = 0;
    float apart = 1e9f, longest = 0;
    for (const Tape& t : tapes.all) {
        names.insert(t.id);
        V3 better = t.at;
        const bool any = place(world, t, better);
        const float moved = any ? std::hypot(better.x - t.x, better.z - t.z) : 999;
        lost += moved > .1f;
        const Ground g = world.ground(t.at.x, t.at.z);
        const Spot road = world.nearest(t.at.x, t.at.z, 200);
        const float walk = road.road < 0 ? 999 : len(world.at(road).p - t.at);
        longest = std::max(longest, walk);
        printf("%s %-9s %6.0f %6.0f  better %6.0f %6.0f  road %3.0f m, tarmac %2.0f m  %s / %s\n",
               moved > .1f ? "MOVE " : "     ", t.id, double(t.at.x), double(t.at.z), double(better.x),
               double(better.z), double(walk), double(world.clear(t.at.x, t.at.z)), t.region,
               world.placeName(t.at.x, t.at.z));
        wet += g.water > .1f || g.road;
        std::vector<Solid> solid;
        world.solids(t.at, 6, solid);
        for (const Solid& s : solid) {
            const V3 d = t.at - s.o;
            const float gap = s.round ? std::hypot(d.x, d.z) - s.w
                                      : std::max(std::fabs(dot(d, s.x)) - s.w, std::fabs(dot(d, s.z)) - s.d);
            tight += gap < .8f;
        }
        for (const Tape& u : tapes.all)
            if (&u != &t)
                apart = std::min(apart, std::hypot(u.at.x - t.at.x, u.at.z - t.at.z));
    }
    need(tapes.all.size() == 24 && names.size() == 24, "24 tapes, each with its own name", double(names.size()));
    need(!lost, "each can be walked to from the road, and there is no better place beside it", lost);
    need(!wet, "none in the water or on the road", wet);
    need(!tight, "none stuck against a wall", tight);
    need(apart > 100, "well apart, metres", double(apart));
    need(longest < Tapes::kHeard, "each can be heard from the road, metres", double(longest));
    Game g(world);
    g.drive();
    // Hearing, finding and being paid
    const Tape& a = g.tapes.all[0];
    const long before = g.me.money;
    g.tapes.step(a.at + V3{200, 0, 0}, true, g.me, .1f);
    need(!g.tapes.near && g.me.tapes.empty(), "silence from far away", 0);
    g.tapes.step(a.at + V3{100, 0, 0}, true, g.me, .1f);
    const float weak = g.tapes.signal;
    need(g.tapes.near == &a && g.me.tapes[a.id] == 1, "the radio hears it at 100 m", double(weak));
    g.tapes.step(a.at + V3{10, 0, 0}, true, g.me, .1f);
    need(g.tapes.signal > weak + .3f && g.me.tapes[a.id] == 1, "louder close by, and not found yet",
         double(g.tapes.signal));
    g.tapes.step(a.at + V3{1, 0, 0}, true, g.me, .1f);
    g.tapes.step(a.at, true, g.me, .1f);
    need(g.me.tapes[a.id] == 2 && g.me.money - before == Tapes::kPay, "found, and paid for once",
         double(g.me.money - before));
    for (const Tape& t : g.tapes.all)
        g.tapes.step(t.at, true, g.me, .1f);
    need(g.me.money - before == 24 * Tapes::kPay + 8 * Tapes::kSetPay + Tapes::kAllPay, "every set, and all of them",
         double(g.me.money - before));
    g.tapes.hint({}, g.me);
    need(!g.tapes.told, "nothing left to tell", 0);
    const std::string file = (std::filesystem::temp_directory_path() / "usiku-tape-check.txt").string();
    g.me.tapes[a.id] = 1;
    Career back;
    need(g.me.save(file) && back.load(file) && back.tapes == g.me.tapes, "the save remembers",
         double(back.tapes.size()));
    std::filesystem::remove(file);
    return bad != 0;
}
