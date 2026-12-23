#include "game/race.hpp"
namespace {
const char* kNames[] = {"Wanjiku", "Baraka", "Otieno", "Zawadi", "Juma",
                        "Achieng", "Kamau",  "Neema",  "Farouk", "Atieno"};
} // namespace
Race::Race(const World& world, const Event& e, Car& player, Model model) : event(e), route(raceRoute(world, e)) {
    if (!valid())
        return;
    unsigned seed = 7;
    for (const char* c = e.id; *c; ++c)
        seed = seed * 31 + unsigned(*c);
    // Two by two behind the line, the player last: places have to be earned
    auto stand = [&](Car& c, int slot, float& lane) {
        const RoadPoint& q = route.at(kStartLine - 3 - slot * 3);
        lane = std::min(route.width(kStartLine) * .5f, 2.4f) * (slot & 1 ? 1.f : -1.f);
        c.place(world, q.p + q.right * lane, q.dir);
    };
    float lane = 0;
    for (int k = 0; k < e.rivals; ++k) {
        auto r = std::make_unique<Rival>();
        const float spread = e.rivals > 1 ? float(k) / float(e.rivals - 1) : 0; // the front of the grid is quicker
        r->name = kNames[(seed + unsigned(k) * 3) % std::size(kNames)];
        r->hue = .9f + 1.15f * float(k) + float(seed % 7) * .13f;
        r->model = model;
        r->car.s = built(model, every(std::clamp(e.level * 5 / 8, 0, 5)));
        r->driver.push = e.push * (1 - .07f * spread);
        stand(r->car, k, lane);
        r->driver.lane = lane * .45f;
        rivals.push_back(std::move(r));
    }
    stand(player, e.rivals, lane);
    all.resize(rivals.size() + 1);
    for (size_t k = 0; k < all.size(); ++k) {
        all[k].at = kStartLine - 3 - int(k ? k - 1 : rivals.size()) * 3;
        all[k].done = float(all[k].at - kStartLine);
        if (route.loop && all[k].at < 0)
            all[k].at += int(route.p.size());
    }
    if (e.kind == Kind::Clock)
        target = std::ceil(pace(route, e.push, 1) * (model == Model::Nyuki ? 1.22f : 1.f));
    if (e.kind == Kind::Drift)
        target = std::round(route.length() * .7f / 50) * 50;
}
void Race::follow(Progress& p, const Car& c, float dt) {
    if (p.time > 0)
        return;
    const int n = int(route.p.size()), at = route.nearest(c.pos, p.at, &p.lateral);
    int moved = at - p.at;
    if (route.loop)
        moved = moved > n / 2 ? moved - n : moved < -n / 2 ? moved + n : moved;
    const bool there = std::fabs(p.lateral) < route.width(at) + 16 && std::fabs(route.at(at).p.y - c.pos.y) < 12;
    p.lost = there ? 0 : p.lost + dt;
    if (there && std::abs(moved) < 40) { // cutting across the map does not count
        p.at = at;
        p.done += float(moved);
    }
    p.still = p.done > p.best + 2 ? 0 : p.still + dt;
    if (p.still <= 0)
        p.best = p.done;
    if (p.done >= whole())
        p.time = time;
}
void Race::step(const World& world, Car& player, float dt) {
    if (stage == Stage::Grid) {
        countdown -= dt;
        if (countdown <= 0)
            stage = Stage::Running;
    } else
        time += dt;
    const bool go = stage != Stage::Grid;
    for (size_t k = 0; k < rivals.size(); ++k) {
        Rival& r = *rivals[k];
        Keys keys;
        if (go) {
            // Those far ahead relax a little and those far behind try harder. A few parts in a hundred, no more.
            const float gap = (all[k + 1].done - all[0].done) * World::kStep;
            r.driver.push = event.push * (1 - .07f * float(k) / float(std::max<size_t>(1, rivals.size() - 1))) *
                            (1 - .06f * std::clamp(gap / 150, -1.f, 1.f));
            keys = r.driver(route, r.car, dt);
            if (all[k + 1].time > 0) { // finished: drive on like anybody else, as far as the road was agreed
                const bool ends = !route.loop && r.driver.at > int(route.p.size()) - 40;
                keys.gas = keys.gas && !ends && r.car.speed() < 24;
                keys.brake = keys.brake || (ends && r.car.ahead() > 1);
            }
            // Look for a way past whoever is right in front
            const V3 f = r.car.fwd(), side = r.car.right();
            const float home = (k & 1 ? 1.f : -1.f) * std::min(1.1f, route.width(r.driver.at) * .25f);
            float want = home;
            auto pass = [&](const Car& o) {
                const V3 d = o.pos - r.car.pos;
                const float z = dot(d, f), x = dot(d, side);
                if (z > 1 && z < 9 + r.car.speed() * .7f && std::fabs(x) < 2.3f && o.speed() < r.car.speed() + 2) {
                    const float room = route.width(r.driver.at) - 1.2f, theirs = r.driver.off + x;
                    want = std::clamp(theirs + (theirs > 0 ? -2.6f : 2.6f), -room, room);
                    if (z < 5.5f && std::fabs(x) < 1.7f && r.car.speed() > o.speed() + 1.5f)
                        keys.gas = false;
                }
            };
            pass(player);
            for (size_t j = 0; j < rivals.size(); ++j)
                if (j != k)
                    pass(rivals[j]->car);
            r.driver.lane = toward(r.driver.lane, want, 2.6f * dt);
        }
        Controls c = r.hands(keys, r.car, dt);
        if (!go)
            c.handbrake = 1;
        r.car.step(world, c, dt);
    }
    for (size_t k = 0; k < rivals.size(); ++k) {
        collide(player, rivals[k]->car);
        for (size_t j = k + 1; j < rivals.size(); ++j)
            collide(rivals[k]->car, rivals[j]->car);
    }
    if (!go)
        return;
    follow(all[0], player, dt);
    for (size_t k = 0; k < rivals.size(); ++k) {
        Progress& p = all[k + 1];
        Rival& r = *rivals[k];
        follow(p, r.car, dt);
        // A rival who is properly stuck gets put back like the player can be, but never where the player would see it
        if (p.time <= 0 && p.still > 6 && len(r.car.pos - player.pos) > (p.still > 20 ? 25.f : 90.f)) {
            putBack(world, r.car, int(k) + 1);
            r.hands.reset();
            r.driver = Autopilot{.push = r.driver.push, .lane = r.driver.lane};
            p.still = 0;
        }
    }
    const float angle = std::fabs(player.drift());
    if (all[0].time <= 0) {
        if (angle > .22f && player.speed() > 8 && player.w[2].road && player.crash < .3f) {
            slide += dt * player.speed() * (angle + .25f) * 2.4f;
            slideIdle = 0;
        } else if ((slideIdle += dt) > .8f && slide > 0) { // a slide only counts once it has been brought back in line
            score += slide;
            slide = 0;
        }
        if (player.crash > .7f)
            slide = 0;
    } else if (slide > 0) {
        score += slide;
        slide = 0;
    }
    if (stage == Stage::Running && (all[0].time > 0 || (event.kind == Kind::Clock && time > target + 30)))
        stage = Stage::Over;
}
void Race::putBack(const World& world, Car& car, int who) const {
    const RoadPoint q = route.at(all[size_t(who)].at);
    car.place(world, q.p, q.dir);
}
int Race::place() const {
    int p = 1;
    for (size_t k = 1; k < all.size(); ++k) {
        const bool ahead = all[0].time > 0 ? all[k].time > 0 && all[k].time < all[0].time
                                           : all[k].time > 0 || all[k].done > all[0].done;
        p += ahead;
    }
    return p;
}
int Race::lap() const {
    return std::clamp(int(all[0].done / float(route.p.size())) + 1, 1, event.laps);
}
bool Race::won() const {
    if (all[0].time <= 0)
        return false;
    return event.kind == Kind::Clock   ? all[0].time <= target
           : event.kind == Kind::Drift ? score >= target
                                       : place() == 1;
}
long Race::prize() const {
    if (all[0].time <= 0)
        return 0;
    if (won())
        return event.prize;
    if (event.kind == Kind::Clock || event.kind == Kind::Drift || event.kind == Kind::Duel)
        return event.prize / 8;
    const int p = place();
    return p == 2 ? event.prize / 2 : p == 3 ? event.prize * 3 / 10 : event.prize / 8;
}
long Race::reputation() const {
    return all[0].time <= 0 ? 0 : won() ? event.rep : event.rep / (place() < 4 ? 3 : 6);
}
