// Plays every job from the first word to the pay, on foot where it matters, with somebody ordinary at the keys.
#include "game/game.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
namespace {
int bad = 0;
void need(bool ok, const std::string& what) {
    if (!ok)
        printf("FAIL  %s\n", what.c_str());
    bad += !ok;
}
/// Walks straight at something and goes round whatever stops it. False when it takes too long.
bool walk(Game& g, V3 to, float within, float limit) {
    FootKeys k;
    float stuck = 0, away = 0, t = 0, turn = .9f;
    for (; t < limit; t += .01f) {
        const V3 d = to - g.at();
        if (std::hypot(d.x, d.z) < within)
            return true;
        const Body& b = g.foot.folk.me();
        stuck = b.pace < 1 ? stuck + .01f : 0;
        if (stuck > .4f)
            away = 1.1f, stuck = 0, turn = -turn * 1.15f;
        away -= .01f;
        g.foot.yaw = std::atan2(-d.x, -d.z) + (away > 0 ? turn : 0);
        k.ahead = true;
        k.run = true;
        g.run({}, k, .01f);
        g.foot.folk.news.clear();
    }
    return false;
}
void pass(Game& g, float seconds) {
    FootKeys k;
    for (float t = 0; t < seconds; t += .01f)
        g.run({}, k, .01f);
}
/// Puts the car on the road by a place, as if it had been driven there, and gets out.
bool arrive(Game& g, const Place& p, const std::string& who) {
    if (g.foot.out())
        g.foot.door = Foot::Door::In, g.foot.folk.me().away = true;
    const Road& r = g.world.roads[size_t(p.road.road)];
    const RoadPoint& q = r.at(p.road.i + 8);
    g.car.place(g.world, q.p - q.right * (r.half * .5f), q.dir);
    pass(g, .6f);
    need(g.use(), who + ": could not get out of the car at " + p.name);
    pass(g, 1);
    need(g.foot.steady(), who + ": still not standing at " + p.name);
    return g.foot.steady();
}
} // namespace
int main() {
    const World world;
    Game g(world);
    g.drive();
    g.traffic.density = 0;
    g.me.rep = Career::repFor(6);
    int played = 0;
    for (const Job& j : jobs()) {
        const std::string who = j.title;
        need(g.work.open(j, g.me), who + ": is not open when its turn comes");
        const Place* home = g.work.place(j.from);
        need(home != nullptr, who + ": nobody knows where it starts");
        if (!home || !arrive(g, *home, who))
            continue;
        need(walk(g, home->door, 1.8f, 30), who + ": cannot walk to who gives it");
        need(g.prompt() && !strcmp(g.prompt(), "Talk"), who + ": nobody to talk to");
        g.use();
        need(g.work.offer == &j, who + ": another job is offered");
        g.accept(true);
        const long before = g.me.money;
        while (g.work.now == &j) {
            const size_t step = g.work.step;
            const Task& t = j.tasks[step];
            const Place* p = g.work.place(t.place);
            need(p != nullptr, who + ": a place that does not exist");
            if (!p)
                break;
            if (len(p->door - g.at()) > 60) {
                if (g.work.loaded && j.pace > 0)
                    need(g.work.left > 60 && g.work.left < 600, who + ": strange time to do it in");
                if (!arrive(g, *p, who))
                    break;
            }
            pass(g, .1f);
            if (t.what == Task::Beat) { // the fights themselves are measured by fight_check
                const int n = g.foot.folk.standing();
                need(n == t.fists + t.pistols + t.shotguns, who + ": not everyone came");
                for (size_t i = 1; i < g.foot.folk.all.size(); ++i) {
                    Body& o = g.foot.folk.all[i];
                    need(world.ground(o.pos.x, o.pos.z).water < .3f, who + ": someone stands in the water");
                    need(g.foot.folk.sight(o.pos + V3{0, 1.2f, 0}, g.work.crate() + V3{0, 1.2f, 0}) > .9f ||
                             len(o.pos - g.work.crate()) < 14,
                         who + ": someone is out of the way");
                    g.foot.folk.hurt(o, 0, 999, {1, 0, 0}, 3, 2);
                }
                pass(g, .2f);
            } else {
                const V3 to = t.what == Task::Fetch ? g.work.crate() : p->door;
                need(walk(g, to, t.what == Task::Fetch ? 1.6f : 2.2f, 40), who + ": cannot reach \"" + t.say + "\"");
                pass(g, .7f);
                const char* w = g.prompt();
                need(w && !strcmp(w, t.what == Task::Fetch ? "Pick up" : "Hand over"),
                     who + ": F does nothing at \"" + t.say + "\"");
                if (!g.use())
                    break;
            }
            pass(g, .8f);
            if (g.work.now == &j && g.work.step == step) {
                need(false, who + ": stuck at \"" + t.say + "\"");
                break;
            }
        }
        need(g.work.last == &j && g.work.end == Work::End::Done && g.me.money > before, who + ": was not paid");
        printf("  ok  %s, %ld shillings\n", j.title, g.work.paid);
        played += g.work.end == Work::End::Done;
        if (g.work.now)
            g.work.drop(Work::End::Dropped, g.foot, g.guide);
    }
    need(played == int(jobs().size()), "every job can be done");
    // Getting back in, being knocked out, and what is remembered
    g.foot.stand(g.car.pos + g.car.right() * 2.2f, 0);
    need(g.prompt() && !strcmp(g.prompt(), "Get in"), "the car can be entered from beside it");
    g.use();
    pass(g, 2.5f);
    need(!g.foot.out(), "and it was");
    need(g.use(), "out again");
    pass(g, 1);
    const long rich = g.me.money;
    g.foot.folk.hurt(g.foot.folk.me(), -1, 999, {1, 0, 0}, 3, 2);
    pass(g, 4);
    need(g.woke && g.foot.folk.me().health > 90 && g.me.money < rich, "knocked out, you wake up at the clinic, poorer");
    need(g.prompt() != nullptr, "and there is something to do there");
    const std::string file = (std::filesystem::temp_directory_path() / "usiku_job_check.txt").string();
    Career read;
    need(g.me.save(file) && read.load(file), "saved and read");
    need(read.jobs == g.me.jobs && read.pistol == g.me.pistol && read.shotgun == g.me.shotgun,
         "jobs and weapons are remembered");
    std::filesystem::remove(file);
    printf(bad ? "%d things are wrong\n" : "every job can be played to the end\n", bad);
    return bad != 0;
}
