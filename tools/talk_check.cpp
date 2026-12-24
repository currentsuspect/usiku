// Every conversation can be read, answered and walked out of, whichever way it is taken; and a first night that is told
// again leaves your own life exactly as it was.
#include "game/game.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
int bad = 0;
void want(bool ok, const std::string& what) {
    if (!ok)
        ++bad, printf("FAILED  %s\n", what.c_str());
}
std::string read(const std::string& f) {
    std::ifstream in(f);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}
/// Takes every road through a chat, and says how many ends it has.
int walk(const Chat& c, size_t at, std::vector<int>& seen, int depth) {
    want(at < c.all.size(), c.id + ": it goes on somewhere that exists");
    want(depth < 40, c.id + ": it comes to an end");
    if (at >= c.all.size() || depth >= 40)
        return 0;
    ++seen[at];
    const Words& w = c.all[at];
    if (w.replies.empty()) {
        const int to = w.to < 0 ? -1 : int(at) + std::max(1, w.to);
        return to < 0 || size_t(to) == c.all.size() ? 1 : walk(c, size_t(to), seen, depth + 1);
    }
    int ends = 0;
    for (const Reply& r : w.replies)
        ends += r.to < 0 ? 1 : walk(c, size_t(r.to), seen, depth + 1);
    return ends;
}
void tidy(const Chat& c) {
    std::vector<int> seen(c.all.size());
    const int ends = walk(c, 0, seen, 0);
    want(ends > 0, c.id + ": it can be finished");
    for (size_t i = 0; i < seen.size(); ++i)
        want(seen[i] > 0, c.id + ": somebody can hear number " + std::to_string(i));
    for (const Words& w : c.all) {
        want(w.words.size() < 150, c.id + ": short enough to read: " + w.words);
        want(w.replies.size() != 1 && w.replies.size() < 4, c.id + ": a choice is a choice");
        for (const Reply& r : w.replies)
            want(r.words.size() < 48, c.id + ": an answer fits on its line");
        want(w.words.find("\xE2\x80\x94") == std::string::npos, c.id + ": no long dashes");
    }
    printf("%-14s %2zu things said, %d ways through it\n", c.id.c_str(), c.all.size(), ends);
}
int main() {
    tidy(keys());
    for (Tea t : {Tea::None, Tea::Hot, Tea::Cold})
        tidy(brought(t));
    for (const Job& j : jobs())
        tidy(asking(j));

    // Words come at the speed of speech, whole letters at a time
    const std::string s = "Déjà vu. Yes, again.";
    size_t last = 0;
    for (float t = 0; t < Talk::lasts(s) + 1; t += .01f) {
        const size_t n = Talk::heard(s, t);
        want(n >= last && (n == s.size() || (static_cast<unsigned char>(s[n]) & 0xC0) != 0x80), "no half letters");
        last = n;
    }
    want(last == s.size() && Talk::lasts(s) > .8f && Talk::lasts(s) < 3, "it is all said, in good time");

    static World w;
    auto run = [](Game& g, float seconds) {
        FootKeys none;
        for (int i = 0; i < int(seconds * 60); ++i)
            g.run({}, none, 1 / 60.f);
    };
    const std::string before = std::filesystem::temp_directory_path() / "usiku-talk-a.txt", after = before + "b";
    for (int way = 0; way < 4; ++way) { // 0: wait for everything, 1 and 2: other answers, 3: walk off at once
        Game g(w);
        g.me.money = 4321, g.me.rep = 900, g.me.tapes["mwema"] = 2, g.me.jobs["spare-parts"] = 3;
        g.me.said["old"] = 2, g.me.volume = 6;
        g.me.save(before);
        g.firstNight();
        const std::string tag = "way " + std::to_string(way) + ": ";
        want(g.me.money == 15000 && g.me.jobs.empty() && g.me.tapes.empty(), tag + "it starts with nothing done");
        want(g.held() && g.first.watching() && g.foot.out(), tag + "first there is something to see");
        const V3 stood = g.foot.folk.me().pos;
        want(len(stood - g.car.pos) < 14, tag + "the car is there");
        const float gap = len(stood - g.work.place("garage")->door);
        want(gap > .9f && gap < 1.4f, tag + "close enough to hand something over");
        FootKeys go;
        go.ahead = true;
        for (int i = 0; i < 60; ++i)
            g.run({.gas = true}, go, 1 / 60.f);
        want(len(g.foot.folk.me().pos - stood) < .05f, tag + "nobody walks out of the picture");
        want(!g.use(), tag + "and F does nothing to the world meanwhile");
        run(g, Night::kArrive);
        want(g.talk.on() && g.talk.chat.id == "keys", tag + "then she speaks");
        if (way == 3) {
            run(g, .5f);
            g.talk.key(Talk::Key::Leave);
        }
        for (int i = 0; i < 60 * 150 && g.talk.on(); ++i) {
            g.run({}, 1 / 60.f);
            if (g.talk.asks()) {
                want(g.talk.mine() == false, tag + "you are asked, not told");
                for (int n = 0; n < way; ++n)
                    g.talk.key(Talk::Key::Down);
                g.talk.key(Talk::Key::Go);
            }
        }
        want(!g.talk.on(), tag + "it is over in time");
        run(g, .1f);
        want(g.work.now && std::string(g.work.now->id) == "spare-parts" && g.guide.on(),
             tag + "and there is an errand");
        want(g.me.said.contains("keys") && !g.held(), tag + "it is remembered, and you are free");
        if (way < 3)
            want(g.me.said.size() > 1, tag + "what you answered is remembered");
        want(g.talk.left == (way == 3) && !g.talk.chat.parting.empty(), tag + "she calls after you if you left");
        const V3 stay = g.foot.folk.me().pos;
        g.foot.stand(g.tapes.all[0].at + V3{20, 0, 0}, 0); // a few steps from a tape
        run(g, .2f);
        want(!g.tapes.near, tag + "one thing at a time: no tape crackles during the errand");
        g.foot.stand(stay, 0);
        const V3 from = g.foot.folk.me().pos;
        go = {};
        go.back = true;
        for (int i = 0; i < 60; ++i)
            g.run({}, go, 1 / 60.f);
        want(len(g.foot.folk.me().pos - from) > .5f, tag + "your feet are yours again");
        g.work.drop(Work::End::Dropped, g.foot, g.guide);
        g.foot.stand(g.tapes.all[0].at + V3{20, 0, 0}, 0);
        run(g, .2f);
        want(!g.first.on() && g.tapes.near, tag + "after it the town is open");
        g.me.save(after); // a night like this one keeps its own memory too
        Career again;
        want(again.load(after) && again.said == g.me.said, tag + "what was said survives the save");
        g.me.money = 1;
        g.lasting().save(after);
        want(read(before) == read(after), tag + "your own life is saved as it was");
        g.me.volume = 3;
        want(g.lasting().volume == 3 && g.lasting().money == 4321, tag + "only the settings go with you");
        g.wake(5);
        want(!g.kept && g.me.money == 4321 && g.me.volume == 3 && g.me.jobs["spare-parts"] == 3,
             tag + "and you get it back");
        want(g.sky.held < 0 && !g.first.on(), tag + "with its own weather");
    }

    // The gearbox there and back, and what she has to say about it: as promised, too late, and with nothing promised
    for (Tea tea : {Tea::None, Tea::Hot, Tea::Cold}) {
        Game g(w);
        g.firstNight();
        run(g, Night::kArrive + .1f);
        for (int i = 0; i < 60 * 150 && g.talk.on(); ++i) {
            g.run({}, 1 / 60.f);
            if (g.talk.asks()) {
                if (tea != Tea::None && g.talk.now().replies[1].keeps == "before-tea")
                    g.talk.key(Talk::Key::Down);
                g.talk.key(Talk::Key::Go);
            }
        }
        run(g, .1f);
        const std::string tag = "tea " + std::to_string(int(tea)) + ": ";
        want((g.first.tea > 90) == (tea != Tea::None) && g.first.tea < 600, tag + "a cup stays hot a fair while");
        want(g.busy(), tag + "until it is done");
        g.car.place(w, g.startOf(events()[0]), {0, 0, -1}); // where a race begins, on any other night
        g.foot.folk.me().away = true, g.foot.door = Foot::Door::In;
        g.traffic.clear();
        run(g, .6f);
        want(!g.nearby() && !g.again() && !g.challenger(), tag + "there is nothing else to do in town");
        g.foot.stand(g.work.place("depot")->door, 0);
        run(g, .2f);
        g.foot.stand(g.work.crate() + V3{0, 0, 1}, 0);
        run(g, .2f);
        want(g.use() && g.work.loaded, tag + "the gearbox is picked up");
        run(g, 1.5f);
        if (tea == Tea::Cold)
            g.first.waited = g.first.tea + 1;
        const Place& p = *g.work.place("garage");
        g.foot.stand(p.door + V3{-std::sin(p.face), 0, -std::cos(p.face)} * 1.2f, p.face + 3.14159f);
        const long had = g.me.money;
        run(g, .2f);
        want(g.use() && !g.work.now, tag + "and handed over");
        run(g, .1f);
        want(g.talk.on() && g.talk.chat.id == "brought", tag + "she has something to say");
        const long got = g.me.money - had;
        want(got == (tea == Tea::Hot ? 5500 : tea == Tea::Cold ? 3500 : 4500), tag + "paid as agreed");
        run(g, 55);
        want(!g.talk.on() && g.first.beat == Night::Beat::Crackle && g.guide.on() && g.busy(),
             tag + "and then there is the radio to see to, and a way there");
        const Tape& t = g.tapes.all[0];
        want(std::hypot(g.guide.goal.x - t.at.x, g.guide.goal.z - t.at.z) < 60,
             tag + "which leads close enough to hear it");
        g.foot.stand(t.at + V3{25, 0, 0}, 0);
        run(g, .3f);
        want(g.tapes.near == &t && !g.first.watching(), tag + "the radio crackles there");
        g.foot.stand(t.at, 0);
        run(g, .3f);
        want(g.me.tapes["mwema"] == 2 && g.first.beat == Night::Beat::Deck && g.busy() && !g.guide.on(),
             tag + "it is found, and it wants a player");
        want(!g.load(), tag + "which you are not standing next to");
        g.foot.folk.me().away = true, g.foot.door = Foot::Door::In;
        g.car.place(w, w.roads[0].at(300).p, w.roads[0].at(300).dir);
        run(g, .3f);
        want(!g.foot.out() && g.load() && !g.load(), tag + "at the wheel it goes in, once");
        g.traffic.clear();
        run(g, 60);
        want(g.first.beat == Night::Beat::Tape && g.busy() && !g.guide.on() && !g.lead && !g.work.now && !g.talk.on(),
             tag + "then nobody wants anything from you");
        want(g.sky.rain < .05f && g.traffic.all.size() < 5, tag + "the rain is over and the roads are nearly empty");
        want(g.use() && g.foot.out(), tag + "you can stop somewhere and get out");
        run(g, 3);
        want(g.first.beat == Night::Beat::Tape, tag + "and it goes on");
        run(g, Night::kTape - 62);
        want(g.first.beat == Night::Beat::Home && g.busy() && g.guide.on() && !g.lead, tag + "when it is over, home");
        const Place& hers = *g.work.place("garage");
        want(std::hypot(g.guide.goal.x - hers.door.x, g.guide.goal.z - hers.door.z) < 1, tag + "which is the garage");
        run(g, 5);
        want(g.first.beat == Night::Beat::Home, tag + "stopping anywhere else is not home");
        const Bay& bay = w.bay;
        auto parks = [&] {
            g.foot.folk.me().away = true, g.foot.door = Foot::Door::In;
            g.car.place(w, bay.at(Game::kLane, 1.2f), bay.z);
            run(g, 1);
            want(!g.foot.out() && g.first.beat == Night::Beat::Home, tag + "nor is sitting in it");
            want(g.use(), tag + "you get out");
            run(g, 4);
        };
        parks();
        want(g.first.beat == Night::Beat::Still && !g.guide.on() && !g.first.stirs(), tag + "it is quiet");
        want(len(g.work.keeper - g.at()) > 100 && g.prompt(), tag + "and she has gone, but the car is there");
        g.foot.stand(bay.at(Game::kLane, 20), 0);
        run(g, Night::kStir * 2);
        want(!g.first.seized(), tag + "nothing happens where nobody sees it");
        g.foot.stand(tea == Tea::Hot ? bay.at(Game::kLane, 7.5f) : g.car.pos + g.car.right() * 1.9f, 0);
        run(g, Night::kStir + .2f);
        want(g.first.seized() && g.held() && !g.first.stirs(), tag + "then you look round");
        const V3 here = g.at();
        FootKeys off;
        off.ahead = off.run = true;
        for (int i = 0; i < int((Night::kDark + 3) * 60); ++i)
            g.run({}, off, 1 / 60.f), g.use(), want(g.first.pass(true), tag + "keys do nothing");
        want(g.first.stirs() && len(g.at() - here) < .3f && g.foot.out(), tag + "you see it whatever you press");
        want(dot(g.foot.facing(), norm(g.car.pos - g.at())) > .9f, tag + "and you are looking at it");
        run(g, Night::kLasts - 2.8f);
        want(g.first.beat == Night::Beat::Still && !g.first.stirs() && g.first.ended > 0, tag + "and then it is over");
        want(g.me.said.contains("heard-car"), tag + "which is remembered");
        run(g, Night::kAfter + .2f);
        want(g.first.beat == Night::Beat::Page && g.held() && g.busy(), tag + "there is something to read");
        const auto lines = page(g.me);
        want(lines.size() >= 5 && (lines[1].find("added") != std::string::npos) == (tea == Tea::Hot) &&
                 (lines[1].find("took off") != std::string::npos) == (tea == Tea::Cold),
             tag + "about this night and no other");
        run(g, 20);
        want(g.first.beat == Night::Beat::Page, tag + "for as long as it takes");
        want(g.first.pass(true), tag + "a key turns it");
        run(g, .1f);
        want(!g.first.on() && !g.busy() && !g.held() && g.traffic.density == 1, tag + "and the town is yours");
        want(g.lead && g.guide.on() && g.leadSince < 1, tag + "with somebody to go and see");
        g.guide.clear();
        const Place& home = *g.work.place("garage");
        g.foot.stand(home.door + V3{1, 0, 1}, 0);
        run(g, .3f);
        want(g.doorstep() == &home, tag + "and your own garage lets you in");
        g.foot.stand(g.work.place("depot")->door, 0);
        run(g, .3f);
        want(!g.doorstep(), tag + "which no other door does");
    }

    { // Somebody new: left half way it begins again, and once told it is their own life
        Game n(w);
        want(n.me.fresh(), "a new save is new");
        n.me.volume = 4;
        auto lived = [&] {
            n.firstNight();
            n.me.said["asked-where"] = 1, n.me.jobs["spare-parts"] = 1, n.me.tapes["mwema"] = 2, n.me.money = 19000;
        };
        lived();
        want(n.lasting().fresh() && n.lasting().volume == 4, "half a night is not saved, only the settings");
        n.home();
        want(n.me.fresh() && n.me.money == 15000, "and it begins again");
        lived();
        n.talk = {};
        n.first = {Night::Beat::Page, 5};
        n.first.pass(true);
        run(n, .2f);
        want(!n.kept && !n.busy() && n.lasting().money == 19000 && !n.lasting().fresh(), "at the end it is yours");
        const long rich = n.me.money;
        n.firstNight(true); // from the tape on, for somebody who has their own life by now
        run(n, .5f);
        const float far = len(n.tapes.all[0].at - n.at());
        want(n.first.beat == Night::Beat::Crackle && !n.held() && !n.foot.out() && n.guide.on(),
             "straight to the tape");
        want(far > 40 && far < 700, "a short drive from it");
        n.me.tapes["mwema"] = 2;
        run(n, .1f);
        want(n.first.beat == Night::Beat::Deck && n.lasting().money == rich, "found, and your own life is left alone");
        n.home();
        n.wake(3);
        want(n.me.money == 19000 && n.me.tapes["mwema"] == 2, "and stays so");
    }
    Game g(w); // work is asked for in the same way
    g.drive();
    const Job& j = jobs()[0];
    for (bool yes : {false, true}) {
        g.foot.stand(g.work.stands(j) + V3{1, 0, 0}, 0);
        run(g, .2f);
        want(g.use() && g.work.offer == &j, "somebody with work talks to you");
        run(g, .1f);
        want(g.talk.on(), "in words");
        for (int i = 0; i < 60 * 40 && g.talk.on(); ++i) {
            g.run({}, 1 / 60.f);
            if (g.talk.asks()) {
                if (!yes)
                    g.talk.key(Talk::Key::Down);
                g.talk.key(Talk::Key::Go);
            }
        }
        run(g, .1f);
        want((g.work.now == &j) == yes && !g.work.offer && !g.talk.on(), yes ? "yes is yes" : "no is no");
    }
    std::filesystem::remove(before);
    std::filesystem::remove(after);
    puts(bad ? "" : "ok");
    return bad != 0;
}
