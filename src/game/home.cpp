// Mama Wanjiru's garage: the cars of yours that stand in it, where she is, and what she says when you walk in.
#include "game/game.hpp"

#include <cstring>
namespace {
constexpr float kNear = 2.4f, kUnseen = 45;
bool hers(const Job& j) {
    return !strcmp(j.from, "garage");
}
bool done(const Career& me, const Job& j) {
    const auto it = me.jobs.find(j.id);
    return it != me.jobs.end() && it->second > 0;
}
} // namespace
const Job* usual(const Career& me) {
    for (const Job& j : jobs())
        if (hers(j) && done(me, j))
            return &j;
    return nullptr;
}
std::vector<Game::Kept> Game::inside() const {
    std::vector<Kept> all;
    bool lift = false, pit = false;
    for (size_t i = 0; i < me.cars.size(); ++i) {
        if (i == me.driving || (lift && pit))
            continue;
        const bool up = pit || (!lift && !repairs(me.cars[i]).empty());
        (up ? lift : pit) = true;
        all.push_back({i, up});
    }
    return all;
}
void Game::take(size_t which) {
    if (which >= me.cars.size() || which == me.driving)
        return;
    me.driving = which;
    refit();
    // On foot in the garage with the last one left somewhere in town: this one is rolled out into the free place
    const Bay& b = world.bay;
    const bool rolled = b.on && foot.out() && !b.in(car.pos) && len(at() - b.o) < 16;
    const V3 to = rolled ? b.at(kLane, 1.2f) : car.pos, dir = rolled ? b.z : car.fwd();
    car.place(world, to, dir);
    hands.reset();
}
const Place* Game::doorstep() const {
    const Place* p = work.place("garage");
    const bool calm =
        mode == Mode::Drive && !busy() && !held() && !work.offer && down <= 0 && police.state == Police::State::Quiet;
    const bool here = world.bay.in(at()) || (foot.out() && len(p->door - at()) < 6);
    return calm && here && !challenger() && car.speed() < 2 ? p : nullptr;
}
/// At the mouth of the bay when she wants something from you, at her bench when she does not. She walks over while you
/// are too far away to see it.
void Game::keeper() {
    const Place& p = *work.place("garage");
    if (first.late()) { // she has gone to bed
        work.keeper = {0, -900, 0};
        return;
    }
    bool waits = first.on() || work.now || !world.bay.on;
    for (const Job& j : jobs())
        waits |= hers(j) && work.open(j, me) && !done(me, j);
    if (len(p.door - at()) > kUnseen)
        work.keeper = waits ? p.door : world.floor(5.6f, -6.2f);
}
bool Game::withHer() const {
    if (!doorstep() || !foot.steady() || len(work.keeper - at()) > kNear)
        return false;
    const Job* j = work.giver(foot, me);
    return !j || !hers(*j) || done(me, *j); // anything new she says first, in her own words
}
Chat visit(const Career& me, bool work) {
    using S = Say;
    using V = Shot;
    Chat c{.id = "hers", .who = "Mama Wanjiru", .about = "", .look = 1, .all = {}, .parting = "", .sure = true};
    static const char* const hello[] = {
        "Is it making that noise again, or did you just come to see me?",
        "Careful, the floor is still wet where you're standing.",
        "I was about to make some tea, so you came at a good time.",
        "Your aunt used to walk in here just like that. She never said hello either.",
        "Don't lean on that one, the customer is coming for it in the morning.",
        "You look tired. Did you eat today?",
    };
    const auto told = me.said.find("hers");
    const size_t n = told == me.said.end() ? 0 : size_t(told->second);
    const Wear& w = me.mine().wear;
    c.parting = "Okay, bye! And close that door properly this time!";
    c.all.push_back({w.worst() > .45f && n % 2 == 0 ? "What did you hit? Actually no, don't tell me. I can see it."
                                                    : hello[n % std::size(hello)],
                     S::Hips,
                     V::Both,
                     {{"Can you look at my car?", -1, "hers-car", false},
                      {"Do you have any work for me?", work ? -1 : 1, work ? "hers-work" : "", false}},
                     0});
    if (me.said.contains("asked-doors"))
        c.all[0].replies.push_back({"I was just passing by.", 2, "", false});
    else
        c.all[0].replies.push_back({"Why are there car doors on your wall?", 3, "asked-doors", false});
    c.all.push_back(
        {"Not tonight. Ask around town, there's always somebody who needs a car.", S::Shrug, V::Them, {}, -1});
    c.all.push_back({"Then sit down for a minute. That seat came out of a matatu, it's very comfortable.",
                     S::Point,
                     V::Close,
                     {},
                     -1});
    c.all.push_back({"People bring me cars and they tell me it's finished, just sell it for parts. And then I fix it.",
                     S::Tell,
                     V::Close,
                     {},
                     0});
    c.all.push_back({"So every time one of them drives out of here, I keep the old door. That's how I remember them.",
                     S::Point,
                     V::Them,
                     {},
                     0});
    c.all.push_back({"Yours is the one next to the window. When you get another car, I'll put that one up too.",
                     S::Laugh,
                     V::Close,
                     {},
                     -1});
    return c;
}
