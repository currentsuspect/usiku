// What a dare looks like on the road: paint across it, or along its edges, and a string of lights to see it by.
#include "app/street.hpp"
void Street::dares(const Game& g, Moment& now) {
    if (g.race || g.mode != Game::Mode::Drive)
        return;
    const World& w = g.world;
    auto strip = [&](const RoadPoint& a, const RoadPoint& b, float x0, float x1, V3 c, float solid) {
        auto on = [&](const RoadPoint& p, float x) {
            const V3 q = p.p + p.right * x;
            return V3{q.x, w.height(q.x, q.z) + .035f, q.z};
        };
        now.paint.push_back({{on(a, x0), on(a, x1), on(b, x1), on(b, x0)}, {c.x, c.y, c.z, solid}});
    };
    const V3 paper{.80f, .74f, .64f}, teal{.05f, .46f, .44f}, hot{.80f, .24f, .05f}, rose{.75f, .14f, .30f};
    for (const Dare& d : g.dares.all) {
        if (d.kind == Dare::Sight || d.way < 0)
            continue;
        const Road& r = w.roads[size_t(d.way)];
        const float away = len(d.at - now.middle), length = World::kStep * float(d.to - d.from);
        if (away > 420 + length / 2)
            continue;
        const bool all = g.dares.stars(d, g.me) == 3;
        if (d.kind == Dare::Fast) {
            if (away < 160) { // three rows of squares, as straight as somebody could manage at night
                const RoadPoint& p = r.at(d.from);
                const int n = int(2 * (r.half - .3f) / .9f);
                for (int row = 0; row < 3; ++row)
                    for (int i = 0; i < n; ++i) {
                        RoadPoint a = p, b = p;
                        a.p += p.dir * (1.8f * float(row) - 2.7f), b.p += p.dir * (1.8f * float(row) - .9f);
                        const float x = (float(i) - float(n) / 2) * .9f;
                        strip(a, b, x, x + .9f, (i + row) & 1 ? (all ? hot : teal) : paper, .82f);
                    }
            }
            now.arches.push_back({d.at - r.at(d.from).right * (r.half + 2), d.at + r.at(d.from).right * (r.half + 2),
                                  all ? V3{1, .45f, .10f} : V3{.10f, .85f, .80f}});
            continue;
        }
        for (int i = d.from; i < d.to; i += 2) { // kerbs of paint all the way round
            if (len(r.at(i).p - now.middle) > 130)
                continue;
            const V3 c = i / 2 % 2 ? paper : all ? hot : rose;
            for (float s : {-1.f, 1.f})
                strip(r.at(i), r.at(i + 2), s * (r.half - .15f), s * (r.half - .55f), c, .8f);
        }
        for (int i : {d.from, d.to})
            now.arches.push_back({r.at(i).p - r.at(i).right * (r.half + 2), r.at(i).p + r.at(i).right * (r.half + 2),
                                  all ? V3{1, .45f, .10f} : V3{1, .22f, .50f}});
    }
}
