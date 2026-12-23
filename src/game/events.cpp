#include "game/events.hpp"
const std::vector<Event>& events() {
    static const std::vector<Event> all = {
        {"uhuru-loop",
         "Uhuru Loop",
         "Twice round the middle of town. Everybody starts here.",
         Kind::Circuit,
         {{-140, 0}, {280, 0}, {280, 280}, {-140, 280}},
         2,
         3,
         .43f,
         1,
         3000,
         260},
        {"first-duel",
         "Wanjiku's Dare",
         "One car, one road, out of town and back into the lights.",
         Kind::Duel,
         {{0, -780}, {0, 280}, {560, 280}, {560, -420}},
         1,
         1,
         .48f,
         1,
         2500,
         240},
        {"moi-slide",
         "Moi Avenue Slide",
         "Nobody is racing you. Everybody is watching you.",
         Kind::Drift,
         {{-420, -140}, {280, -140}, {280, 280}},
         1,
         0,
         0,
         1,
         2800,
         300},
        {"tea-run",
         "Tea Run",
         "The Majani loop with the leaf lorries still on it.",
         Kind::Circuit,
         {{727, -3000}},
         1,
         3,
         .56f,
         2,
         6500,
         480},
        {"beat-the-lights",
         "Beat the Lights",
         "Straight through town against the clock.",
         Kind::Clock,
         {{-560, 140}, {420, 140}, {420, -420}, {-280, -420}},
         1,
         0,
         .66f,
         2,
         5000,
         420},
        {"down-the-rift",
         "Down the Rift",
         "Three hundred metres down the wall of the valley. Brakes are advised.",
         Kind::Sprint,
         {{-780, 0}, {-3700, 420}},
         1,
         3,
         .66f,
         3,
         9000,
         640},
        {"old-town-knot",
         "The Knot",
         "Mji Mkongwe at night, where two cars fit if both breathe in.",
         Kind::Circuit,
         {{3620, 790}, {4040, 790}, {4040, 1050}, {3620, 1050}},
         3,
         2,
         .62f,
         3,
         8500,
         620},
        {"coast-dash",
         "Coast Dash",
         "City lights to sea air.",
         Kind::Sprint,
         {{780, 0}, {3560, 660}},
         1,
         4,
         .70f,
         4,
         14000,
         820},
        {"salt-king",
         "Salt King",
         "Across the edge of Chumvi, flat out, dust like a wall.",
         Kind::Sprint,
         {{-3700, 420}, {-4260, 1100}, {-5104, 1905}, {-4100, 2400}},
         1,
         4,
         .70f,
         5,
         17000,
         960},
        {"majani-master",
         "Majani Master",
         "The tea loop again, against someone who was born on it.",
         Kind::Duel,
         {{727, -3000}},
         1,
         1,
         .80f,
         5,
         18000,
         1000},
        {"river-run",
         "River Run",
         "Follow the Mto track. Some of it is under water.",
         Kind::Sprint,
         {{1450, 90}, {1500, 3350}},
         1,
         3,
         .68f,
         6,
         21000,
         1100},
        {"volcano",
         "Mlima Moto",
         "Up the volcano road until the grass gives up.",
         Kind::Clock,
         {{700, -3360}, {-2250, -3900}, {-3680, -4560}},
         1,
         0,
         .78f,
         7,
         26000,
         1300},
        {"night-of-kings",
         "Night of Kings",
         "The whole city, five of its best, three laps.",
         Kind::Circuit,
         {{-560, 0}, {560, 0}, {560, 420}, {-560, 420}},
         3,
         5,
         .84f,
         8,
         42000,
         1900},
    };
    return all;
}
const char* kindName(Kind k) {
    static const char* n[] = {"Circuit", "Sprint", "Duel", "Drift", "Against the clock"};
    return n[int(k)];
}
/// Moves the beginning of a route to where the grid and the first hundred metres are straightest.
static Route startOnStraight(Route r) {
    constexpr int kBefore = kStartLine, kAfter = 40;
    const int n = int(r.p.size()), last = r.loop ? n : std::min(n - 200, 160); // a sprint may only lose a little
    int best = 0;
    float least = 1e9f;
    for (int from = 0; from < last; ++from) {
        float bend = 0;
        for (int i = 0; i < kBefore + kAfter; ++i)
            bend += std::fabs(r.at(from + i).curve);
        bend += r.loop ? 0 : float(from) * .0004f; // given the choice, start where the race says it does
        if (bend < least - 1e-4f) {
            least = bend;
            best = from;
        }
    }
    if (r.loop) {
        std::rotate(r.p.begin(), r.p.begin() + best, r.p.end());
        std::rotate(r.half.begin(), r.half.begin() + best, r.half.end());
    } else {
        r.p.erase(r.p.begin(), r.p.begin() + best);
        r.half.erase(r.half.begin(), r.half.begin() + best);
    }
    return r;
}
Route raceRoute(const World& w, const Event& e) {
    std::vector<Spot> at, all;
    for (auto& [x, z] : e.stops)
        at.push_back(w.nearest(x, z, 420));
    for (const Spot& s : at)
        if (s.road < 0)
            return {};
    if (at.size() == 1) { // a single place on a closed road means once round it
        const Road& r = w.roads[size_t(at[0].road)];
        const int n = int(r.p.size());
        for (int i = 0; i < n; ++i)
            all.push_back({at[0].road, (at[0].i + i) % n, 0});
        return startOnStraight(Route(w, all, true));
    }
    const bool closed = e.kind == Kind::Circuit;
    for (size_t k = 0; k + 1 < at.size() + (closed ? 1 : 0); ++k) {
        const auto leg = w.path(at[k], at[(k + 1) % at.size()]);
        if (leg.empty())
            return {};
        all.insert(all.end(), leg.begin() + (k ? 1 : 0), leg.end());
    }
    if (closed && all.size() > 1)
        all.pop_back();
    // A place just off a junction makes the shortest way go there and straight back. Where the line turns on the spot,
    // take out everything that lies on top of itself.
    auto at2 = [&](long k) {
        return w.at(all[size_t((k % long(all.size()) + long(all.size())) % long(all.size()))]).p;
    };
    auto gap = [&](long a, long b) { return std::hypot(at2(a).x - at2(b).x, at2(a).z - at2(b).z); };
    for (bool cut = true; cut && all.size() > 60;) {
        cut = false;
        const long n = long(all.size());
        for (long k = closed ? 0 : 3; k < (closed ? n : n - 3) && !cut; ++k) {
            if (gap(k - 3, k + 3) > 3.5f)
                continue;
            long l = k - 3, r = k + 3;
            while (r - l < n / 2 && (closed || (l > 1 && r < n - 2)) && gap(l - 1, r + 1) < 3.5f)
                --l, ++r;
            std::vector<Spot> kept;
            for (long q = r; q < l + n; ++q)
                if (closed || q < n)
                    kept.push_back(all[size_t(q % n)]);
            if (!closed)
                kept.insert(kept.begin(), all.begin(), all.begin() + l + 1);
            all = std::move(kept);
            cut = true;
        }
    }
    return startOnStraight(Route(w, all, closed));
}
float pace(const Route& r, float push, int laps) {
    const int n = int(r.p.size());
    if (n < 3)
        return 0;
    std::vector<float> v(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i)
        v[size_t(i)] = std::min(58.f, std::sqrt(10.6f * push / std::max(std::fabs(r.at(i).curve), 1e-4f)));
    for (int turn = 0; turn < 2; ++turn) { // braking into bends, then pulling out of them
        for (int i = 2 * n - 1; i > 0; --i)
            if (r.loop || i % n)
                v[size_t((i - 1) % n)] = std::min(
                    v[size_t((i - 1) % n)], std::sqrt(v[size_t(i % n)] * v[size_t(i % n)] + 2 * 7 * World::kStep));
        if (!r.loop)
            v[0] = 1;
        for (int i = 1; i < 2 * n; ++i)
            if (r.loop || i % n) {
                const float was = v[size_t((i - 1) % n)], pull = std::min(5.f, 190 / std::max(was, 8.f));
                v[size_t(i % n)] = std::min(v[size_t(i % n)], std::sqrt(was * was + 2 * pull * World::kStep));
            }
    }
    float t = 0;
    for (float s : v)
        t += World::kStep / std::max(2.f, s);
    return t * float(laps) + 3;
}
