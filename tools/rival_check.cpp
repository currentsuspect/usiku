// The people you keep meeting: they turn up on their own ground, race fairly to somewhere real, and pay what they owe.
#include "game/game.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <future>
namespace {
int bad = 0;
constexpr float dt = 1 / 400.f;
void need(bool ok, const std::string& what, double n) {
    if (!ok)
        printf("FAIL  %s (%.2f)\n", what.c_str(), n);
    bad += !ok;
}
struct Tale {
    std::string says;
    bool met = false, raced = false, ended = false, won = false, sane = true;
    float seen = 0, popped = 1e9f, took = 0, gap = 0, home = 1e9f, thought = 0, asked = 0, ahead = 1, metres = 0,
          put = 0;
    long before = 0, after = 0;
};
/// One evening with one of them. `push`: how hard the player drives.
Tale evening(const World& w, const Driver& d, float push, int wins, unsigned turn) {
    Tale t;
    Rivalry r;
    Career me;
    me.rep = Career::repFor(d.level);
    me.money = 100000;
    me.mine() = {.model = Model::Kifaru, .parts = every(d.parts)};
    if (wins)
        me.rivals[d.id] = wins;
    Car c;
    c.s = me.spec();
    Hands h;
    const auto spots = places(w);
    const float a = float(turn) * 2.1f;
    const Spot s = w.nearest(d.x + d.reach * .3f * std::cos(a), d.z + d.reach * .3f * std::sin(a), 900);
    const RoadPoint& p = w.at(s);
    c.place(w, p.p, p.dir);
    const std::vector<Mover> nobody;
    for (float at = 0; at < 90 && !t.met; at += dt) { // waiting for them to come by
        c.step(w, h({.hand = true}, c, dt), dt);
        r.step(w, c, false, true, nobody, me, dt);
        if (r.state == Rivalry::State::Cruising) {
            t.met = r.who == &d;
            t.popped = len(r.them->car.pos - c.pos);
        }
        t.seen = at;
    }
    if (!t.met)
        return t;
    // Pulling up beside them: put there, the driving up is not what is being tested
    t.before = me.money;
    for (float at = 0; at < 90 && r.them && !t.raced; at += dt) {
        r.step(w, c, false, true, nobody, me, dt);
        if (at < 5 || !r.them)
            continue;
        const Car& o = r.them->car;
        c.place(w, o.pos - o.fwd() * 9, o.fwd());
        c.vel = o.vel;
        if (!r.asking(c, false, false))
            continue;
        const auto then = std::chrono::steady_clock::now();
        t.raced = r.accept(w, spots, me);
        t.thought = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - then).count();
        t.asked += 1;
    }
    if (!t.raced)
        return t;
    const Car& o = r.them->car;
    t.metres = r.way.length();
    for (int i = 3; i < 10; ++i) // nobody has to turn round first
        t.ahead = std::min(t.ahead, dot(r.way.at(i).dir, o.fwd()));
    const Route road = r.way;
    Autopilot bot{.push = push};
    V3 was = o.pos;
    float idle = 0, best = 1e9f;
    for (float at = 0; at < 400 && r.on(); at += dt) {
        const V3 d = o.pos - c.pos;
        const float z = dot(d, c.fwd()), x = dot(d, c.right()), room = road.width(std::max(0, bot.at)) - 1.2f;
        float want = 0; // pull out to go past, as anybody would
        if (z > 0 && z < 40 && std::fabs(x) < 3)
            want = std::clamp(bot.off + x + (bot.off + x > 0 ? -3.2f : 3.2f), -room, room);
        bot.lane = toward(bot.lane, want, 5 * dt);
        Keys k = bot(road, c, dt);
        if (r.state == Rivalry::State::Count && c.speed() > 9)
            k.gas = false;
        idle = r.mine < best - 3 || r.state == Rivalry::State::Count ? 0 : idle + dt;
        if (idle <= 0)
            best = r.mine;
        if (idle > 5) { // R puts you back on the road
            const RoadPoint& q = road.at(std::max(0, bot.at));
            c.place(w, q.p, q.dir);
            h.reset();
            idle = 0;
        }
        c.step(w, h(k, c, dt), dt);
        r.step(w, c, false, true, nobody, me, dt);
        t.sane &= std::isfinite(o.pos.x + c.pos.x);
        t.put += len(o.pos - was) > 5;
        was = o.pos;
        t.took = at;
        if (r.on())
            t.gap = r.theirs - r.mine;
    }
    t.ended = !r.on();
    t.home = std::min(len(road.p.back().p - c.pos), len(road.p.back().p - o.pos));
    t.won = r.news == Rivalry::News::Won || r.news == Rivalry::News::Beaten;
    t.after = me.money;
    if (t.won && wins + 1 == Rivalry::kEnough)
        need(r.news == Rivalry::News::Beaten && me.mine().parts[size_t(d.gift)] == d.parts + 1,
             std::string(d.name) + " hands something over", me.mine().parts[size_t(d.gift)]);
    return t;
}
} // namespace
/// Nobody says the same thing twice running, whoever keeps winning.
void words() {
    for (const Driver& d : drivers())
        for (int who = 0; who < 3; ++who) { // you always lose, always win, or it goes back and forth
            Career me;
            std::string last = greets(d, me);
            for (int n = 0; n < 9; ++n) {
                const bool won = who == 1 || (who == 2 && n % 2);
                me.rivals[d.id] += won;
                remember(d, me, won);
                const std::string now = greets(d, me);
                need(now != last && now != d.hail[0], std::string(d.name) + " says \"" + now + "\" again", n);
                last = now;
            }
        }
    Career me;
    me.said["pulled"] = 1;
    need(greets(drivers()[0], me) != drivers()[0].hail[0], "Wanjiku knows you from the first night", 0);
}
int main() {
    static World w;
    words();
    struct Run {
        const Driver* d;
        bool quick;
        std::future<Tale> t;
    };
    std::vector<Run> all;
    for (const Driver& d : drivers())
        for (unsigned turn = 0; turn < 5; ++turn)
            all.push_back({&d, turn < 3,
                           std::async(
                               std::launch::async,
                               [&d, turn] { return evening(w, d, turn < 3 ? .84f : .36f, turn < 3 ? 2 : 0, turn); })});
    int won = 0, lost = 0;
    for (Run& r : all) {
        const Tale t = r.t.get();
        const std::string n = std::string(r.d->name) + (r.quick ? ", driving hard" : ", driving gently");
        printf("%-26s seen after %4.0f s at %3.0f m, raced %4.0f m in %3.0f s, put back %.0f, %s by %3.0f m, money "
               "%+ld, chosen in %.0f ms\n",
               n.c_str(), double(t.seen), double(t.popped), double(t.metres), double(t.took), double(t.put),
               t.won ? "won" : "lost", double(std::fabs(t.gap)), t.after - t.before, double(t.thought));
        need(t.met, n + ": turns up on their own ground", t.seen);
        need(t.popped > 100, n + ": never out of thin air", t.popped);
        need(t.raced, n + ": takes the challenge", 0);
        need(t.home < 60, n + ": it ends where they said it would", t.home);
        need(t.ahead > -.8f, n + ": nobody has to turn round to start", t.ahead);
        need(t.ended && t.sane, n + ": the race comes to an end", t.took);
        need(t.put <= 1, n + ": they can drive the whole way", t.put);
        need(t.after - t.before == (t.won ? r.d->stake : -r.d->stake), n + ": the stake changes hands once",
             double(t.after - t.before));
        (r.quick ? won : lost) += r.quick ? t.won : !t.won;
    }
    need(won >= 11, "driving hard usually beats them, of eighteen", won);
    need(lost >= 9, "driving gently seldom does, of twelve", lost);
    { // no money, no race; no name, no meeting; the police come first
        Rivalry r;
        Career me;
        Car c;
        const Spot s = w.nearest(drivers().back().x, drivers().back().z, 900);
        c.place(w, w.at(s).p, w.at(s).dir);
        const std::vector<Mover> nobody;
        for (float at = 0; at < 60; at += .01f)
            r.step(w, c, false, true, nobody, me, .01f);
        need(!r.who, "nobody races a stranger", 0);
    }
    { // the save remembers
        Career a, b;
        a.rivals["neema"] = 2;
        const std::string f = (std::filesystem::temp_directory_path() / "usiku_rival_check.txt").string();
        need(a.save(f) && b.load(f) && b.rivals == a.rivals, "the save remembers who was beaten",
             double(b.rivals.size()));
        std::filesystem::remove(f);
    }
    puts(bad ? "nobody shows up" : "the streets have names");
    return bad != 0;
}
