#include "game/game.hpp"
Game::Game(const World& w) : world(w), spots(places(w)), guide(w), foot(w), work(w, spots), tapes(w), dares(w) {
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
    asBuilt = built(me.mine().model, me.mine().parts);
    car.s = worn(asBuilt, me.mine().wear, smooth(.45f, 1, sky.wet));
    police.against = me.mine().model;
}
void Game::take(size_t which) {
    if (which >= me.cars.size() || which == me.driving)
        return;
    me.driving = which;
    refit();
    const V3 at = car.pos, dir = car.fwd();
    car.place(world, at, dir);
    hands.reset();
}
bool Game::repair(const Repair& r) {
    if (me.money < r.cost)
        return false;
    me.money -= r.cost;
    mend(me.mine(), r.what);
    write(Line::What::Mended, std::string(r.name) + ".", r.cost);
    if (r.night)
        me.sky = sky.time += Weather::kRound;
    refit();
    return true;
}
void Game::write(Line::What what, std::string about, long much) {
    me.mine().write({what, night(), int(much), std::move(about)});
}
/// What this moment does to the car, and the line in the book when it was a bad one.
void Game::wear(float dt) {
    Owned& mine = me.mine();
    crashed += dt;
    const float hit = mine.wear.step(car, brake, dt);
    car.s = worn(asBuilt, mine.wear, smooth(.45f, 1, sky.wet));
    if (hit < 8)
        return;
    static const char* const on[] = {"a wall", "something steel", "another car", "something wooden", "a stall"};
    const size_t k = size_t(car.blow.on);
    if (crashed < 6 && !mine.book.empty() && mine.book.back().what == Line::What::Crash) { // one crash, one line
        if (hit <= crashedAt)
            return;
        mine.book.pop_back();
    }
    crashed = 0, crashedAt = hit;
    write(Line::What::Crash, std::string(k < std::size(on) ? on[k] : "something") + " in " + here(),
          std::lround(hit * 3.6f));
}
/// Between the save and the hands: what a weapon has left.
void Game::pockets(bool save) {
    Body& b = foot.folk.me();
    int* owned[] = {nullptr, &me.pistol, &me.shotgun};
    for (size_t a = 1; a < size_t(kArms); ++a)
        if (save)
            *owned[a] = b.rounds[a] + b.spare[a];
        else {
            b.rounds[a] = std::min(*owned[a], info(Arm(a)).holds);
            b.spare[a] = *owned[a] - b.rounds[a];
        }
    if (!save)
        b.arm = Arm::Fists;
}
Career Game::lasting() const {
    if (!kept)
        return me;
    Career c = *kept;
    c.quality = me.quality, c.volume = me.volume, c.automatic = me.automatic;
    c.fullscreen = me.fullscreen, c.radio = me.radio, c.station = me.station;
    return c;
}
void Game::home() {
    if (kept) { // back in your own life
        me = lasting();
        kept.reset();
        sky.time = me.sky;
    }
    first = {};
    talk = {};
    lead = nullptr, leadSince = 99;
    sky.held = -1;
    race.reset();
    past.reset();
    finish = {};
    asleep = false;
    traffic.clear();
    rivalry.clear();
    work.drop(Work::End::Dropped, foot, guide);
    work.offer = nullptr;
    foot.reset();
    pockets(false);
    down = 0;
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
    loose.clear();
    police.clear();
    rivalry.clear();
    work.drop(Work::End::Dropped, foot, guide);
    foot.reset();
    pockets(false);
    auto r = std::make_unique<Race>(world, e, car, me.mine().model);
    if (!r->valid())
        return false;
    race = std::move(r);
    mode = Mode::Race;
    hands = Hands{.automatic = me.automatic};
    past.reset();
    finish = {};
    asleep = false;
    traffic.density = .3f;
    slide = slideShown = 0;
    slideAge = 9;
    return true;
}
void Game::leave() {
    loose.clear();
    drive();
}
void Game::putBack() {
    if (foot.out())
        return;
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
    if (const Race* on = race ? race.get() : past.get())
        for (auto& r : on->rivals)
            c.push_back(&r->car);
    if (rivalry.them)
        c.push_back(&rivalry.them->car);
    for (auto& p : police.cops)
        c.push_back(&p->car);
    return c;
}
const Driver* Game::challenger() const {
    return mode == Mode::Drive
               ? rivalry.asking(car, foot.out(), work.now || first.on() || police.state != Police::State::Quiet)
               : nullptr;
}
const Place* Game::doorstep() const {
    const Place* p = work.place("garage");
    const bool calm = mode == Mode::Drive && !busy() && !held() && down <= 0 && police.state == Police::State::Quiet;
    return calm && !nearby() && !challenger() && car.speed() < 2 && len(p->door - at()) < (foot.out() ? 6 : 17)
               ? p
               : nullptr;
}
void Game::point() {
    lead = nullptr;
    for (const Job& j : jobs())
        if (!lead && work.open(j, me) && !me.jobs.contains(j.id))
            lead = &j;
    leadSince = 0;
}
bool Game::challenge() {
    if (!challenger() || !rivalry.accept(world, spots, me))
        return false;
    guide.follow(rivalry.way, rivalry.way.p.back().p, rivalry.goal);
    return true;
}
void Game::accept(bool yes) {
    if (yes && work.offer)
        work.take(guide, at(), facing());
    work.offer = nullptr;
    if (talk.on()) // answered some other way
        talk.stop(Talk::End::None);
}
bool Game::use() {
    if (mode != Mode::Drive || down > 0 || held())
        return false;
    if (!foot.out())
        return foot.leave(car);
    const bool working = work.now != nullptr, used = work.use(foot, car, me, guide);
    if (working && !work.now && work.end == Work::End::Done) {
        tapes.hint(at(), me); // people talk, once you have done something for them
        write(Line::What::Delivered, work.last ? work.last->who : "somebody", work.paid);
        if (!first.on())
            point();
    }
    return used;
}
void Game::afoot(FootKeys& walk, float dt) {
    if (mode == Mode::Race || (mode == Mode::Menu && !foot.out()))
        return;
    if (mode == Mode::Menu)
        walk = {};
    Body& b = foot.folk.me();
    if (work.offer || held()) // nobody walks off in the middle of a sentence
        walk = {};
    foot.step(walk, car, traffic, dt, cars(), &loose.parked);
    work.run(foot, car, me, guide, dt);
    me.money += foot.cash;
    foot.cash = 0;
    pockets(true);
    if (!b.out)
        return;
    down += dt;
    if (down < 3.2f)
        return;
    // Dr. Achieng does not ask, and does not work for nothing
    rivalry.forfeit(me);
    rivalry.clear();
    police.clear();
    work.drop(Work::End::Beaten, foot, guide);
    lost = std::min(2000L, me.money / 10);
    me.money -= lost;
    down = 0;
    woke = true;
    b.health = b.full;
    traffic.clear();
    for (const Place& p : spots)
        if (std::string(p.id) == "clinic") {
            foot.stand(p.door, p.face);
            const RoadPoint& q = world.at(p.road);
            const float s = dot(p.door - q.p, q.right) > 0 ? 1.f : -1.f, half = world.roads[size_t(p.road.road)].half;
            car.place(world, world.roads[size_t(p.road.road)].at(p.road.i + 5).p + q.right * (s * half * .6f), q.dir);
        }
}
void Game::run(const Keys& keys, FootKeys& walk, float dt) {
    owed += dt;
    time += dt;
    if (mode != Mode::Menu) {
        sky.step(world.biome(at().x, at().z).y, dt);
        me.sky = sky.time;
        for (Car* c : cars())
            c->rainGrip = sky.grip();
    }
    while (owed >= kStep) {
        owed -= kStep;
        step(keys, walk);
    }
    if (!std::isfinite(car.pos.x + car.rpm) || (car.up().y < .2f && car.speed() < 1.5f && !foot.out()))
        putBack();
    if (mode == Mode::Drive)
        law(), tonight(dt);
    if (mode == Mode::Drive) {
        if (!busy() || first.beat == Night::Beat::Crackle)
            tapes.step(at(), foot.out(), me, dt);
        dares.seen(at(), me);
        guide.update(at(), facing(), dt);
        // A job keeps its light on until the thing is done
        if (guide.on() && !work.now && std::hypot(at().x - guide.goal.x, at().z - guide.goal.z) < 22)
            guide.clear();
    }
    dares.step(car, mode == Mode::Drive && !busy() && !foot.out() && !asleep, traffic.all, traffic.hit, me, dt);
    finish.since += dt;
    leadSince += dt;
    if (past && finish.since > 5) { // each goes home once nobody is looking
        for (size_t i = past->rivals.size(); i-- > 0;) {
            const V3 d = past->rivals[i]->car.pos - at();
            if (finish.since > 15) // even with one going home your way
                past->rivals[i]->driver.push = std::min(past->rivals[i]->driver.push, .45f);
            if (len(d) > 130 || (len(d) > 40 && dot(d, facing()) < 0) || (finish.since > 25 && len(d) > 70)) {
                past->rivals.erase(past->rivals.begin() + long(i));
                past->all.erase(past->all.begin() + long(i) + 1);
            }
        }
        if (past->rivals.empty())
            past.reset();
    }
    lookWait -= dt;
    if (lookWait > 0)
        return;
    lookWait = .25f;
    near = nullptr;
    if (mode == Mode::Drive && car.speed() < 12 && !foot.out() && !busy() && police.state == Police::State::Quiet)
        for (const Event& e : events())
            if (len(startOf(e) - car.pos) < 16)
                near = &e;
}
void Game::step(const Keys& keys, FootKeys& walk) {
    Keys k = keys;
    if (mode == Mode::Menu || foot.out())
        k = {};
    asleep = asleep && !foot.out() && !(k.gas || k.brake || k.left || k.right || k.hand || k.up || k.down);
    if (asleep)
        k = drift();
    Controls c = hands(k, car, kStep);
    if ((mode == Mode::Menu && !asleep) || foot.out() || (race && race->stage == Race::Stage::Grid))
        c.handbrake = 1; // revving on the line is allowed, leaving it is not
    gas = hands.gas;
    brake = hands.gear < 0 ? 0 : hands.brk;
    if (me.mine().wear.engine > .75f && std::fmod(time, 4.7f) < .16f)
        c.throttle = 0; // it coughs
    car.step(world, c, kStep);
    if (past)
        past->step(world, car, kStep);
    if (race)
        race->step(world, car, kStep);
    else if (mode == Mode::Drive) {
        police.step(world, car, at(), foot.out(), me.level(), kStep);
        const bool was = rivalry.on();
        rivalry.step(world, car, foot.out(), !first.on() && !work.now && police.state == Police::State::Quiet,
                     traffic.all, me, kStep);
        if (was && !rivalry.on()) {
            if (!rivalry.friendly) // the errand is still an errand
                guide.clear();
            write(rivalry.news == Rivalry::News::Lost ? Line::What::Lost : Line::What::Won,
                  std::string("against ") + (rivalry.last ? rivalry.last->name : "somebody"));
            refit(); // they may have given you something
        }
    }
    trafficOwed += kStep;
    if (trafficOwed >= .01f) { // the others are simpler and need only a hundred steps a second
        if (mode != Mode::Menu && !asleep)
            wear(trafficOwed);
        auto all = cars();
        const V3 walker = foot.folk.me().pos;
        traffic.step(world, all, trafficOwed, foot.out() ? &walker : nullptr);
        loose.closed = race != nullptr;
        loose.step(world, all, foot.out() ? &walker : nullptr, foot.folk.me().vel, trafficOwed);
        afoot(walk, trafficOwed);
        trafficOwed = 0;
    }
    if (mode == Mode::Race && race->stage == Race::Stage::Over)
        close();
    if (mode != Mode::Menu)
        score();
}
/// What the player did that somebody may have seen or heard, and how a chase ends.
void Game::law() {
    if (first.on()) { // tonight nobody is counting
        wasHit = traffic.hit;
        heard = foot.folk.news.size();
        return;
    }
    if (traffic.hit > .45f && wasHit <= .45f && !foot.out())
        police.crime(at(), .4f);
    wasHit = traffic.hit;
    const auto& news = foot.folk.news;
    for (heard = std::min(heard, news.size()); heard < news.size(); ++heard) {
        const News& n = news[heard];
        if (n.what == News::Shot && n.who == 0 && n.size > .5f) // in town somebody always calls about shooting
            police.crime(at(), .7f, world.biome(n.at.x, n.at.z).x > .25f ? 260.f : 120.f);
        else if (n.what == News::Hit && n.who > 0)
            police.crime(at(), .2f);
    }
    if (police.won) {
        me.rep += police.won;
        write(Line::What::Escaped, here());
        police.won = 0;
    }
    if (police.fine) { // the fine, and a long talk by the side of the road
        lost = std::min(police.fine, me.money);
        me.money -= lost;
        police.fine = 0;
        write(Line::What::Caught, here(), lost);
        rivalry.forfeit(me);
        rivalry.clear();
        work.drop(Work::End::Dropped, foot, guide);
        foot.reset();
        pockets(false);
        slide = 0;
        nicked = true;
        putBack();
    }
}
void Game::score() {
    me.km += kStep * car.speed() / 1000;
    me.mine().km += kStep * car.speed() / 1000;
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
/// Over the line. What was won is won, and the road goes on: same car, same speed, your hands.
void Game::close() {
    const int before = me.level();
    const Progress& mine = race->all[0];
    finish = {.event = &race->event,
              .place = race->place(),
              .of = int(race->all.size()),
              .won = race->won(),
              .home = mine.time > 0,
              .time = mine.time,
              .money = race->prize(),
              .rep = race->reputation(),
              .since = 0,
              .fresh = true};
    me.money += finish.money;
    me.rep += finish.rep;
    write(finish.won ? Line::What::Won : Line::What::Lost, finish.event->name, finish.money);
    finish.level = me.level() > before ? me.level() : 0;
    finish.best = finish.home &&
                  me.finish(race->event.id, {finish.won ? 1 : std::max(2, finish.place), mine.time, int(race->score)});
    past = std::move(race);
    mode = Mode::Drive;
    traffic.density = 1;
    slide = 0;
}
