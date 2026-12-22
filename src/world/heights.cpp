#include "world/world.hpp"
// How rivers, roads and junctions get their heights, slopes and banking.
/// Rivers run downhill and end at the sea.
void World::settleRivers() {
    for (auto& r : rivers) {
        const size_t n = r.p.size();
        for (auto& v : r.p)
            v.y = baseLand(v.x, v.z) - 3;
        for (int s = 0; s < 600; ++s)
            for (size_t i = 1; i + 1 < n; ++i)
                r.p[i].y = (r.p[i - 1].y + r.p[i + 1].y) / 2;
        for (size_t i = 1; i < n; ++i)
            r.p[i].y = std::min(r.p[i].y, r.p[i - 1].y);
        for (auto& v : r.p)
            v.y = std::max(v.y, kSea);
        for (int s = 0; s < 40; ++s)
            for (size_t i = 1; i + 1 < n; ++i)
                r.p[i].y = (r.p[i - 1].y + 2 * r.p[i].y + r.p[i + 1].y) / 4;
    }
}
static float steepest(RoadKind k) {
    switch (k) {
    case RoadKind::Highway:
        return .085f;
    case RoadKind::Track:
        return .15f;
    case RoadKind::Rural:
        return .11f;
    default:
        return .07f;
    }
}
/// Gives every road a height that follows the land but never climbs faster than its kind allows, and is equal wherever
/// roads meet. A height field that climbs at most g is squeezed between two envelopes: the lowest curve that stays
/// above the land and the highest that stays below it. Their middle keeps the limit too. Because the envelopes spread
/// through junctions, the limit holds across the whole network at once.
void World::settleHeights() {
    using Field = std::vector<std::vector<float>>;
    const size_t R = roads.size();
    Field base(R), pin(R), least(R); // pin: exact heights (NaN where free). least: at least this high.
    for (size_t k = 0; k < R; ++k) {
        const Road& r = roads[k];
        for (const auto& q : r.p) {
            float level = 0;
            const float d = river(q.p.x, q.p.z, level);
            const bool ford = r.kind == RoadKind::Track && d < 2;
            base[k].push_back(q.p.y);
            pin[k].push_back(fixed[k] ? q.p.y : ford ? level - .28f : NAN);
            least[k].push_back(r.kind != RoadKind::Track && d < 14 ? level + 5 : 1.2f);
        }
    }
    // Spreads values along the network: up = false keeps the lowest of "value + climb", up = true the highest of "value
    // - climb".
    auto spread = [&](Field& f, bool up) {
        const float sg = up ? -1.f : 1.f;
        auto pull = [&](float& to, float from, float climb) {
            const float v = from + sg * climb;
            if (up ? v > to : v < to)
                to = v;
        };
        for (int round = 0; round < 24; ++round) {
            for (size_t k = 0; k < R; ++k) {
                auto& h = f[k];
                const int n = int(h.size()), turns = roads[k].loop ? 2 : 1;
                const float g = steepest(roads[k].kind) * kStep;
                for (int i = 1; i < n * turns; ++i)
                    pull(h[size_t(i % n)], h[size_t((i - 1) % n)], g);
                for (int i = n * turns - 2; i >= 0; --i)
                    pull(h[size_t(i % n)], h[size_t((i + 1) % n)], g);
            }
            float moved = 0;
            for (auto& j : junctions) {
                float v = up ? -1e9f : 1e9f;
                for (auto& [k, i] : j.on)
                    pull(v, f[size_t(k)][size_t(i)], 0);
                for (auto& [k, i] : j.on) {
                    float& h = f[size_t(k)][size_t(i)];
                    moved = std::max(moved, std::fabs(h - v));
                    h = v;
                }
            }
            if (moved < .01f)
                break;
        }
    };
    auto like = [&](auto&& value) {
        Field f(R);
        for (size_t k = 0; k < R; ++k)
            for (size_t i = 0; i < base[k].size(); ++i)
                f[k].push_back(value(k, i));
        return f;
    };
    Field above = like([&](size_t k, size_t i) { return base[k][i]; }), below = above;
    spread(below, false);
    spread(above, true);
    Field pinLow = like([&](size_t k, size_t i) { return std::isnan(pin[k][i]) ? -1e9f : pin[k][i]; });
    Field pinHigh = like([&](size_t k, size_t i) { return std::isnan(pin[k][i]) ? 1e9f : pin[k][i]; });
    spread(pinLow, true);
    spread(pinHigh, false);
    spread(least, true);
    for (size_t k = 0; k < R; ++k)
        for (size_t i = 0; i < base[k].size(); ++i) {
            const float h = std::max((above[k][i] + below[k][i]) / 2, least[k][i]);
            roads[k].p[i].p.y = std::min(std::max(h, pinLow[k][i]), pinHigh[k][i]);
        }
}
/// Rounds the corners the envelopes leave, keeping junctions level.
void World::easeHeights() {
    std::vector<float> h;
    struct Ford {
        size_t road, i;
        float bed;
    };
    std::vector<Ford> fords; // where tracks go through water: smoothing must not sink them
    for (size_t k = 0; k < roads.size(); ++k)
        if (roads[k].kind == RoadKind::Track)
            for (size_t i = 0; i < roads[k].p.size(); ++i) {
                float level = 0;
                if (river(roads[k].p[i].p.x, roads[k].p[i].p.z, level) < 14)
                    fords.push_back({k, i, level - .34f});
            }
    for (int round = 0; round < 24; ++round) {
        for (size_t k = 0; k < roads.size(); ++k) {
            Road& r = roads[k];
            if (fixed[k])
                continue;
            const int n = int(r.p.size());
            h.resize(size_t(n));
            for (int pass = 0; pass < 6; ++pass) {
                for (int i = 0; i < n; ++i)
                    h[size_t(i)] = (r.at(i - 1).p.y + 2 * r.at(i).p.y + r.at(i + 1).p.y) / 4;
                for (int i = 0; i < n; ++i)
                    r.p[size_t(i)].p.y = h[size_t(i)];
            }
        }
        for (const Ford& f : fords)
            roads[f.road].p[f.i].p.y += std::max(0.f, f.bed - roads[f.road].p[f.i].p.y) * .5f;
        for (auto& j : junctions) {
            float sum = 0, weight = 0;
            for (auto& [k, i] : j.on) {
                const float w = fixed[size_t(k)] ? 1000.f : 1.f;
                sum += w * roads[size_t(k)].p[size_t(i)].p.y;
                weight += w;
            }
            j.p.y = sum / weight;
            for (auto& [k, i] : j.on) {
                if (fixed[size_t(k)])
                    continue;
                Road& r = roads[size_t(k)];
                const float lift = j.p.y - r.p[size_t(i)].p.y;
                for (int e = -14; e <= 14; ++e) // share the difference out over 28 m each way
                    if (i + e >= 0 && i + e < int(r.p.size()))
                        r.p[size_t(i + e)].p.y += lift * smooth(14, 0, float(std::abs(e)));
            }
        }
    }
}
/// Directions, bends and banking, once positions are final.
void World::frameRoads() {
    for (Road& r : roads) {
        const int n = int(r.p.size());
        auto heading = [&](int i) {
            V3 e = r.at(i + 3).p - r.at(i - 3).p;
            e.y = 0;
            return norm(e);
        };
        for (int i = 0; i < n; ++i) {
            RoadPoint& q = r.p[size_t(i)];
            q.dir = norm(r.at(i + 1).p - r.at(i - 1).p);
            q.curve = -cross(heading(i - 3), heading(i + 3)).y / (6 * kStep);
            float level = 0;
            r.bridge[size_t(i)] = r.kind != RoadKind::Track && river(q.p.x, q.p.z, level) < 16;
        }
        if (!r.isStreet())
            for (int i = 0; i < n; ++i) {
                float sum = 0;
                for (int e = -10; e <= 10; ++e)
                    sum += r.at(i + e).curve;
                r.p[size_t(i)].bank = std::clamp(sum / 21 * 4.5f, -.085f, .085f);
            }
    }
    for (auto& j : junctions)
        for (auto& [k, i] : j.on)
            for (int e = -16; e <= 16; ++e)
                if (Road& r = roads[size_t(k)]; i + e >= 0 && i + e < int(r.p.size()))
                    r.p[size_t(i + e)].bank *= smooth(4, 16, float(std::abs(e)));
    for (Road& r : roads)
        for (auto& q : r.p)
            q.right = norm(norm(cross(q.dir, {0, 1, 0})) - V3{0, 1, 0} * q.bank);
}
/// Lets anyone find the road samples near a place without searching them all.
void World::indexRoads() {
    hw = int(2 * kReach / kHash) + 1;
    hash.assign(size_t(hw) * size_t(hw), {});
    for (size_t k = 0; k < roads.size(); ++k)
        for (size_t i = 0; i < roads[k].p.size(); ++i) {
            const V3 p = roads[k].p[i].p;
            const float w = roads[k].half + 17;
            auto at = [&](float v) { return std::clamp(int((v + kReach) / kHash), 0, hw - 1); };
            for (int z = at(p.z - w); z <= at(p.z + w); ++z)
                for (int x = at(p.x - w); x <= at(p.x + w); ++x)
                    hash[size_t(z * hw + x)].push_back({int(k), int(i)});
        }
}
