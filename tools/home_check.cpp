// Mama Wanjiru's garage: in and out by car, in on foot, what stands in it, and what she has to say.
#include "game/game.hpp"

#include <cstdio>
#include <cstring>
namespace {
int bad = 0;
void want(bool ok, const std::string& what, float got = 0) {
    if (!ok && ++bad < 20)
        printf("FAILED  %s (%.2f)\n", what.c_str(), double(got));
}
void run(Game& g, float seconds, const Keys& keys = {}) {
    for (float t = 0; t < seconds; t += 1 / 60.f)
        g.run(keys, 1 / 60.f);
}
/// Lets somebody talk until there is something to answer, or until they are done.
void listen(Game& g) {
    for (int i = 0; i < 60 * 60 && g.talk.on() && !g.talk.asks(); ++i)
        g.run({}, 1 / 60.f);
}
void meet(Game& g) {
    g.foot.stand(g.work.keeper + g.world.bay.z * 1.3f, 0);
    run(g, .2f);
}
} // namespace
int main() {
    const World w;
    const Bay& b = w.bay;
    want(b.on, "the garage stands");
    for (float r : {-3.f, 4.4f, 10.f})
        for (float out : {-7.f, 0.f, 8.f}) {
            const V3 p = w.floor(r, out);
            want(!w.ground(p.x, p.z).road && b.in(p), "no road runs through it", r);
            want(std::fabs(p.y - b.o.y) < .4f, "its floor is nearly level", p.y - b.o.y);
        }
    { // the first night begins inside, and the car comes out of there without a scratch
        Game g(w);
        g.firstNight();
        want(b.in(g.car.pos), "tonight the car starts in the garage");
        g.foot.folk.me().away = true, g.foot.door = Foot::Door::In, g.first = {}, g.talk = {};
        float hit = 0;
        for (int i = 0; i < 60 * 6 && b.ahead(g.car.pos) < 11; ++i) {
            g.run({.gas = g.car.speed() < 7}, 1 / 60.f);
            hit = std::max(hit, g.car.crash);
        }
        want(b.ahead(g.car.pos) >= 11 && hit < .05f, "it drives straight out", hit);
    }
    Game g(w);
    g.drive();
    g.traffic.density = 0, g.traffic.clear();
    { // and in again
        g.car.place(w, b.at(Game::kLane, 13), b.z * -1.f);
        float hit = 0;
        for (int i = 0; i < 60 * 8 && (b.ahead(g.car.pos) > 1.5f || g.car.speed() > .5f); ++i) {
            const bool near = b.ahead(g.car.pos) < 5;
            g.run({.gas = !near && g.car.speed() < 6, .brake = near && g.car.ahead() > .3f}, 1 / 60.f);
            hit = std::max(hit, g.car.crash);
        }
        run(g, .5f);
        want(b.in(g.car.pos) && hit < .05f, "you can drive in", hit);
        want(g.doorstep() != nullptr, "and see to your cars from the wheel");
    }
    // One car for the lift, one over the pit, and never the one you drive
    want(g.inside().empty(), "with one car there is nothing else of yours in there");
    g.me.cars.push_back({.model = Model::Kifaru});
    g.me.cars.push_back({.model = Model::Chiriku});
    g.me.cars[2].wear.dent[3] = .8f;
    auto in = g.inside();
    want(in.size() == 2 && !in[0].lift && in[1].lift, "the broken one goes up on the lift");
    g.take(2);
    in = g.inside();
    want(in.size() == 2 && in[0].which == 0 && in[1].which == 1, "and changes places with the one you came in");
    want(in[0].lift != in[1].lift, "no two in one place");
    // Left in town, and another one taken out on foot
    g.car.place(w, w.roads[0].at(300).p, w.roads[0].at(300).dir);
    for (const Job& j : jobs()) // she has asked for everything she had to ask
        g.me.jobs[j.id] = 1;
    run(g, .2f);
    want(b.ahead(g.work.keeper) < 0, "with nothing to ask she is at her bench");
    meet(g);
    want(g.prompt() && !strcmp(g.prompt(), "Talk"), "you can talk to her there");
    g.take(0);
    want(b.in(g.car.pos), "the car you ask for is rolled out into the free place");
    // What she says: never the same thing twice running, and each answer does what it says
    std::string before;
    for (int i = 0; i < 9; ++i) {
        meet(g);
        want(g.use() && g.talk.on() && g.talk.chat.id == "hers", "she talks to you");
        const std::string now = g.talk.words();
        want(now != before, "she never says the same thing twice running: " + now);
        before = now;
        listen(g);
        const size_t many = g.talk.now().replies.size();
        want(many == 3, "there are three things to say");
        const int pick = i % 3;
        const bool doors = g.talk.now().replies[2].keeps == "asked-doors";
        g.talk.say(pick);
        for (int k = 0; k < 60 * 40 && g.talk.on() && g.talk.chat.id == "hers"; ++k)
            g.run({}, 1 / 60.f);
        run(g, .1f);
        want(g.yard == (pick == 0), "asking about the car opens the page about the car");
        g.yard = false;
        want((g.work.offer != nullptr) == (pick == 1), "asking for work gets you work");
        if (g.work.offer) {
            listen(g);
            g.talk.say(1);
            run(g, 5);
            want(!g.work.offer && !g.work.now && !g.talk.on(), "which you can turn down");
        }
        want(!doors || pick != 2 || g.me.said.contains("asked-doors"), "you ask about the doors only once");
    }
    // Something new to ask: she comes to the door, but not while you are looking
    g.me.jobs.erase("spare-parts");
    run(g, .2f);
    want(b.ahead(g.work.keeper) < 0, "she does not jump across the room");
    g.foot.stand(w.roads[0].at(300).p, 0);
    run(g, .2f);
    want(b.ahead(g.work.keeper) > 5, "and waits at the door when you come back");
    g.foot.stand(g.work.keeper + b.z * 1.3f, 0);
    run(g, .2f);
    want(g.use() && g.work.offer && std::string(g.work.offer->id) == "spare-parts", "to ask for it herself");
    puts(bad ? "" : "ok");
    return bad != 0;
}
