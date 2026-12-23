// Runs every event the way a player would meet it, with a computer driver in the player's seat, and checks that saves
// survive.
#include "game/race.hpp"
#include "world/weather.hpp"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <future>
namespace {
constexpr float dt = 1 / 400.f;
float hold = 1; // less in the rain
int failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        printf("  FAILED: %s\n", what.c_str());
        ++failures;
    }
}
struct Report {
    std::string line;
    std::vector<std::string> wrong;
};
Report run(const World& w, const Event& e) {
    Report out;
    auto need = [&](bool ok, const std::string& what) {
        if (!ok)
            out.wrong.push_back(std::string(e.id) + ": " + what);
    };
    Car me;
    me.s = built(Model::Kifaru, every(std::clamp(e.level * 5 / 8, 0, 5)));
    Race r(w, e, me);
    need(r.valid(), "there is no road between its places");
    if (!r.valid())
        return out;
    for (int i = 0; i + 12 < int(r.route.p.size()); ++i)
        if (dot(r.route.at(i).dir, r.route.at(i + 12).dir) < -.5f && std::fabs(r.route.at(i + 6).curve) < .05f) {
            need(false, "the route turns back on itself");
            break;
        }
    for (size_t k = 0; k < r.all.size(); ++k) {
        const Car& c = k ? r.rivals[k - 1]->car : me;
        need(w.ground(c.pos.x, c.pos.z).road, "someone starts off the road");
        need(dot(c.fwd(), r.route.at(kStartLine + 20).dir) > .93f,
             "someone on the grid does not face the way they will go");
        for (size_t j = 0; j < k; ++j)
            need(len(c.pos - (j ? r.rivals[j - 1]->car : me).pos) > 4.5f, "two cars start on top of each other");
    }
    int backs = 0;
    Hands h;
    Autopilot bot{.skill = 0, .push = .74f};
    float limit = 150 + pace(r.route, .4f, r.route.loop ? e.laps : 1), over = 0;
    for (float t = 0; t < limit && over < 25; t += dt) {
        Keys k;
        if (r.stage != Race::Stage::Grid)
            k = bot(r.route, me, dt);
        me.rainGrip = hold;
        for (auto& rival : r.rivals)
            rival->car.rainGrip = hold;
        me.step(w, h(k, me, dt), dt);
        r.step(w, me, dt);
        if (r.all[0].still > 8 && r.all[0].time <= 0) { // what a player does with R
            r.putBack(w, me, 0);
            h.reset();
            bot = Autopilot{.push = .74f};
            r.all[0].still = 0;
            ++backs;
        }
        if (r.stage == Race::Stage::Over)
            over += dt;
    }
    int home = 0;
    need(backs <= 2, "a tidy driver keeps getting stuck");
    for (size_t k = 1; k < r.all.size(); ++k)
        home += r.all[k].time > 0;
    char s[240];
    snprintf(s, sizeof s,
             "%-16s %5.1f km, target %5.0f, me %5.0f s (place %d, score %.0f, put back %d), %d of %zu rivals home, "
             "first %.0f s, "
             "prize %ld",
             e.id, double(r.route.length() / 1000 * float(r.route.loop ? e.laps : 1)), double(r.target),
             double(r.all[0].time), r.place(), double(r.score), backs, home, r.rivals.size(), double([&] {
                 float b = 0;
                 for (size_t k = 1; k < r.all.size(); ++k)
                     if (r.all[k].time > 0 && (b == 0 || r.all[k].time < b))
                         b = r.all[k].time;
                 return b;
             }()),
             r.prize());
    out.line = s;
    need(r.all[0].time > 0, "a tidy driver cannot finish it");
    need(home * 3 >= int(r.rivals.size()) * 2, "too many rivals never arrive");
    need(r.place() >= 1 && r.place() <= int(r.all.size()), "the finishing place makes no sense");
    return out;
}
void saves(const std::string& file) {
    Career a;
    a.money = 1000000;
    const long before = a.money, cost = a.price(Part::Tyres);
    expect(a.buy(Part::Tyres) && a.money == before - cost, "buying a part takes its price");
    a.rep = 5000;
    a.mine().hue = 1.25f;
    a.sky = 1234;
    a.finish("uhuru-loop", {2, 91.5f, 0});
    expect(!a.finish("uhuru-loop", {3, 99, 0}), "a worse finish is not a new best");
    expect(a.finish("uhuru-loop", {1, 95, 0}) && a.results["uhuru-loop"].place == 1 &&
               a.results["uhuru-loop"].time == 91.5f,
           "best place and best time are kept apart");
    Career b;
    expect(a.save(file) && b.load(file), "a save can be written and read");
    expect(b.money == a.money && b.rep == 5000 && b.mine().parts == a.mine().parts && b.mine().hue == a.mine().hue &&
               b.sky == a.sky && b.results["uhuru-loop"].place == 1,
           "a save gives everything back");
    FILE* f = fopen(file.c_str(), "w");
    fputs("half a sa", f);
    fclose(f);
    Career c;
    expect(!c.load(file) && c.money == Career{}.money, "a broken save is refused and changes nothing");
    remove(file.c_str());
    for (int p = 0; p < kParts; ++p) {
        Career d;
        d.money = 1000000000;
        float was = d.rating();
        long price = 0;
        while (d.price(Part(p))) {
            expect(d.price(Part(p)) > price, "each step costs more than the last");
            price = d.price(Part(p));
            d.buy(Part(p));
            expect(d.rating() > was, "each step makes the car better");
            was = d.rating();
        }
        expect(d.mine().parts[size_t(p)] == kTop && !d.buy(Part(p)), "a part stops at the top");
    }
}
} // namespace
int main(int argc, char** argv) {
    static World w;
    const char* only = argc > 1 ? argv[1] : nullptr;
    if (only && !strcmp(only, "--wet")) { // every race again on a soaked road
        Weather soaked;
        soaked.wet = 1;
        hold = soaked.grip();
        only = nullptr;
    }
    if (!only)
        saves(hold < 1 ? "race_check_save_wet.txt" : "race_check_save.txt");
    // Two at a time: this machine has two real cores
    const auto& all = events();
    std::atomic<size_t> next{0};
    std::vector<Report> done(all.size());
    auto worker = [&] {
        for (size_t k; (k = next++) < all.size();)
            if (!only || !strcmp(only, all[k].id))
                done[k] = run(w, all[k]);
    };
    auto other = std::async(std::launch::async, worker);
    worker();
    other.get();
    for (const Report& r : done) {
        if (!r.line.empty())
            puts(r.line.c_str());
        for (auto& s : r.wrong)
            expect(false, s);
    }
    puts(failures ? "PROBLEM: see above" : "every event can be raced");
    return failures != 0;
}
