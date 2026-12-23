#include "game/guide.hpp"
void Guide::to(V3 from, V3 facing, V3 where, std::string what) {
    goal = where;
    name = std::move(what);
    going = true;
    find(from, facing);
}
void Guide::follow(Route way, V3 where, std::string what) {
    goal = where;
    name = std::move(what);
    going = true;
    route = std::move(way);
    at = 0;
    lost = wait = 0;
}
void Guide::clear() {
    going = false;
    route = Route{};
    next = {};
    left = 0;
    name.clear();
}
void Guide::find(V3 from, V3 facing) {
    ++found;
    lost = 0;
    at = 0;
    const Spot a = w.nearest(from.x, from.z, 3000), b = w.nearest(goal.x, goal.z, 3000);
    route = Route{};
    if (a.road < 0 || b.road < 0) {
        going = false;
        return;
    }
    // Leaving the way the car points saves a turn in the road, unless that is a long way round
    Spot ahead = a;
    const RoadPoint& q = w.at(a);
    const Road& r = w.roads[size_t(a.road)];
    const int step = dot(q.dir, facing) >= 0 ? 12 : -12;
    if (r.loop || (a.i + step > 0 && a.i + step < int(r.p.size()) - 1))
        ahead.i = r.loop ? (a.i + step + int(r.p.size())) % int(r.p.size()) : a.i + step;
    std::vector<Spot> one = w.path(ahead, b), two = w.path(a, b);
    if (one.size() < two.size() + 220 && one.size() > 3) {
        std::vector<Spot> lead = w.path(a, ahead);
        const bool back = one.size() > 14 && one[12].road == a.road && std::abs(one[12].i - a.i) < 4;
        if (!lead.empty() && !back) {
            lead.pop_back();
            lead.insert(lead.end(), one.begin(), one.end());
            two = std::move(lead);
        }
    }
    if (two.size() > 5)
        route = Route(w, two, false);
    look(from, facing);
}
void Guide::update(V3 pos, V3 facing, float dt) {
    if (!going)
        return;
    lost += dt;
    wait -= dt;
    if (wait > 0)
        return;
    wait = .2f;
    look(pos, facing);
}
void Guide::look(V3 pos, V3 facing) {
    left = std::hypot(goal.x - pos.x, goal.z - pos.z);
    next = {};
    const int n = int(route.p.size());
    if (n < 6)
        return;
    float off = 0;
    at = route.nearest(pos, at, &off);
    if (std::fabs(off) < 28 && !(at < 3 && std::hypot(route.p[0].p.x - pos.x, route.p[0].p.z - pos.z) > 40))
        lost = 0;
    else if (lost > 1.5f) { // took another way: that is fine, find one from here
        find(pos, facing);
        return;
    }
    left = float(n - 1 - at) * World::kStep;
    if (dot(route.at(at).dir, facing) < -.5f && left > 30) {
        next = {2, 0, ""};
        return;
    }
    // A turn is where the line bends hard at a crossing; a winding road is not a list of turns
    next = {0, left, ""};
    for (int i = at + 2; i < std::min(n - 10, at + 1500); ++i) {
        const V3 a = route.at(i - 6).dir, b = route.at(i + 8).dir;
        const float bend = cross(a, b).y, along = dot(a, b);
        if (along > .78f)
            continue;
        const Spot from = w.nearest(route.at(i - 9).p.x, route.at(i - 9).p.z, 20),
                   onto = w.nearest(route.at(i + 11).p.x, route.at(i + 11).p.z, 20);
        if (from.road == onto.road || from.road < 0 || onto.road < 0)
            continue;
        next = {bend < 0 ? 1 : -1, float(i - at) * World::kStep, w.roads[size_t(onto.road)].name.c_str()};
        return;
    }
}
