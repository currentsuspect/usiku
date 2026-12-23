// The way back on the first night: Wanjiku comes up beside you, says her piece, and whatever you do about it comes
// round again when you hand over the gearbox.
#include "game/game.hpp"

#include <cstdio>
#include <string>
int bad = 0;
void want(bool ok, const std::string& what, float n) {
    if (!ok)
        ++bad, printf("FAILED  %s (%.1f)\n", what.c_str(), n);
}
enum class Way { Race, Refuse, Silent, Out, Slow };
void night(const World& w, Way way, const std::string& name) {
    Game g(w);
    g.firstNight();
    FootKeys none;
    auto idle = [&](float seconds) {
        for (int i = 0; i < int(seconds * 60); ++i)
            g.run({}, none, 1 / 60.f);
    };
    idle(Night::kArrive + .1f);
    for (int i = 0; i < 60 * 150 && g.talk.on(); ++i) {
        g.run({}, none, 1 / 60.f);
        if (g.talk.asks())
            g.talk.key(Talk::Key::Go);
    }
    idle(.1f);
    g.foot.stand(g.work.place("depot")->door, 0);
    idle(.2f);
    g.foot.stand(g.work.crate() + V3{0, 0, 1}, 0);
    idle(.2f);
    want(g.use() && g.work.loaded, name + ": the gearbox is picked up", 0);
    idle(1.5f);
    g.foot.reset(); // back in the seat, at the kerb, facing the way home
    const Spot s = w.nearest(g.work.place("depot")->door.x, g.work.place("depot")->door.z, 60);
    const std::vector<Spot> line = w.path(s, g.work.goal()->road);
    const Route road(w, line, false);
    g.car.place(w, road.at(3).p - road.at(3).right * (road.width(3) * .5f), road.at(3).dir);
    g.guide.to(g.car.pos, g.car.fwd(), g.work.goal()->door, g.work.goal()->name);
    const long had = g.me.money;
    Autopilot me{.push = way == Way::Slow ? .3f : .62f};
    float met = 0, spoke = 0, beside = 0, talked = 0, over = 0, t = 0, hit = 0;
    bool asked = false, out = false;
    int begun = 0, cuts = 0;
    for (; t < 260; t += 1 / 60.f) {
        const Keys k = [&] {
            me.lane = -road.width(std::max(0, me.at)) * .45f;
            Keys q = me(road, g.car, 1 / 60.f);
            const float cap = g.rivalry.on() && way == Way::Race ? 60.f : way == Way::Slow ? 9.f : 15.f;
            q.gas &= g.car.speed() < cap;
            return q;
        }();
        const bool stop = way == Way::Out && spoke && t > spoke + 2;
        g.run(stop ? Keys{.brake = g.car.speed() > 1, .hand = true} : k, none, 1 / 60.f);
        if (getenv("TELL") && int(t * 60) % 120 == 0)
            printf("t %.0f v %.1f her %.1f gap %.1f on %d %s at %d/%zu left %.0f state %d crash %.2f\n", t,
                   g.car.speed(), g.rivalry.them ? g.rivalry.them->car.speed() : -1,
                   g.rivalry.them ? len(g.rivalry.them->car.pos - g.car.pos) : -1, int(g.talk.on()),
                   g.talk.on() ? g.talk.words().substr(0, 18).c_str() : "", me.at, road.p.size(), g.guide.left,
                   int(g.rivalry.state), g.car.crash);
        const float gap = g.rivalry.them ? len(g.rivalry.them->car.pos - g.car.pos) : 1e9f;
        if (g.rivalry.them && !met)
            met = t, want(gap > 35, name + ": she does not appear out of the air", gap);
        want(!g.held(), name + ": your hands stay on the wheel", t);
        if (g.talk.on() && g.talk.chat.id == "pulled") {
            if (!spoke)
                spoke = t;
            begun += g.talk.at == 0 && g.talk.cuts != cuts;
            cuts = g.talk.cuts;
            talked += 1, beside += gap < 13;
            hit = std::max(hit, g.car.crash);
            if (way == Way::Out && t > spoke + 2 && !out)
                out = g.use();
            if (way != Way::Silent && g.talk.asks()) {
                const bool last = g.talk.now().replies.size() == 2;
                g.talk.say(last ? (way == Way::Refuse ? 1 : 0) : 0), asked = true;
            }
        }
        if (g.first.met != Met::Nobody && g.first.met != Met::Talking && g.first.met != Met::Racing && !over)
            over = t;
        if (over && t > over + 8)
            break;
    }
    printf("%-7s seen at %3.0f s, speaks at %3.0f, beside you %3.0f%% of it, settled at %3.0f, bumped %.2f, ends %d\n",
           name.c_str(), met, spoke, 100 * beside / std::max(1.f, talked), over, hit, int(g.first.met));
    want(begun == 1, name + ": she says it once", float(begun));
    want(spoke > 0 && spoke - met < 40, name + ": she catches up and speaks", spoke - met);
    if (way != Way::Out)
        want(beside > .8f * talked, name + ": and stays beside you while she does", beside / std::max(1.f, talked));
    const Met end = g.first.met, right = way == Way::Refuse ? Met::Refused : Met::Ignored;
    if (way == Way::Race || way == Way::Slow)
        want(asked && (end == Met::Won || end == Met::Lost) && g.me.said.contains("raced-wanjiku") &&
                 g.me.money == had + (end == Met::Won ? 200 : -200),
             name + ": the race is run, for the price of two chapatis", float(g.me.money - had));
    else
        want(end == right && g.me.money == had, name + ": and what you did is what it was", float(end));
    if (way != Way::Out)
        want(hit < .15f, name + ": and never touches you", hit);
    if (way == Way::Slow)
        want(end == Met::Lost, name + ": taking it easy loses", 0);
    want(g.work.now && g.work.loaded && g.guide.on() && g.first.beat == Night::Beat::Errand,
         name + ": the gearbox is still on its way", 0);
    // Handing it over
    const Place& p = *g.work.place("garage");
    g.foot.stand(p.door + V3{-std::sin(p.face), 0, -std::cos(p.face)} * 1.2f, p.face + 3.14159f);
    idle(.2f);
    want(g.use() && !g.work.now, name + ": it is handed over", 0);
    idle(.1f);
    bool told = false;
    for (const Words& q : g.talk.chat.all)
        told |= q.words.find("Wanjiku") != std::string::npos;
    want(g.talk.on() && g.talk.chat.id == "brought" && told, name + ": Mama Wanjiru has heard about it", 0);
    want(!g.rivalry.on(), name + ": and nobody is racing any more", 0);
}
int main(int argc, char** argv) {
    static World w;
    const std::string only = argc > 1 ? argv[1] : "";
    const std::pair<Way, const char*> all[] = {
        {Way::Race, "race"}, {Way::Refuse, "refuse"}, {Way::Silent, "silent"}, {Way::Out, "out"}, {Way::Slow, "slow"}};
    for (auto& [way, name] : all)
        if (only.empty() || only == name)
            night(w, way, name);
    puts(bad ? "" : "ok");
    return bad != 0;
}
