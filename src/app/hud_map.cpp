// The small map in the corner.
#include "app/hud.hpp"
#include "app/icons.hpp"
/// The map: only the roads, turning with you, clear just ahead and almost gone at the rim. It sits in a dish of night
/// with a woven rim, and the rim knows where north is.
void Hud::minimap(const Game& g, V3 at, V3 heading, V3 facing) {
    const float rad = 112 * k, cx = 158 * k, cy = Y - 154 * k,
                zoom = k * (g.foot.out() ? .85f : mix(.42f, .25f, clamp01(g.car.speed() / 65)));
    const V3 f = norm(V3{heading.x, 0, heading.z}), r{-f.z, 0, f.x}, mid = at + f * (rad * .30f / zoom);
    const float in = arrive(0, mapAge += step),
                north = std::atan2(-r.z, f.z * -1.f); // north on the dish, from straight up
    dish({cx, cy, 0}, rad + 13 * k, ink::Night.fade(.74f * in));
    const Ink dye[] = {ink::Hot, ink::Teal, ink::Rose};
    for (int i = 0; i < 48; ++i) {
        const float a = .1308997f * float(i) + north, big = i % 12 == 0 ? 6.f : 3.6f, ca = std::sin(a),
                    sa = -std::cos(a);
        const V3 o{cx + ca * (rad + 5 * k), cy + sa * (rad + 5 * k), 0}, u = V3{ca, sa, 0} * (big * k),
                                                                         v = V3{-sa, ca, 0} * (big * .8f * k);
        if (i) // where north would be there is a letter instead
            quad(o + u, o + v, o - u, o - v, (i % 12 ? dye[i % 3].fade(.75f) : ink::Paper).fade(in));
        else {
            disc(o, 10 * k, ink::Night.fade(in));
            t.text(t.small, o.x, o.y + 5.5f * k, "N", ink::Paper.fade(in), .5f);
        }
    }
    used.push_back({"map", cx - rad - 15 * k, cy - rad - 15 * k, 2 * rad + 30 * k, 2 * rad + 30 * k});
    auto on = [&](V3 p) {
        const V3 d = p - mid;
        return V3{cx + dot(d, r) * zoom, cy - dot(d, f) * zoom, 0};
    };
    auto rim = [&](V3 q) { return smooth(rad, rad * .78f, std::hypot(q.x - cx, q.y - cy)); };
    auto ribbon = [&](V3 a, V3 b, float w, const Ink& c) { this->ribbon(a, b, w * k, c, rim(a), rim(b)); };
    const World& w = g.world;
    const float reach = rad / zoom;
    for (int pass = 0; pass < 2; ++pass)
        for (int tz = w.tileOf(mid.z - reach); tz <= w.tileOf(mid.z + reach); ++tz)
            for (int tx = w.tileOf(mid.x - reach); tx <= w.tileOf(mid.x + reach); ++tx)
                for (auto& [n, from] : w.roadsIn(tx, tz)) {
                    const Road& road = w.roads[size_t(n)];
                    const bool big = road.kind == RoadKind::Highway || road.kind == RoadKind::Avenue,
                               mine = !g.race && n == g.car.here.road;
                    const Ink c = pass ? ink::Paper.fade(mine ? .75f : big ? .46f : .28f) : Ink{{0, 0, .02f, .26f}};
                    for (int i = from; i < from + 24; i += 4)
                        ribbon(on(road.at(i).p), on(road.at(i + 4).p), (big ? 2.f : 1.4f) + (pass ? 0 : 2), c);
                }
    if (g.race || g.guide.on()) {
        const Route& way = g.race ? g.race->route : g.guide.route;
        const int here = g.race ? g.race->all[0].at : g.guide.at, n = int(way.p.size());
        for (int i = -20; i < 320; i += 4) {
            if (!way.loop && (here + i < 0 || here + i + 4 >= n))
                continue;
            const RoadPoint& a = way.at(here + i);
            const float tight = smooth(1 / 80.f, 1 / 22.f, std::fabs(a.curve)),
                        dim = i < 0 ? .3f : mix(1, .5f, float(i) / 320);
            ribbon(on(a.p), on(way.at(here + i + 4).p), 2.6f,
                   {{1, mix(.86f, .42f, tight), mix(.62f, .14f, tight), dim}});
        }
    }
    auto spot = [&](V3 p, float size, const Ink& c) {
        const V3 q = on(p);
        if (const float a = rim(q); a > 0)
            disc(q, size * k, c.fade(a));
    };
    for (const Mover& m : g.traffic.all)
        spot(m.pos, m.ride == Ride::Boda ? 1.8f : 2.6f, ink::Paper.fade(.5f));
    if (g.police.state == Police::State::Search) { // where they will be looking
        const V3 q = on(g.police.last);
        for (int i = 0; i < 28; i += 2) {
            const float a = .2243995f * float(i), b = a + .2243995f, r = 90 * zoom;
            ribbon(q + V3{std::cos(a) * r, std::sin(a) * r, 0}, q + V3{std::cos(b) * r, std::sin(b) * r, 0}, 1.8f,
                   ink::Red.fade(.8f));
        }
    }
    for (auto& c : g.police.cops)
        if (!c->wreck)
            spot(c->car.pos, 4.2f,
                 g.police.state == Police::State::Quiet ? ink::Dim
                 : std::fmod(throb, .5f) < .25f         ? ink::Red
                                                        : Ink{{.35f, .52f, 1, 1}});
    if (g.race)
        for (auto& v : g.race->rivals)
            spot(v->car.pos, 4, ink::Hot);
    else
        for (const Event& e : events()) { // race starts show at the rim too, so there is always somewhere to go
            if (g.busy())
                break;
            const V3 d = g.startOf(e) - mid;
            const float l = std::max(1.f, len(d)), edge = reach * .62f;
            const V3 q = on(l > edge ? mid + d * (edge / l) : g.startOf(e));
            if (l < 2600)
                disc(q, (l > edge ? 2.6f : 4.5f) * k,
                     g.open(e) ? ink::Violet.fade(l > edge ? .55f : 1) : ink::Dim.fade(.35f));
        }
    if (g.rivalry.them) { // whoever is out tonight: easy to tell from the rest, and easy to find
        const V3 p = g.rivalry.them->car.pos, d = p - mid;
        const float l = std::max(1.f, len(d)), edge = reach * .62f;
        const V3 q = on(l > edge ? mid + d * (edge / l) : p);
        disc(q, 8 * k, ink::Night.fade(.75f));
        icon(*this, Icon::Duel, q.x, q.y, 11 * k, ink::Hot);
    }
    if (g.foot.out()) { // the car, waiting where you left it
        const V3 d = g.car.pos - mid;
        const float l = std::max(1.f, len(d)), edge = reach * .62f;
        const V3 q = on(l > edge ? mid + d * (edge / l) : g.car.pos);
        disc(q, 7 * k, ink::Night.fade(.75f));
        icon(*this, Icon::Race, q.x, q.y, 9 * k, ink::Paper);
    }
    for (size_t i = 1; i < g.foot.folk.all.size(); ++i)
        if (const Body& o = g.foot.folk.all[i]; !o.out)
            spot(o.pos, 3.2f, ink::Red);
    if (g.guide.on() && !g.race) { // where you are going, on the rim until it is near
        const V3 d = g.guide.goal - mid;
        const float l = std::max(1.f, len(d)), edge = reach * .62f;
        const V3 q = on(l > edge ? mid + d * (edge / l) : g.guide.goal);
        disc(q, 9 * k, ink::Night.fade(.75f));
        icon(*this, Icon::Goal, q.x, q.y, (13 + 1.5f * std::sin(mapAge * 3)) * k, ink::Hot);
    }
    if (!g.race && !g.busy())
        for (const Job& j : jobs())
            if (g.work.open(j, g.me) && !g.me.jobs.contains(j.id)) { // someone with work
                const V3 p = g.work.stands(j), d = p - mid;
                const float l = std::max(1.f, len(d)), edge = reach * .62f;
                if (l < 1800) {
                    const V3 q = on(l > edge ? mid + d * (edge / l) : p);
                    icon(*this, Icon::Job, q.x, q.y, (l > edge ? 9 : 13) * k, ink::Teal);
                }
            }
    const V3 q = on(at), h{dot(facing, r), -dot(facing, f), 0}, s{-h.y, h.x, 0};
    for (int pass = 0; pass < 2; ++pass) {
        const float z = 7.5f * k * (pass ? 1.f : 1.55f);
        quad(q + h * (z * 1.25f), q - h * (z * .8f) - s * (z * .8f), q - h * (z * .35f),
             q - h * (z * .8f) + s * (z * .8f), pass ? ink::Hot : Ink{{.02f, .02f, .03f, .55f}});
    }
}
