#include "game/police.hpp"

#include "game/career.hpp"
namespace {
constexpr float kSight = 135;
}
float Police::random() {
    seed = seed * 1664525u + 1013904223u;
    return float(seed >> 8) / 16777216.f;
}
void Police::clear() {
    cops.clear();
    state = State::Quiet;
    heat = hidden = caught = pot = 0;
    patrolIn = 20;
}
bool Police::clearView(const World& world, V3 from, V3 to) {
    const V3 d = to - from;
    const float l = std::max(.1f, std::hypot(d.x, d.z));
    auto across = [&](const Solid& s) { // the line between them against a box, in the box's own directions
        if (s.round || s.top < std::min(from.y, to.y) + .4f) // nobody hides behind a lamp post
            return false;
        const V3 o = from - s.o;
        const float a[2] = {dot(o, s.x), dot(o, s.z)}, b[2] = {dot(d, s.x), dot(d, s.z)}, half[2] = {s.w, s.d};
        float in = 0, out = 1;
        for (int k = 0; k < 2; ++k) {
            if (std::fabs(b[k]) < 1e-5f) {
                if (std::fabs(a[k]) > half[k])
                    return false;
                continue;
            }
            const float t0 = (-half[k] - a[k]) / b[k], t1 = (half[k] - a[k]) / b[k];
            in = std::max(in, std::min(t0, t1));
            out = std::min(out, std::max(t0, t1));
        }
        return in < out;
    };
    std::vector<Solid> near;
    for (float at = 14; at < l + 14; at += 28) {
        world.solids(from + d * (std::min(at, l) / l), 24, near);
        for (const Solid& s : near)
            if (across(s))
                return false;
    }
    for (int k = 1; k < 8; ++k) { // hills hide too
        const V3 p = from + d * (float(k) / 8);
        if (world.height(p.x, p.z) > p.y + 1.6f)
            return false;
    }
    return true;
}
void Police::crime(V3 at, float much, float loud) {
    bool known = state == State::Chase;
    for (auto& c : cops)
        known |= c->sees || len(c->car.pos - at) < loud;
    if (loud > 150) // somebody always calls about shooting
        known = true;
    if (!known)
        return;
    const int before = stars();
    if (state != State::Quiet && sinceCrime < 5) // one bad corner is one offence, however many cars were on it
        much *= .2f;
    sinceCrime = 0;
    heat = std::min(5.f, std::max(heat, .4f) + much);
    last = at;
    if (state != State::Chase) {
        news = state == State::Quiet ? News::Spotted : news;
        if (state == State::Quiet)
            met = false, chased = 0;
        state = State::Chase;
        hidden = 0;
        more = 0;
    } else if (stars() > before)
        news = News::Hotter;
}
bool Police::corner(const World& world, V3 near, V3 where, V3 facing, float least, float most,
                    const std::function<float()>& draw, RoadPoint& at, float& half) {
    const float a = draw() * 6.2831853f, r = mix(least, most, draw());
    const V3 q = near + V3{std::cos(a) * r, 0, std::sin(a) * r};
    const Spot s = world.nearest(q.x, q.z, 50);
    if (s.road < 0 || world.roads[size_t(s.road)].kind == RoadKind::Track)
        return false;
    at = world.at(s);
    half = world.roads[size_t(s.road)].half;
    const float gap = len(at.p - where);
    return gap >= least * .8f && (dot(at.p - where, facing) <= 0 || gap >= 320 ||
                                  !clearView(world, where + V3{0, 1.4f, 0}, at.p + V3{0, 1, 0}));
}
/// Puts a car on the road somewhere round the corner, looking the way it will go. `near` is where they
/// think you are, `where` is where you really are: that only decides what you would see appear.
bool Police::call(const World& world, V3 near, V3 where, V3 facing, float least, float most, int level) {
    for (int attempt = 0; attempt < 12; ++attempt) {
        RoadPoint p;
        float half = 0;
        if (!corner(world, near, where, facing, least, most, [this] { return random(); }, p, half))
            continue; // never out of thin air
        bool free = true;
        for (auto& c : cops)
            free &= len(c->car.pos - p.p) > 14;
        if (!free)
            continue;
        auto c = std::make_unique<Cop>();
        c->car.s = built(Model::Kifaru, every(std::clamp(stars() + level / 3 - 1, 0, 5)));
        if (against == Model::Nyuki) // they send the old cars after a small one
            c->car.s.torque *= .52f, c->car.s.drag *= 1.35f;
        const float way = dot(p.dir, near - p.p) > 0 ? 1.f : -1.f;
        c->car.place(world, p.p - p.right * (way * half * .5f), p.dir * way);
        c->car.vel = p.dir * (way * (state == State::Quiet ? 10.f : 20.f)); // it was already on its way
        c->beat = int(random() * 1e6f);
        cops.push_back(std::move(c));
        return true;
    }
    return false;
}
void Police::over(News how) {
    news = how;
    won = prize = how == News::Escaped ? long(pot) : 0;
    state = State::Quiet;
    heat = hidden = caught = pot = 0;
    patrolIn = 45 + 40 * random();
    if (how == News::Busted)
        cops.clear();
}
void Police::watch(const World& world, const Car& player, V3 where, bool afoot, float dt) {
    // Looking takes a moment each, and they take turns
    bool any = false;
    float nearest = 1e9f;
    for (auto& c : cops) {
        if (c->wreck)
            continue;
        const V3 to = where - c->car.pos;
        const float gap = len(to);
        nearest = std::min(nearest, gap);
        c->look -= dt;
        if (c->look <= 0) {
            c->look = .2f + .05f * random();
            const bool front = dot(to, c->car.fwd()) > -.2f * gap || gap < 18;
            const float far = kSight * (afoot ? .6f : 1);
            c->sees = gap < far && front && clearView(world, c->car.pos + V3{0, 1, 0}, where + V3{0, .8f, 0});
        }
        any |= c->sees;
    }
    if (state == State::Quiet) {
        if (any && !afoot) { // what a patrol cannot let pass
            const float v = player.speed();
            if (v > 36)
                crime(where, .5f);
            else if (player.crash > .5f && v > 5)
                crime(where, .6f);
            else if (std::fabs(player.drift()) > .45f && v > 12 && nearest < 60)
                crime(where, .5f);
        }
        return;
    }
    chased += dt;
    if (any) {
        met = true;
        last = where;
        going = afoot ? V3{} : player.vel;
        hidden = 0;
        if (state == State::Search)
            state = State::Chase;
    } else if (met || chased > 22)
        hidden += dt;
    else if (chased < 9) { // whoever called it in is still on the line
        last = where;
        going = afoot ? V3{} : player.vel;
    }
    const int before = stars();
    if (state == State::Chase) {
        heat = std::min(5.f, heat + dt / (34 + 12 * heat)); // a long chase gets hotter by itself
        const float v = player.speed();
        pot += dt * float(stars()) * (1.2f + (afoot ? 0 : v * .05f + std::fabs(player.drift()) * v * .09f));
        if (hidden > 2.5f) {
            state = State::Search;
            news = News::Lost;
        }
    }
    if (stars() > before)
        news = News::Hotter;
    if (hidden > patience())
        return over(News::Escaped);
    // Caught: standing still with one of them beside you
    const bool held = nearest < (afoot ? 6.5f : 8.f) && (afoot || player.speed() < 2.2f) && any;
    caught = std::clamp(caught + dt * (held ? 1 / (afoot ? 2.6f : 4.f) : -.6f), 0.f, 1.f);
    if (caught >= 1) {
        fine = 200L * stars() * stars() + 400;
        over(News::Busted);
    }
}
void Police::drive(const World& world, Cop& c, const Car& player, V3 where, bool afoot, float dt) {
    Car& car = c.car;
    const V3 to = where - car.pos;
    c.over = car.up().y < .35f ? c.over + dt : 0;
    if (c.over > 1.2f || c.wreck) { // on its roof: it lies there, lights and all, until you have gone
        c.wreck = true;
        c.sees = false;
        car.step(world, {.handbrake = 1}, dt);
        c.gone = len(to) > 170 ? c.gone + dt : 0;
        return;
    }
    const float gap = len(to), v = car.speed();
    Keys k;
    const bool hunt = state != State::Quiet;
    if (hunt && c.sees && gap < 48) {
        // Close enough to drive by eye: at where you are about to be, no faster than makes sense
        const V3 aim = where + (afoot ? V3{} : player.vel * std::min(.5f, gap * .02f)), d = norm(aim - car.pos),
                 head = v > 4 ? norm(car.vel + car.fwd() * 2) : car.fwd();
        const float err = -cross(head, d).y + car.om.y * .11f, facing = dot(car.fwd(), d),
                    yours = afoot ? 0.f : player.speed(), want = gap < 9 ? yours * .8f : yours + 3 + gap * .32f;
        k.right = err > .03f;
        k.left = err < -.03f;
        k.gas = v < want;
        k.brake = v > want + 2;
        if (facing < -.15f && v < 5) // turned away: back round
            c.stuck += dt * 2;
        if (gap < 5.5f && yours < 2)
            k = {.gas = false, .brake = v > .6f, .hand = true};
        c.plan = 0;
    } else {
        c.plan -= dt;
        const bool there = !c.route.p.empty() && c.driver.at > int(c.route.p.size()) - 14;
        if (c.plan <= 0 || there || c.route.p.size() < 12) {
            c.plan = state == State::Chase ? 2.2f : 9.f;
            V3 goal = state == State::Chase ? guess() : last;
            if (state == State::Quiet || (state == State::Search && (there || len(last - car.pos) < 60))) {
                const float a = hash2(c.beat, 5) * 6.2831853f, r = state == State::Quiet ? 700.f : 170.f;
                goal = (state == State::Quiet ? car.pos : last) + V3{std::cos(a) * r, 0, std::sin(a) * r};
                ++c.beat;
            }
            const Spot a = world.nearest(car.pos.x, car.pos.z, 90), b = world.nearest(goal.x, goal.z, 400);
            if (a.road >= 0 && b.road >= 0) {
                const std::vector<Spot> way = world.path(a, b);
                if (way.size() > 12) {
                    c.route = Route(world, way, false);
                    c.driver.at = -1;
                    c.driver.wait = 0;
                }
            }
        }
        if (c.route.p.size() < 12)
            k = {.brake = v > .5f, .hand = v <= .5f};
        else {
            c.driver.push = hunt ? .80f + .03f * float(stars()) : .45f;
            c.driver.lane = hunt ? 0 : -c.route.width(std::max(0, c.driver.at)) * .45f;
            k = c.driver(c.route, car, dt);
            if (state == State::Quiet && v > 13)
                k.gas = false;
            if (state == State::Search && v > 17)
                k.gas = false;
        }
    }
    // Wedged against something: back out the other way
    c.stuck = v < 1 && (k.gas || c.stuck > 1.2f) ? c.stuck + dt : std::max(0.f, c.stuck - dt * 2);
    if (c.stuck > 1.2f) {
        k = {.gas = false, .brake = true, .left = k.right, .right = k.left};
        if (c.stuck > 2.4f)
            c.stuck = 0;
    }
    car.step(world, c.hands(k, car, dt), dt);
    const bool useless = gap > 520 || (state == State::Quiet && gap > 380);
    c.gone = useless ? c.gone + dt : 0;
}
void Police::step(const World& world, Car& player, V3 where, bool afoot, int level, float dt) {
    sinceCrime += dt;
    watch(world, player, where, afoot, dt);
    for (auto& c : cops) {
        c->car.rainGrip = player.rainGrip;
        drive(world, *c, player, where, afoot, dt);
    }
    for (size_t k = 0; k < cops.size(); ++k) {
        const V3 was = player.vel, to = norm(cops[k]->car.pos - player.pos);
        const bool mine = dot(was, to) > 4 && dot(was, to) > -dot(cops[k]->car.vel, to); // who drove into whom
        collide(player, cops[k]->car);
        if (mine && state != State::Quiet && len(player.vel - was) > 3)
            crime(where, .35f, 30); // ramming them is noticed
        for (size_t j = k + 1; j < cops.size(); ++j)
            collide(cops[k]->car, cops[j]->car);
    }
    std::erase_if(cops, [](const auto& c) { return c->gone > 2; });
    think -= dt;
    if (think > 0)
        return;
    think = .5f;
    const V3 facing = afoot ? V3{} : player.fwd();
    if (state == State::Quiet) {
        patrolIn -= .5f;
        if (patrolIn <= 0 && cops.empty()) {
            patrolIn = 40 + 50 * random();
            call(world, where, where, facing, 170, 300, level);
        }
        return;
    }
    more -= .5f;
    if ((state == State::Chase || !met || (stars() >= 3 && hidden < 10)) && more <= 0 && cops.size() < kMost + 2 &&
        size_t(std::count_if(cops.begin(), cops.end(), [](const auto& c) { return !c->wreck; })) <
            std::min(kMost, size_t(stars()))) {
        more = cops.empty() ? 1.5f : 5;
        call(world, guess(), where, facing, 95, 190, level);
    }
}
