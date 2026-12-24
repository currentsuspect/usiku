#pragma once
#include "game/game.hpp"
#include "game/songs.hpp"
#include "render/shapes.hpp"
#include "render/view.hpp"
#include "world/landmarks.hpp"

#include <string>
#include <utility>
/// Puts people where a picture of them is wanted: --foot street, walk, run, fight, guns, talk, carry, down, line,
/// line2, face, wall, smoke, stall, spill, tape:<id> beside one, held:<id> picking it up. Only for taking pictures and
/// measuring.
namespace stage {
inline bool posed(const std::string& what) {
    return what.rfind("line", 0) == 0 || what == "face";
}
inline void dare(Game& g, const std::string& what);
inline void set(Game& g, const std::string& what) {
    g.drive();
    g.me.rep = std::max(g.me.rep, Career::repFor(5));
    if (what.rfind("dare:", 0) == 0)
        return dare(g, what);
    if (what == "wall") { // straight at the nearest wall, and what comes of it
        const Road& way = g.world.roads[0];
        g.car.place(g.world, way.at(330).p, norm(way.at(330).dir + way.at(330).right * .55f));
        g.car.vel = g.car.fwd() * 26;
        return;
    }
    if (what.rfind("turn:", 0) == 0) { // out on the salt, where there is room
        g.me.cars.push_back({.model = Model::Kifaru});
        g.take(g.me.cars.size() - 1);
        g.car.place(g.world, {-4700, 0, 1600}, {0, 0, -1});
        g.car.vel = g.car.fwd() * (float(atoi(what.c_str() + 5)) / 3.6f);
        return;
    }
    if (what.rfind("night", 0) == 0 || what.rfind("back:", 0) == 0 ||
        what.rfind("goal:", 0) == 0) // night:<seconds in>:<how many words on>, see act
        return g.firstNight();
    if (what == "smoke") { // well sideways, wheels spinning
        const RoadPoint& at = g.world.roads[0].at(300);
        g.car.place(g.world, at.p, norm(at.dir + at.right * .8f));
        g.car.vel = at.dir * 22;
        return;
    }
    const Place& p = g.spots[0];
    const Road& r = g.world.roads[size_t(p.road.road)];
    const RoadPoint& q = r.at(p.road.i + 4);
    g.car.place(g.world, q.p + q.right * (r.half * .6f), q.dir);
    constexpr float kTurn = 3.14159265f;
    const V3 out{std::sin(p.face), 0, std::cos(p.face)}, side{out.z, 0, -out.x};
    g.foot.stand(p.door - out * 2.2f, what == "talk" ? p.face + kTurn : p.face);
    Body& b = g.foot.folk.me();
    if (what == "talk")
        g.work.offer = &jobs()[0];
    else if (what == "carry")
        b.carrying = true;
    else if (what.rfind("who:", 0) == 0) // one of them alone: who:<look>:<turned, degrees>:<1 for the face>
        b.look = std::atoi(what.c_str() + 4);
    else if (posed(what)) // eight in a row, looking at the camera: those with a name, or strangers
        for (int i = what == "line" ? 1 : 0; i < 8; ++i)
            g.foot.folk.add(b.pos + side * (float(i) * .85f), p.face, Arm::Fists, 90, 0, what == "line2" ? 30 + i : i);
    else if (what == "fight" || what == "guns" || what == "down")
        for (int i = 0; i < 4; ++i) {
            const bool guns = what == "guns";
            g.foot.folk.add(b.pos + b.forward() * ((guns ? 8.f : 1.6f) + float(i) * .9f) + side * (float(i) * 1.5f - 2),
                            p.face + kTurn,
                            !guns || i % 2 == 0 ? (guns && i == 2 ? Arm::Shotgun : Arm::Fists) : Arm::Pistol, 90, .4f,
                            20 + i);
        }
    if (what.rfind("tape:", 0) == 0)
        g.me.tapes = {{what.substr(5), 1}, {"taa", 2}, {"ghorofa", 1}, {"gikomba", 1}};
    if (what == "guns") {
        b.arm = Arm::Pistol;
        b.rounds[1] = 12, b.spare[1] = 30;
    }
}
inline void visit(Game& g, const std::string& what, float t) { // a hidden tape, seen as somebody walking up would
    static bool there = false, taken = false;
    const std::string id = what.substr(5);
    for (const Tape& q : g.tapes.all)
        if (id == q.id) {
            const Spot s = g.world.nearest(q.at.x, q.at.z, 200);
            const V3 d = s.road < 0 ? V3{0, 0, 1} : norm(V3{g.world.at(s).p.x - q.at.x, 0, g.world.at(s).p.z - q.at.z});
            if (!there)
                g.foot.stand(q.at + d * 4, std::atan2(d.x, d.z));
            there = true;
            if (what[0] == 'h' && t > 1.5f && !taken)
                taken = true, g.foot.stand(q.at + d * 1.2f, std::atan2(d.x, d.z));
        }
}
/// dare:<id>:<metres before it>:<stars owned>, seen from the wheel
inline void dare(Game& g, const std::string& what) {
    char id[24] = {};
    int before = 30, have = 0;
    sscanf(what.c_str() + 5, "%23[^:]:%d:%d", id, &before, &have);
    int n = 0;
    for (const Dare& d : g.dares.all) {
        if (n < have)
            g.me.dares[d.id] = d.need[2], n += d.kind == Dare::Sight ? 1 : 3;
        if (!strcmp(d.id, id) && d.way >= 0) {
            const RoadPoint& p = g.world.roads[size_t(d.way)].at(d.from - before / 2);
            g.car.place(g.world, p.p - p.right * 1.5f, p.dir);
            g.car.vel = p.dir * 42;
        }
    }
    g.me.neon = have >= Dares::kNeon ? 1 + have % 4 : 0;
}
/// Something on the radio, for a picture of it. None of these songs exist.
inline void songs(Songs& to) {
    const char* stations[] = {"For You", "Late drives", "R&B", "Trap", "Soul", "House", "West Coast", "Cloud Rap"};
    for (const char* s : stations)
        to.hear(std::string("station\t") + s + '\t' + s + '\t' + std::to_string(30 + 97 * strlen(s) % 400));
    const char* act[] = {"Taa za Mji", "Ukungu", "Kona Kali", "Zuhura & the Salt", "Mvua ya Aprili"};
    const char* title[] = {"Night Bus",
                           "Déjà Vu",
                           "Kilele",
                           "Slow Rain on Tin",
                           "Wapi",
                           "Heads or Tails",
                           "A very long song about the road that goes all the way down to the coast",
                           "Nazi Mbili"};
    for (int i = 0; i < 40; ++i)
        to.hear("song\t" + std::to_string(i) + '\t' + title[i % 8] + '\t' + act[i % 5] + "\tVol. " +
                std::to_string(1 + i % 3) + '\t' + std::to_string(131000 + i * 4700));
}
/// Something to show on a page: a life half lived, or a race just run.
inline void page(Game& g, const std::string& what) {
    int n = 0;
    if (what == "tapes")
        for (const Tape& t : g.tapes.all)
            if (n++; n % 5)
                g.me.tapes[t.id] = n % 3 ? 2 : 1;
    if (what == "races")
        for (const Event& e : events())
            if (g.open(e) && n++ < 2)
                g.me.results[e.id] = {n, 83.4f + float(n), 0};
    if (what == "garage" || what == "dares")
        for (const Dare& d : g.dares.all)
            if (n++ % 3)
                g.me.dares[d.id] = d.need[size_t(n % 2)] + 6, g.me.neon = 2;
    if (what == "yard") { // after a hard week
        Owned& o = g.me.mine();
        o.wear.dent = {.6f, .1f, .5f, .2f, .5f, 0, .1f, 0, .2f, 0};
        o.wear.bend = -.35f, o.wear.engine = .3f, o.wear.rust = .3f, o.wear.brakes = .5f;
        o.wear.tyre = {.4f, .5f, .8f, .7f};
        o.km = 412;
        o.write({Line::What::Won, 2, 0, "Beat the Lights"});
        o.write({Line::What::Crash, 2, 64, "a stall in Gikomba Lane"});
        o.write({Line::What::Escaped, 3, 0, "Downtown Jiji"});
        o.write({Line::What::Mended, 4, 1500, "Brake pads."});
        o.write({Line::What::Delivered, 5, 0, "Mama Achieng"});
        o.write({Line::What::Crash, 6, 81, "another car on Uhuru Highway"});
        g.me.cars.push_back({.model = Model::Kifaru});
        g.refit();
    }
    if (what == "garage")
        g.me.mine().parts = {2, 1, 0, 3, 0, 1, 0};
    if (what == "result" && g.race) // just over the line
        g.finish = {.event = &g.race->event,
                    .place = 1,
                    .of = int(g.race->all.size()),
                    .level = 3,
                    .won = true,
                    .home = true,
                    .best = true,
                    .time = 84.31f,
                    .money = g.race->event.prize,
                    .rep = g.race->event.rep,
                    .since = 0},
        g.leave();
}
/// rival:<ask|count|race|won|lost|beaten|seen>: somebody beside the car on the open road.
inline void rival(Game& g, const std::string& what) {
    static bool there = false;
    if (std::exchange(there, true))
        return;
    g.drive();
    g.foot.reset();
    Rivalry& r = g.rivalry;
    for (int i = 0; i < 900 && !r.them; ++i)
        r.appear(g.world, g.car, g.me);
    if (!r.them)
        return;
    r.since = 0;
    if (what == "rival:seen")
        return;
    r.since = 9;
    const V3 f = r.them->car.fwd();
    g.car.place(g.world, r.them->car.pos - f * 8 + r.them->car.right() * 3, f);
    g.car.vel = r.them->car.vel;
    for (int i = 0; i < 900 && !g.challenger(); ++i) {
        g.run({}, .01f);
        if (!r.them)
            return;
        const V3 now = r.them->car.fwd();
        g.car.place(g.world, r.them->car.pos - now * 8 + r.them->car.right() * 3, now);
        g.car.vel = r.them->car.vel;
    }
    r.since = 9;
    if (what == "rival:count" || what == "rival:race")
        g.challenge();
    if (what == "rival:race")
        r.left = .1f;
    if (what == "rival:won" || what == "rival:lost" || what == "rival:beaten") {
        r.news = what == "rival:won"    ? Rivalry::News::Won
                 : what == "rival:lost" ? Rivalry::News::Lost
                                        : Rivalry::News::Beaten;
        g.me.rivals[r.last->id] = what == "rival:beaten" ? 3 : 1;
        r.since = 0;
    }
}
/// car:<model>:<0..9 how worn>:<angle, tenths>: one of your cars, stood still and looked at.
inline void car(Game& g, const std::string& what) {
    static bool there = false;
    if (std::exchange(there, true))
        return;
    int m = 0, bad = 0;
    sscanf(what.c_str(), "car:%d:%d", &m, &bad);
    g.drive();
    g.foot.reset();
    Owned o{.model = Model(std::clamp(m, 0, kModels - 1))};
    const float k = float(bad) / 9;
    if (bad)
        o.wear.dent = {k, k * .3f, k * .2f, k * .5f, k * .3f, k * .4f, k * .1f, k * .3f, k * .5f, k * .6f};
    o.wear.rust = k, o.wear.engine = k;
    o.wear.door = {0, bad > 4 ? 1 : 0};
    g.me.cars.push_back(o);
    g.take(g.me.cars.size() - 1);
}
inline void yard(Game& g, const std::string& what) { // yard:<kind of thing>:<which one> behind the street fronts
    static bool there = false;
    if (std::exchange(there, true))
        return;
    const size_t dot = what.find(':', 5);
    const int kind = atoi(what.c_str() + 5);
    int skip = dot == std::string::npos ? 0 : atoi(what.c_str() + dot + 1);
    const int mid = g.world.tileOf(0);
    for (int far = 0; far < 32; ++far) // outwards from the middle of town
        for (int z = mid - far; z <= mid + far; ++z)
            for (int x = mid - far; x <= mid + far; ++x)
                if (std::max(std::abs(x - mid), std::abs(z - mid)) == far)
                    for (const Thing& t : g.world.things(x, z))
                        if (int(t.kind) == kind && skip-- == 0) {
                            const V3 out{std::sin(t.face), 0, std::cos(t.face)};
                            g.foot.stand(t.o + out * (t.d + 6), t.face);
                            return;
                        }
}
/// mark:<n>:<metres>: in front of the n-th landmark.
inline void mark(Game& g, const std::string& what) {
    static bool there = false;
    if (std::exchange(there, true))
        return;
    const size_t dot = what.find(':', 5);
    const float away = dot == std::string::npos ? 30 : float(atof(what.c_str() + dot + 1));
    for (int z = 0; z < g.world.tilesAcross(); ++z)
        for (int x = 0; x < g.world.tilesAcross(); ++x)
            for (const Thing& t : g.world.things(x, z))
                if (t.kind == ThingKind::Landmark && int(t.seed) == atoi(what.c_str() + 5)) {
                    printf("it stands at %.0f, %.0f\n", double(t.o.x), double(t.o.z));
                    g.foot.stand(t.o + V3{std::sin(t.face), 0, std::cos(t.face)} * (t.d + away), t.face);
                }
}
/// back:<seconds>: on the way home with the gearbox, and whoever turns up by then. Every answer is the first one.
inline void back(Game& g, float until) {
    FootKeys none;
    g.first.age = Night::kArrive;
    g.run({}, none, .01f);
    g.talk.key(Talk::Key::Leave);
    g.run({}, none, .01f);
    const Place &from = *g.work.place("depot"), &to = *g.work.place("garage");
    const Route road(g.world, g.world.path(from.road, to.road), false);
    g.foot.reset();
    g.work.step = 1, g.work.loaded = true;
    g.car.place(g.world, road.at(3).p - road.at(3).right * (road.width(3) * .5f), road.at(3).dir);
    g.guide.to(g.car.pos, g.car.fwd(), to.door, to.name);
    Autopilot me{.push = .6f};
    for (float t = 0; t < until; t += 1 / 60.f) {
        me.lane = -road.width(std::max(0, me.at)) * .45f;
        Keys k = me(road, g.car, 1 / 60.f);
        k.gas &= g.car.speed() < 15 || g.rivalry.on();
        g.run(k, none, 1 / 60.f);
        if (t + 2.5f < until)
            g.talk.say(0);
    }
}
inline V3 stall; // the market stall being looked at or driven through
/// turn:<km/h>: one long bend, backwards below 0.
inline void drive(const char* scene, const Car& car, float t, Keys& keys) {
    if (!strncmp(scene, "turn:", 5))
        keys = {.gas = car.speed() * 3.6f < float(atoi(scene + 5)), .brake = scene[5] == '-', .right = t > .5f};
}
inline void act(Game& g, const std::string& what, FootKeys& k, float t) {
    if (what.rfind("night", 0) == 0) {
        static bool there = false;
        int at = 0, go = -1;
        sscanf(what.c_str(), "night:%d:%d", &at, &go);
        if (std::exchange(there, true))
            return;
        g.first.age = go < 0 ? float(at) : Night::kArrive;
        g.run({}, k, .01f);
        int pick = 0;
        sscanf(what.c_str(), "night:%*d:%*d:%d", &pick); // which answer is given
        for (int i = 0; i < 2 * go; ++i) {               // each once to hear it out, once to go on
            for (int n = 0; n < pick && g.talk.asks(); ++n)
                g.talk.key(Talk::Key::Down);
            g.talk.key(Talk::Key::Go);
        }
        return;
    }
    if (what.rfind("deck", 0) == 0) { // deck: the first tape in your pocket; deck:car, at the wheel; deck:in, playing
        static int put = 0;
        if (put++)
            return;
        g.first = {Night::Beat::Deck, 0}, g.talk = {};
        g.me.tapes["mwema"] = 2;
        const Spot s = g.world.nearest(g.tapes.all[0].at.x, g.tapes.all[0].at.z, 200);
        const RoadPoint& q = g.world.at(s);
        g.car.place(g.world, q.p - q.right * (g.world.roads[size_t(s.road)].half * .5f), q.dir);
        if (what == "deck")
            g.foot.stand(g.car.pos + q.right * 4, 1);
        else
            g.foot.folk.me().away = true, g.foot.door = Foot::Door::In;
        if (what == "deck:in")
            g.load();
        return;
    }
    if (what.rfind("late", 0) == 0) { // late:<seconds in the garage after the drive>; late:page
        static int put = 0;
        if (put++)
            return;
        g.talk = {}, g.sky.held = 0, g.sky.rain = 0;
        g.first = {Night::Beat::Still, float(atoi(what.c_str() + 5))};
        g.car.place(g.world, g.world.bay.at(Game::kLane, 1.2f), g.world.bay.z);
        g.foot.stand(g.world.bay.at(1.2f, 5.4f), std::atan2(-3.f * g.world.bay.x.x, -3.f * g.world.bay.x.z));
        for (const char* s : {"asked-where", "tea-hot", "met-won", "went-to-car"})
            ++g.me.said[s];
        if (what == "late:page")
            g.first = {Night::Beat::Page, 60};
        return;
    }
    if (what.rfind("home", 0) == 0) { // home: three cars of yours, one of them hurt; home:talk, on foot with her
        static int put = 0;
        if (!put++) {
            g.drive();
            for (const Job& j : jobs())
                g.me.jobs[j.id] = 1;
            g.me.cars.push_back({.model = Model::Kifaru, .hue = 2.2f});
            g.me.cars.push_back({.model = Model::Chiriku});
            g.me.cars[1].wear.dent[3] = .7f;
            g.car.place(g.world, g.world.bay.at(Game::kLane, 1.2f), g.world.bay.z);
            if (what != "home") {
                g.foot.stand(g.world.floor(5.2f, -4.7f), std::atan2(g.world.bay.z.x, g.world.bay.z.z));
                g.work.keeper = g.world.floor(5.6f, -6.2f);
            }
            g.yard = what == "home:yard";
        } else if (put == 9 && what == "home:talk")
            g.use();
        return;
    }
    if (what.rfind("goal:", 0) == 0) { // goal:<metres>: nearly there with the gearbox, that far down the street
        static bool put = false;
        if (std::exchange(put, true))
            return;
        back(g, .5f);
        const Place& p = *g.work.place("garage");
        const Road& r = g.world.roads[size_t(p.road.road)];
        const RoadPoint& q = r.at(p.road.i - int(atof(what.c_str() + 5) / World::kStep));
        g.car.place(g.world, q.p - q.right * (r.half * .5f), q.dir);
        g.guide.to(g.car.pos, g.car.fwd(), p.door, p.name);
        return;
    }
    if (what.rfind("back:", 0) == 0) {
        static bool gone = false;
        if (!std::exchange(gone, true))
            back(g, float(atof(what.c_str() + 5)));
        return;
    }
    if (what.rfind("rival:", 0) == 0)
        return rival(g, what);
    if (what.rfind("mark:", 0) == 0)
        return mark(g, what);
    if (what.rfind("car:", 0) == 0)
        return car(g, what);
    if (what.rfind("door", 0) == 0) { // getting in: `door:1` is Nyuki's, `door:0` Kifaru's
        static int done = 0;
        if (done == 0) {
            g.drive();
            g.me.cars.push_back({.model = what == "door:1" ? Model::Nyuki : Model::Kifaru});
            g.take(g.me.cars.size() - 1);
            g.foot.stand(g.car.pos + g.car.right() * 2.6f - g.car.fwd() * 1.6f, 0);
            done = 1;
        } else if (done == 1 && t > .6f)
            done = 1 + g.foot.enter(g.car);
        return;
    }
    if (what.rfind("yard:", 0) == 0)
        return yard(g, what);
    if (what.rfind("tape:", 0) == 0 || what.rfind("held:", 0) == 0)
        return visit(g, what, t);
    if ((what == "stall" || what == "spill") && t > 1 && stall.x == 0) {
        float near = 1e9f;
        for (const Loose::Item& i : g.loose.items)
            if (const float d = len(i.pos - g.at()); i.kind == Loose::Kind::Basket && d < near)
                near = d, stall = i.pos;
        const Spot s = g.world.nearest(stall.x, stall.z);
        const RoadPoint& q = g.world.at(s);
        if (what == "spill") {
            const V3 at = stall - q.dir * 9;
            g.foot.reset();
            g.car.place(g.world, {at.x, 0, at.z}, q.dir);
            g.car.vel = q.dir * 15;
        } else
            g.foot.stand(stall - q.right * (s.lateral > 0 ? 3.f : -3.f),
                         std::atan2(s.lateral > 0 ? -q.right.x : q.right.x, s.lateral > 0 ? -q.right.z : q.right.z));
    }
    auto every = [&](float a) { return int(t * a) != int((t - 1 / 60.f) * a); };
    k.run = what == "run";
    k.ahead = what == "run" || what == "carry" || what == "walk";
    k.guard = what == "guns" || (what == "fight" && std::fmod(t, 3.f) > 2.2f);
    if (what == "fight" && every(4.6f))
        (int(t * 4.6f) % 5 == 4 ? k.kick : k.strike) = true;
    if (what == "guns" && t > 1 && every(1.6f))
        k.strike = true;
    if (what == "down" && every(1))
        for (size_t i = 1; i < g.foot.folk.all.size(); ++i)
            if (int(i) <= int(t))
                g.foot.folk.hurt(g.foot.folk.all[i], 0, 60, g.foot.facing(), 4, 2);
    if (posed(what))
        for (Body& b : g.foot.folk.all)
            b.mind.notice = 0, b.mind.awake = false;
}
/// Where these pictures are taken from, when it is not over the shoulder.
inline void frame(const Game& g, const std::string& what, View& v, float aspect) {
    if (what.rfind("hers:", 0) == 0) { // hers:<right>,<up>,<out>,<at right>,<at up>,<at out>,<lens>: design pictures
        float e[7] = {};
        sscanf(what.c_str(), "hers:%f,%f,%f,%f,%f,%f,%f", e, e + 1, e + 2, e + 3, e + 4, e + 5, e + 6);
        const V3 eye = g.world.bay.at(e[0], e[2]) + V3{0, e[1], 0}, to = g.world.bay.at(e[3], e[5]) + V3{0, e[4], 0};
        v = View(eye, to - eye, {0, 1, 0}, e[6], aspect, .1f, 5200);
    }
    if (what == "spill" && stall.x != 0) {
        const RoadPoint& q = g.world.at(g.world.nearest(stall.x, stall.z));
        const V3 in = q.right * (dot(q.p - stall, q.right) > 0 ? 1.f : -1.f),
                 eye = stall + in * 4.6f + q.dir * 6.5f + V3{0, .9f, 0};
        v = View(eye, stall + V3{0, .5f, 0} - eye, {0, 1, 0}, .85f, aspect, .1f, 5200);
    }
    if (int n = 0; sscanf(what.c_str(), "ride:%d", &n) > 0) { // ride:<kind>: whoever of them leans furthest just now
        const Mover* most = nullptr;
        for (const Mover& m : g.traffic.all)
            if (int(m.ride) == n && len(m.pos - g.at()) < 330 &&
                (!most ||
                 std::fabs(m.lean) + .6f * float(m.blink != 0) > std::fabs(most->lean) + .6f * float(most->blink != 0)))
                most = &m;
        if (most) {
            const V3 eye = most->pos - most->fwd * 7.5f + norm(cross(most->fwd, {0, 1, 0})) * 2.2f + V3{0, 2.1f, 0};
            v = View(eye, most->pos + V3{0, .9f, 0} - eye, {0, 1, 0}, .72f, aspect, .1f, 5200);
        }
    }
    if (what.rfind("door", 0) == 0) {
        const V3 eye = g.car.pos + g.car.right() * 4.2f - g.car.fwd() * 3.4f + V3{0, 1.1f, 0};
        v = View(eye, g.car.pos + g.car.right() * .7f + V3{0, .25f, 0} - eye, {0, 1, 0}, .72f, aspect, .1f, 5200);
    }
    if (int n = 0, turn = 0, near = 0; sscanf(what.c_str(), "who:%d:%d:%d", &n, &turn, &near) > 0) {
        const Body& b = g.foot.folk.me();
        const float a = b.face + float(turn) * .0174533f;
        const V3 to{-std::sin(a), 0, -std::cos(a)}, mid = b.pos + V3{0, near ? 1.62f : .95f, 0};
        const V3 eye = mid + to * (near ? 1.5f : 4.3f) + V3{0, .1f, 0};
        v = View(eye, mid - eye, {0, 1, 0}, near ? .44f : .52f, aspect, .1f, 5200);
    }
    if (!posed(what))
        return;
    const Body& b = g.foot.folk.me();
    const bool close = what == "face";
    const V3 mid = b.pos + b.right() * (close ? .43f : 3.f),
             eye = mid + b.forward() * (close ? 1.15f : 5.6f) + V3{0, close ? 1.6f : 1.35f, 0};
    v = View(eye, mid + V3{0, close ? 1.55f : .92f, 0} - eye, {0, 1, 0}, .62f, aspect, .1f, 5200);
}
} // namespace stage
