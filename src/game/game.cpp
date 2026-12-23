#include "game/game.hpp"
Game::Game(const World& w) : world(w), spots(places(w)), guide(w) {
    for (const Event& e : events()) {
        const Route r = raceRoute(w, e);
        starts.push_back(r.p.empty() ? V3{} : r.at(kStartLine).p);
    }
    home();
}
V3 Game::startOf(const Event& e) const {
    return starts[size_t(&e - events().data())];
}
void Game::refit() {
    car.s = me.spec();
}
void Game::home() {
    race.reset();
    mode = Mode::Menu;
    refit();
    const Spot s = world.nearest(0, 40, 200);
    const RoadPoint& q = world.at(s);
    car.place(world, q.p - q.right * (world.roads[size_t(s.road)].half * .5f), q.dir);
    hands = Hands{.automatic = me.automatic};
    traffic.density = 1;
}
void Game::drive() {
    race.reset();
    mode = Mode::Drive;
    hands = Hands{.automatic = me.automatic};
    traffic.density = 1;
}
bool Game::enter(const Event& e) {
    if (!open(e))
        return false;
    refit();
    traffic.clear();
    auto r = std::make_unique<Race>(world, e, car);
    if (!r->valid())
        return false;
    race = std::move(r);
    mode = Mode::Race;
    hands = Hands{.automatic = me.automatic};
    after = Autopilot{.push = .45f};
    traffic.density = .3f;
    slide = slideShown = 0;
    slideAge = 9;
    return true;
}
void Game::leave() {
    drive();
}
void Game::putBack() {
    if (race && mode == Mode::Race)
        race->putBack(world, car, 0);
    else {
        const Spot s = car.here.road >= 0 ? car.here : world.nearest(car.pos.x, car.pos.z, 2500);
        if (s.road < 0)
            return;
        const RoadPoint& q = world.at(s);
        const float with = dot(car.fwd(), q.dir) >= 0 ? 1.f : -1.f, half = world.roads[size_t(s.road)].half;
        car.place(world, q.p - q.right * (with * half * .5f), q.dir * with);
    }
    hands.reset();
    slide = 0;
}
std::vector<Car*> Game::cars() {
    std::vector<Car*> c{&car};
    if (race)
        for (auto& r : race->rivals)
            c.push_back(&r->car);
    return c;
}
void Game::run(const Keys& keys, float dt) {
    owed += dt;
    time += dt;
    while (owed >= kStep) {
        owed -= kStep;
        step(keys);
    }
    if (!std::isfinite(car.pos.x + car.rpm) || (car.up().y < .2f && car.speed() < 1.5f))
        putBack();
    if (mode == Mode::Drive) {
        guide.update(car.pos, car.fwd(), dt);
        if (guide.on() && std::hypot(car.pos.x - guide.goal.x, car.pos.z - guide.goal.z) < 22)
            guide.clear();
    }
    lookWait -= dt;
    if (lookWait > 0)
        return;
    lookWait = .25f;
    near = nullptr;
    if (mode == Mode::Drive && car.speed() < 12)
        for (const Event& e : events())
            if (len(startOf(e) - car.pos) < 16)
                near = &e;
}
void Game::step(const Keys& keys) {
    Keys k = keys;
    if (mode == Mode::Menu)
        k = {};
    else if (mode == Mode::Over && race)
        k = after(race->route, car, kStep);
    Controls c = hands(k, car, kStep);
    if (mode == Mode::Menu || (race && race->stage == Race::Stage::Grid))
        c.handbrake = 1; // revving on the line is allowed, leaving it is not
    gas = hands.gas;
    brake = hands.gear < 0 ? 0 : hands.brk;
    car.step(world, c, kStep);
    if (race)
        race->step(world, car, kStep);
    trafficOwed += kStep;
    if (trafficOwed >= .01f) { // the others are simpler and need only a hundred steps a second
        auto all = cars();
        traffic.step(world, all, trafficOwed);
        trafficOwed = 0;
    }
    if (mode == Mode::Race && race->stage == Race::Stage::Over)
        close();
    if (mode != Mode::Menu)
        score();
}
void Game::score() {
    me.km += kStep * car.speed() / 1000;
    if (race) {
        if (race->slide > 0) {
            slideShown = race->slide;
            slideAge = race->slideIdle;
        } else
            slideAge += kStep;
        return;
    }
    const float b = std::fabs(car.drift());
    if (b > .22f && car.speed() > 8 && car.w[2].road && car.crash < .3f) {
        slide += kStep * car.speed() * (b + .25f) * 2.4f;
        slideShown = slide;
        slideAge = 0;
        return;
    }
    slideAge += kStep;
    if (slideAge > .8f && slide > 0) { // people pay to have seen that
        if (slide > 60) {
            me.money += long(slide * .5f);
            me.rep += long(slide * .03f);
        }
        slide = 0;
    }
}
void Game::close() {
    mode = Mode::Over;
    levelBefore = me.level();
    won = race->prize();
    wonRep = race->reputation();
    me.money += won;
    me.rep += wonRep;
    best = race->all[0].time > 0 && me.finish(race->event.id, {race->won() ? 1 : std::max(2, race->place()),
                                                               race->all[0].time, int(race->score)});
}
