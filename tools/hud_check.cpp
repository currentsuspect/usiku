// Whatever happens at once, nothing on the screen lies on top of anything else, and all of it fits. No window needed.
#include "app/hud.hpp"

#include <cstdio>
#include <set>
int main() {
    static World w;
    static Game g(w);
    unsigned dice = 7;
    auto roll = [&](int n) { return int((dice = dice * 1103515245u + 12345u) >> 16) % n; };
    int bad = 0, frames = 0, most = 0;
    std::set<std::string> met, told;
    Hud wall(3840, 2160, USIKU_ROOT "/assets", false); // the largest letters still have to fit on their sheet
    for (const Font* f : {&wall.t.mid, &wall.t.small})
        if (f->g.size() < 200)
            ++bad, puts("FAILED  letters are missing on a very large screen");
    const int sizes[][2] = {{1366, 768}, {1920, 1080}, {1024, 768}, {2560, 1080}, {1280, 1024}};
    for (auto& size : sizes) {
        Hud h(size[0], size[1], USIKU_ROOT "/assets", false);
        for (int n = 0; n < 1500; ++n) {
            if (n % 30 == 0) { // another evening, with everything happening in it
                g.home();
                g.me.rep = Career::repFor(1 + roll(9));
                g.me.money = roll(3) ? 1500 + roll(90000) : 12345678;
                const Event& e = events()[size_t(roll(int(events().size())))];
                if (roll(3) == 0 && g.enter(e)) {
                    g.race->countdown = float(roll(4));
                    if (roll(3)) {
                        g.race->stage = Race::Stage::Running, g.race->time = float(roll(200));
                        for (Progress& p : g.race->all)
                            p.done = float(roll(int(g.race->whole())));
                        g.race->all[0].lost = roll(2) ? 3.f : 0.f;
                    }
                } else {
                    g.drive();
                    if (roll(2)) {
                        g.police.state = roll(2) ? Police::State::Chase : Police::State::Search;
                        g.police.heat = 5 * float(roll(100)) / 100, g.police.caught = roll(2) ? .5f : 0,
                        g.police.hidden = 4;
                        g.police.pot = float(roll(5000));
                    }
                    const Job& j = jobs()[size_t(roll(int(jobs().size())))];
                    if (roll(2))
                        g.work.now = &j, g.work.step = 0, g.work.loaded = roll(2), g.work.left = float(roll(200)),
                        g.work.whole = .4f;
                    else
                        g.work.now = nullptr;
                    if (roll(2)) {
                        const Place& p = g.spots[size_t(roll(int(g.spots.size())))];
                        g.guide.to(g.car.pos, g.car.fwd(), p.door, p.name);
                    }
                    if (roll(2))
                        g.foot.stand(g.car.pos + g.car.right() * 3, 1);
                    if (roll(2))
                        g.foot.folk.me().arm = Arm::Pistol;
                }
                g.first.beat = Night::Beat::None;
                if (!g.race && !g.work.now && roll(3) == 0) // the first tape, before it goes in and just after
                    g.first.beat = roll(3) == 0 ? Night::Beat::Home
                                   : roll(2)    ? Night::Beat::Deck
                                                : Night::Beat::Tape,
                    g.first.age = float(roll(4));
                g.tapes.near = roll(2) ? &g.tapes.all[size_t(roll(int(g.tapes.all.size())))] : nullptr;
                g.tapes.signal = .6f;
                g.dares.ahead = roll(2) ? &g.dares.all[size_t(roll(20))] : nullptr;
                g.dares.metres = 120, g.dares.doing = g.dares.ahead && g.dares.ahead->kind == Dare::Slide && roll(2),
                g.dares.points = 80;
                g.dares.close = roll(2) * 4, g.dares.closeFor = 3;
            }
            if (roll(25) == 0) { // and news, sometimes several pieces in one breath
                g.finish = {.event = &events()[size_t(roll(int(events().size())))],
                            .place = 1 + roll(6),
                            .won = roll(2) == 0,
                            .home = roll(4) > 0,
                            .best = true,
                            .time = 83,
                            .money = 5000,
                            .rep = 300,
                            .since = 0};
                if (roll(2))
                    g.me.money += 700, g.me.rep += 900;
                if (roll(2))
                    g.tapes.got = &g.tapes.all[size_t(roll(int(g.tapes.all.size())))], g.tapes.since = 0;
                if (roll(2))
                    g.work.last = &jobs()[size_t(roll(int(jobs().size())))], g.work.since = 0,
                    g.work.end = Work::End(1 + roll(4));
                if (roll(2)) {
                    const int had = roll(3);
                    g.dares.last = {
                        &g.dares.all[size_t(roll(int(g.dares.all.size())))], 187, had, 3, 18, true, 2900, 0};
                }
                g.police.news = Police::News(roll(6));
            }
            if (n >= 1200 && n % 30 == 1) { // at the start of a race, or beside somebody who wants one
                g.home(), g.drive();
                g.me.rep = Career::repFor(1 + roll(9));
                if (roll(2)) {
                    g.car.place(w, g.startOf(events()[size_t(roll(int(events().size())))]), {0, 0, 1});
                    g.run({}, .3f);
                } else {
                    Rivalry& r = g.rivalry;
                    for (int i = 0; i < 900 && !r.them; ++i)
                        r.appear(w, g.car, g.me);
                    for (int i = 0; i < 200 && r.them && !g.challenger(); ++i) {
                        const Car& o = r.them->car;
                        g.car.place(w, o.pos - o.fwd() * 8 + o.right() * 3, o.fwd());
                        g.car.vel = o.vel;
                        g.run({}, .01f);
                    }
                    if (roll(2) && g.challenge())
                        r.left = .1f, g.run({}, .3f);
                    r.since = 9;
                }
            }
            for (float* s : {&g.finish.since, &g.tapes.since, &g.work.since, &g.dares.last.since})
                *s += .1f;
            h.onAir.age = roll(3) ? 1.f : 99.f, h.onAir.volume = roll(2) ? 7 : -1, h.onAir.level = .3f;
            h.onAir.station = roll(2) ? "Ndefu sana, a station whose name goes on and on" : "For You";
            h.onAir.title = roll(3) ? "Déjà Vu, the long version of something that was never short" : "";
            h.onAir.artist = "Beyoncé and everybody else", h.onAir.note = "Finding the station...";
            g.slideShown = 300, g.slideAge = roll(2) ? .1f : 3;
            h.begin(.1f);
            h.driving(g, {0, 0, -1}, g.at(), {0, 0, -1});
            if (g.foot.out())
                h.afoot(g, View({0, 2, 0}, {0, 0, -1}, {0, 1, 0}, 1, 1.7f, .1f, 900), float(n));
            if (g.mode == Game::Mode::Drive)
                h.working(g, float(n));
            ++frames;
            most = std::max(most, int(h.used.size()));
            for (size_t a = 0; a < h.used.size(); ++a) {
                const auto& p = h.used[a];
                met.insert(p.id);
                auto once = [&](const std::string& say) {
                    if (told.insert(say).second)
                        ++bad, printf("FAILED  %dx%d: %s\n", size[0], size[1], say.c_str());
                };
                if (p.x < -1 || p.y < -1 || p.x + p.w > h.X + 1 || p.y + p.h > h.Y + 1)
                    once(p.id + " runs off the screen");
                for (size_t b = a + 1; b < h.used.size(); ++b) {
                    const auto& q = h.used[b];
                    if (p.x + p.w > q.x + 1 && q.x + q.w > p.x + 1 && p.y + p.h > q.y + 1 && q.y + q.h > p.y + 1)
                        once(p.id + " lies on " + q.id);
                }
            }
        }
    }
    printf("%d pictures, up to %d boards in one, %zu kinds:", frames, most, met.size());
    for (auto& id : met)
        printf(" %s", id.c_str());
    puts(bad ? "\nsomething is in the way" : "\nok");
    return bad != 0 || met.size() < 27;
}
