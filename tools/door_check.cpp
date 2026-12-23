// Getting in and out of a car, in the order a body does it: nothing is heard before it happens.
#include "game/game.hpp"

#include <cstdio>
namespace {
int failed = 0;
void check(bool ok, const char* what, double a = 0) {
    printf("%-72s %6.2f  %s\n", what, a, ok ? "ok" : "FAIL");
    failed += !ok;
}
struct Seen {
    float latch = -1, opens = -1, folds = -1, seat = -1, seated = -1, shut = -1, closed = -1, wide = 0;
    float hand = 9, stood = -1; // hand: metres from the shoulder to the handle as the lock lets go
};
Seen watch(Foot& foot, const Car& car, const Traffic& traffic, float seconds) {
    constexpr float dt = 1 / 100.f;
    Seen s;
    float was = foot.leaf;
    for (float t = 0; t < seconds; t += dt) {
        FootKeys k;
        const float swing = foot.swing;
        foot.folk.news.clear();
        foot.step(k, car, traffic, dt);
        for (const News& n : foot.folk.news) {
            if (n.what == News::Latch) {
                s.latch = t;
                s.hand = len(n.at - (foot.folk.me().pos + V3{0, 1.35f, 0}));
            }
            if (n.what == News::Seat)
                s.seat = t;
            if (n.what == News::Shut)
                s.shut = t;
        }
        if (was <= 0 && foot.leaf > 0)
            s.opens = t;
        if (was > 0 && foot.leaf <= 0)
            s.closed = t;
        s.wide = std::max(s.wide, foot.leaf);
        if (s.folds < 0 && foot.swing < swing)
            s.folds = t;
        if (s.seated < 0 && !foot.out())
            s.seated = t;
        if (s.stood < 0 && foot.steady())
            s.stood = t;
        was = foot.leaf;
    }
    return s;
}
} // namespace
int main() {
    static const World w;
    const Traffic traffic;
    for (Model m : {Model::Kifaru, Model::Nyuki}) {
        printf("%s\n", info(m).name);
        Car car;
        car.s = factory(m);
        car.place(w, w.roads[0].at(60).p, w.roads[0].at(60).dir);
        for (int i = 0; i < 400; ++i)
            car.step(w, {}, 1 / 400.f);
        Foot foot(w);
        check(foot.leave(car), "you can get out");
        Seen s = watch(foot, car, traffic, 3);
        check(s.latch >= 0 && s.latch <= s.opens && s.opens - s.latch < .03f,
              "the lock is heard as the door starts to move", s.opens);
        check(s.wide > .95f, "the door opens all the way", s.wide);
        check(s.stood > s.opens + .5f && s.stood < 1.4f, "you are on your feet after it is open, and soon", s.stood);
        check(s.shut > s.stood && s.shut == s.closed, "it is heard to shut when it shuts, behind you", s.shut);
        check(foot.enter(car), "and you can get in again");
        s = watch(foot, car, traffic, 5);
        check(s.latch > .1f && s.opens - s.latch < .03f, "a hand on the handle before anything is heard", s.latch);
        check(s.hand < 1.25f, "and near enough to hold it", s.hand);
        check(s.folds > s.opens + .2f, "the door is open before you fold in", s.folds - s.opens);
        check(s.seat > s.folds && s.seat <= s.seated, "the seat gives as you land in it", s.seat);
        check(s.shut > s.seated && s.shut == s.closed, "and only then the door falls shut", s.shut);
        check(s.shut < 3.0f, "all of it in a few seconds", s.shut);
    }
    printf("%d failed\n", failed);
    return failed != 0;
}
