#include "world/world.hpp"

#include <algorithm>
#include <queue>
// Finding a way through the road network, and turning it into one smooth line to drive.
std::vector<Spot> World::path(Spot from, Spot to) const {
    // Nodes: every junction, plus the two ends. Edges run along roads between neighbours.
    struct Node {
        int road, i, j;
    };
    std::vector<std::vector<std::pair<int, int>>> onRoad(roads.size());
    for (size_t j = 0; j < junctions.size(); ++j)
        for (auto& [k, i] : junctions[j].on)
            onRoad[size_t(k)].push_back({i, int(j)});
    const int A = int(junctions.size()), B = A + 1;
    onRoad[size_t(from.road)].push_back({from.i, A});
    onRoad[size_t(to.road)].push_back({to.i, B});
    struct Edge {
        int to, road, a, b;
        float w;
    };
    std::vector<std::vector<Edge>> e(size_t(B + 1));
    for (size_t k = 0; k < roads.size(); ++k) {
        auto& l = onRoad[k];
        std::sort(l.begin(), l.end());
        const float cost = roads[k].kind == RoadKind::Track ? 1.7f : roads[k].kind == RoadKind::Street ? 1.25f : 1.f;
        auto link = [&](std::pair<int, int> a, std::pair<int, int> b, int wrap) {
            const float w = float(std::abs(b.first + wrap - a.first)) * kStep * cost + 12;
            e[size_t(a.second)].push_back({b.second, int(k), a.first, b.first + wrap, w});
            e[size_t(b.second)].push_back({a.second, int(k), b.first + wrap, a.first, w});
        };
        for (size_t q = 0; q + 1 < l.size(); ++q)
            link(l[q], l[q + 1], 0);
        if (roads[k].loop && l.size() > 1)
            link(l.back(), l.front(), int(roads[k].p.size()));
    }
    std::vector<float> d(size_t(B + 1), 1e18f);
    std::vector<std::pair<int, Edge>> via(size_t(B + 1), {-1, {}});
    using Q = std::pair<float, int>;
    std::priority_queue<Q, std::vector<Q>, std::greater<>> q;
    d[size_t(A)] = 0;
    q.push({0, A});
    while (!q.empty()) {
        auto [w, u] = q.top();
        q.pop();
        if (w > d[size_t(u)])
            continue;
        if (u == B)
            break;
        for (auto& x : e[size_t(u)])
            if (w + x.w < d[size_t(x.to)]) {
                d[size_t(x.to)] = w + x.w;
                via[size_t(x.to)] = {u, x};
                q.push({w + x.w, x.to});
            }
    }
    std::vector<Spot> out;
    if (via[size_t(B)].first < 0)
        return out;
    std::vector<Edge> chain;
    for (int u = B; u != A; u = via[size_t(u)].first)
        chain.push_back(via[size_t(u)].second);
    std::reverse(chain.begin(), chain.end());
    for (auto& c : chain) {
        const int n = int(roads[size_t(c.road)].p.size()), s = c.b >= c.a ? 1 : -1;
        for (int i = c.a; i != c.b; i += s)
            out.push_back({c.road, ((i % n) + n) % n, 0});
    }
    out.push_back(to);
    return out;
}
Route::Route(const World& w, const std::vector<Spot>& s, bool closed) : loop(closed) {
    int lastRoad = -1;
    std::vector<float> turning; // 1 where the route changes road, so only those corners get rounded
    for (auto& q : s) {
        const RoadPoint r = w.at(q);
        if (!p.empty() && std::hypot(r.p.x - p.back().p.x, r.p.z - p.back().p.z) < .8f)
            continue;
        p.push_back(r);
        half.push_back(w.roads[size_t(q.road)].half);
        turning.push_back(lastRoad >= 0 && q.road != lastRoad ? 1.f : 0.f);
        lastRoad = q.road;
    }
    std::vector<float> reach(turning.size(), 0);
    for (int i = 0; i < int(turning.size()); ++i)
        for (int e = -12; turning[size_t(i)] > 0 && e <= 12; ++e)
            if (i + e >= 0 && i + e < int(reach.size()))
                reach[size_t(i + e)] = std::max(reach[size_t(i + e)], smooth(12, 5, float(std::abs(e))));
    shape(reach);
}
void Route::shape(const std::vector<float>&
                      round) { // round the turns at junctions into a line a car can take, then measure the bends again
    const int n = int(p.size());
    if (n < 8)
        return;
    for (int pass = 0; pass < 26; ++pass) {
        auto q = p;
        for (int i = loop ? 0 : 1; i < (loop ? n : n - 1); ++i)
            q[size_t(i)].p = mix(at(i).p, at(i - 1).p * .25f + at(i).p * .5f + at(i + 1).p * .25f, round[size_t(i)]);
        p = q;
    }
    std::vector<V3> even;
    std::vector<float> eh;
    float acc = 0, want = 0;
    for (int i = 0; i < (loop ? n : n - 1); ++i) {
        const V3 a = at(i).p, b = at(i + 1).p;
        const float l = std::max(1e-4f, std::hypot(b.x - a.x, b.z - a.z));
        while (want < acc + l) {
            const float t = (want - acc) / l;
            even.push_back(mix(a, b, t));
            eh.push_back(width(i));
            want += World::kStep;
        }
        acc += l;
    }
    p.assign(even.size(), {});
    half = eh;
    for (size_t i = 0; i < even.size(); ++i)
        p[i].p = even[i];
    const int m = int(p.size());
    for (int i = 0; i < m; ++i) {
        RoadPoint& r = p[size_t(i)];
        r.dir = norm(at(i + 1).p - at(i - 1).p);
        r.right = norm(cross(r.dir, {0, 1, 0}));
        auto dirAt = [&](int q) {
            V3 e = at(q + 2).p - at(q - 2).p;
            e.y = 0;
            return norm(e);
        };
        r.curve = -cross(dirAt(i - 2), dirAt(i + 2)).y / (4 * World::kStep);
    }
}
int Route::nearest(V3 q, int hint, float* lateral) const {
    const int n = int(p.size());
    int best = std::max(0, hint);
    float bd = 1e18f;
    auto look = [&](int i) {
        const V3 o = at(i).p;
        const float d = (o.x - q.x) * (o.x - q.x) + (o.z - q.z) * (o.z - q.z);
        if (d < bd) {
            bd = d;
            best = i;
        }
    };
    if (hint >= 0) {
        const int c = hint;
        for (int k = -10; k <= 14; ++k)
            look(c + k);
        if (bd > 3600)
            hint = -1;
    }
    if (hint < 0) {
        bd = 1e18f;
        for (int i = 0; i < n; i += 3)
            look(i);
        const int c = best;
        for (int k = -3; k <= 3; ++k)
            look(c + k);
    }
    best = loop ? ((best % n) + n) % n : std::clamp(best, 0, n - 1);
    if (lateral) {
        const RoadPoint& r = at(best);
        *lateral = dot(V3{q.x - r.p.x, 0, q.z - r.p.z}, r.right);
    }
    return best;
}
void World::findJunctions() {
    auto join = [&](V3 p, int k, int i, int k2, int i2) {
        for (auto& j : junctions)
            if (std::hypot(j.p.x - p.x, j.p.z - p.z) < 14) {
                for (auto [a, b] : {std::pair{k, i}, std::pair{k2, i2}}) {
                    bool in = false;
                    for (auto& o : j.on)
                        in |= o.first == a;
                    if (!in)
                        j.on.push_back({a, b});
                }
                return;
            }
        junctions.push_back({p, {{k, i}, {k2, i2}}});
    };
    for (size_t k = 0; k < roads.size(); ++k) {
        const int n = int(roads[k].p.size());
        struct Best {
            int road;
            float d;
            int i, o;
        };
        std::vector<Best> open;
        for (int i = 0; i <= n; ++i) {
            std::vector<Best> now;
            if (i < n) {
                const V3 p = roads[k].p[size_t(i)].p;
                for (auto& r : cell(p.x, p.z)) {
                    if (r.road == int(k))
                        continue;
                    const V3 q = roads[size_t(r.road)].p[size_t(r.i)].p;
                    const float d = std::hypot(q.x - p.x, q.z - p.z);
                    if (d > 6)
                        continue;
                    bool f = false;
                    for (auto& b : now)
                        if (b.road == r.road) {
                            f = true;
                            if (d < b.d)
                                b = {r.road, d, i, r.i};
                        }
                    if (!f)
                        now.push_back({r.road, d, i, r.i});
                }
            }
            for (auto& o : open) {
                bool still = false;
                for (auto& b : now)
                    if (b.road == o.road) {
                        still = true;
                        if (o.d < b.d)
                            b = o;
                    }
                if (!still && o.road > int(k))
                    join(roads[k].p[size_t(o.i)].p, int(k), o.i, o.road, o.o);
            }
            open = now;
        }
    }
    for (auto& j : junctions) {
        float w = 0;
        for (auto& [k, i] : j.on)
            w = std::max(w, roads[size_t(k)].half);
        j.r = w * 1.45f;
        j.lights = w > 8 && j.on.size() > 1;
    }
    meets.assign(roads.size(), {});
    for (size_t j = 0; j < junctions.size(); ++j)
        for (auto& [k, i] : junctions[j].on)
            meets[size_t(k)].push_back({i, int(j)});
    for (auto& m : meets)
        std::sort(m.begin(), m.end());
}

int World::junctionAhead(int road, int i, int dir, int& at) const {
    const auto& m = meets[size_t(road)];
    if (m.empty())
        return -1;
    const int n = int(roads[size_t(road)].p.size());
    if (dir > 0) {
        for (auto& [k, j] : m)
            if (k > i)
                return at = k, j;
        return roads[size_t(road)].loop ? (at = m.front().first + n, m.front().second) : -1;
    }
    for (auto q = m.rbegin(); q != m.rend(); ++q)
        if (q->first < i)
            return at = q->first, q->second;
    return roads[size_t(road)].loop ? (at = m.back().first - n, m.back().second) : -1;
}
