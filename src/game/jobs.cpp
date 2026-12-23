#include "game/jobs.hpp"

#include <cstring>
const std::vector<Job>& jobs() {
    using T = Task;
    static const std::vector<Job> all = {
        {"spare-parts",
         "Spare Parts",
         "Mama Wanjiru",
         "garage",
         1,
         1,
         nullptr,
         "There's a gearbox waiting for me at Gikomba Depot. It's already paid for, I just need somebody to go and get "
         "it.",
         "Yes, this is the right one. Come by any time you want more work.",
         "the gearbox",
         0,
         false,
         4500,
         160,
         Arm::Fists,
         {{T::Fetch, "depot", "Pick up the gearbox at Gikomba Depot"},
          {T::Bring, "garage", "Bring it to Mama Wanjiru"}}},
        {"unpaid-bill",
         "The Unpaid Bill",
         "Otieno",
         "kahawa",
         2,
         1,
         "spare-parts",
         "Three guys sat here drinking coffee all night, and then they left with my till. Somebody just saw them at "
         "Reli Yard.",
         "You actually got it back! From today you don't pay for coffee here, okay? I'm serious.",
         "the till",
         0,
         false,
         7000,
         240,
         Arm::Fists,
         {{T::Beat, "reli", "Teach the three at Reli Yard about bills", 3, 0, 0, .15f},
          {T::Fetch, "reli", "Take the till"},
          {T::Bring, "kahawa", "Bring the till to Otieno"}}},
        {"cold-chain",
         "Cold Chain",
         "Dr. Achieng",
         "clinic",
         3,
         1,
         nullptr,
         "There's a cool box of vaccines on Upper Hill, and the ice is melting. The people at Kaskazini have been "
         "waiting since morning.",
         "It's still cold. I was honestly getting worried. Thank you, there are a lot of children waiting for this.",
         "the cool box",
         62,
         false,
         9000,
         260,
         Arm::Fists,
         {{T::Fetch, "upperhill", "Get the cool box on Upper Hill"},
          {T::Bring, "kaskazini", "Get it to Kaskazini before the ice melts"}}},
        {"eggs",
         "Thirty Dozen",
         "Mzee Kamau",
         "kaskazini",
         4,
         2,
         nullptr,
         "I have thirty dozen eggs for the tea pickers' breakfast. The road up there is really bad, so please, go "
         "slowly.",
         "Three hundred and fifty eight, three hundred and fifty nine... You know what, I'll trust you. Well done.",
         "the eggs",
         0,
         true,
         11000,
         300,
         Arm::Fists,
         {{T::Fetch, "kaskazini", "Take the eggs, gently"},
          {T::Bring, "factory", "Carry the eggs up to the tea factory in one piece"}}},
        {"wrong-keys",
         "Somebody Else's Keys",
         "Mama Wanjiru",
         "garage",
         1,
         2,
         "unpaid-bill",
         "Some guys at the depot took a customer's car keys, and I've heard one of them has a pistol. Can you get the "
         "keys back for me?",
         "Those are the ones, thank you. And that other thing you're carrying, please don't bring it into my garage.",
         "the keys",
         0,
         false,
         14000,
         380,
         Arm::Pistol,
         {{T::Beat, "depot", "Get past the crew at Gikomba Depot", 4, 1, 0, .3f},
          {T::Fetch, "depot", "Take the keys"},
          {T::Bring, "garage", "Bring the keys to Mama Wanjiru"}}},
        {"salt",
         "Salt and Silence",
         "Halima",
         "jangwa",
         5,
         3,
         "wrong-keys",
         "My brother worked at the salt works for a year, and they never paid him. They write everything down in a "
         "ledger, and I want it.",
         "It's all here. His name, the dates, and everything they owe him. I'm taking this to them tomorrow with the "
         "whole town.",
         "the ledger",
         0,
         false,
         22000,
         520,
         Arm::Pistol,
         {{T::Beat, "chumvi", "Clear the Chumvi Salt Works", 3, 3, 0, .45f},
          {T::Fetch, "chumvi", "Take the ledger"},
          {T::Bring, "jangwa", "Bring the ledger to Halima"}}},
        {"last-dhow",
         "The Last Dhow",
         "Captain Baraka",
         "harbour",
         6,
         3,
         nullptr,
         "I left my compass at Pwani Beach, and I only noticed when we were about to leave. The tide goes out soon and "
         "I can't sail without it.",
         "That's the one, my father gave it to me. If you ever want to see the coast from the water, come and find me.",
         "the compass",
         74,
         false,
         16000,
         420,
         Arm::Fists,
         {{T::Fetch, "beach", "Find the compass on Pwani Beach"},
          {T::Bring, "harbour", "Reach the dhow before the tide does"}}},
        {"the-toll",
         "The Toll",
         "Nyambura",
         "ford",
         7,
         4,
         "salt",
         "Some men stopped my cows at Nyanda Crossing and asked me to pay a toll. There has never been a toll on that "
         "road.",
         "All of them came home, I counted twice. This was my father's, and I'd like you to have it.",
         "the bell",
         0,
         false,
         30000,
         700,
         Arm::Shotgun,
         {{T::Beat, "plains", "Open the road at Nyanda Crossing", 3, 2, 1, .45f},
          {T::Fetch, "plains", "Take the bell of the lead cow"},
          {T::Bring, "ford", "Bring the bell to Nyambura"}}},
    };
    return all;
}
bool Work::open(const Job& j, const Career& me) const {
    if (me.level() < j.level)
        return false;
    if (!j.after)
        return true;
    const auto it = me.jobs.find(j.after);
    return it != me.jobs.end() && it->second > 0;
}
const Place* Work::place(const char* id) const {
    for (const Place& p : spots)
        if (!strcmp(p.id, id))
            return &p;
    return nullptr;
}
V3 Work::stands(const Job& j) const {
    const Place* p = place(j.from);
    return !p ? V3{} : !strcmp(j.from, "garage") ? keeper : p->door;
}
/// A free place to stand, a little way from somewhere. `n` tells one from the next.
V3 Work::clear(V3 near, float from, float to, int n) const {
    std::vector<Solid> solid;
    V3 best = near;
    float score = -1e9f;
    for (int i = 0; i < 40; ++i) {
        const float a = float(i * 7 + n * 11) * .61803f * 6.2831853f / 7 + float(n) * 1.3f,
                    r = mix(from, to, float((i * 5 + n * 3) % 9) / 8);
        const float x = near.x + std::cos(a) * r, z = near.z + std::sin(a) * r;
        const Ground g = w.ground(x, z);
        const V3 at{x, g.height, z};
        w.solids(at, 5, solid);
        float room = 3;
        for (const Solid& s : solid) {
            const V3 d = at - s.o;
            room = std::min(room, s.round ? std::hypot(d.x, d.z) - s.w
                                          : std::max(std::fabs(dot(d, s.x)) - s.w, std::fabs(dot(d, s.z)) - s.d));
        }
        const float k = std::min(room, 1.5f) * 4 - (g.water > .1f ? 9.f : 0.f) - (g.road ? 1.5f : 0.f) -
                        std::max(0.f, .9f - g.normal.y) * 30 - std::fabs(g.height - near.y) * .5f - float(i) * .02f;
        if (k > score) {
            score = k;
            best = at;
        }
    }
    return best;
}
const Job* Work::giver(const Foot& foot, const Career& me) const {
    if (now || !foot.steady())
        return nullptr;
    for (int again = 0; again < 2; ++again) // first anything new, then what was done before
        for (const Job& j : jobs()) {
            const auto it = me.jobs.find(j.id);
            const bool done = it != me.jobs.end() && it->second > 0;
            if (done == bool(again) && open(j, me) && len(stands(j) - foot.folk.me().pos) < 2.4f)
                return &j;
        }
    return nullptr;
}
void Work::take(Guide& guide, V3 at, V3 facing) {
    now = offer;
    offer = nullptr;
    end = End::None;
    step = 0;
    whole = 1;
    left = 0;
    loaded = set = false;
    if (const Place* p = goal())
        guide.to(at, facing, p->door, p->name);
}
void Work::drop(End why, Foot& foot, Guide& guide) {
    if (!now)
        return;
    last = now;
    end = why;
    since = 0;
    now = nullptr;
    loaded = set = false;
    foot.folk.me().carrying = false;
    foot.folk.clear();
    foot.target = -1;
    std::erase_if(foot.props, [](const Prop& p) { return p.kind == Prop::Crate; });
    guide.clear();
}
void Work::next(Foot& foot, Guide& guide, V3 at, V3 facing) {
    const char* here = now->tasks[step].place;
    ++step;
    set = false;
    const Place* p = goal();
    if (p && strcmp(here, p->id) != 0) {
        guide.to(at, facing, p->door, p->name);
        if (now->pace > 0 && loaded) // counted from here, along the road they will really take
            left = guide.route.length() / (now->pace / 3.6f) + 30;
        foot.folk.clear();
    }
}
/// Puts out what this step needs, once you are near enough to see it.
void Work::stage(Foot& foot) {
    const Task& t = now->tasks[step];
    const Place* p = goal();
    if (!p)
        return;
    set = true;
    // Work at the giver's own door is laid a few steps aside from them
    if (step == 0 || strcmp(now->tasks[step - 1].place, t.place) != 0)
        pile = clear(p->door, 3, 6, 1);
    if (t.what == Task::Beat) {
        foot.folk.clear();
        int n = 0;
        for (int k = 0; k < t.fists + t.pistols + t.shotguns; ++k, ++n) {
            const Arm arm = k < t.fists ? Arm::Fists : k < t.fists + t.pistols ? Arm::Pistol : Arm::Shotgun;
            const V3 at = clear(pile, arm == Arm::Fists ? 1.6f : 4.f, arm == Arm::Fists ? 5.f : 10.f, n + 2);
            const V3 d = at - pile;
            foot.folk.add(at, std::atan2(d.x, d.z) + float(n % 3 - 1) * .5f, arm, arm == Arm::Shotgun ? 150.f : 70.f,
                          t.skill, 20 + n);
        }
    } else if (t.what == Task::Fetch)
        foot.props.push_back({Prop::Crate, pile, float(step), 0, 0});
}
const char* Work::prompt(const Foot& foot, const Car& car, const Career& me) const {
    const Body& b = foot.folk.me();
    if (offer || !foot.steady() || !b.standing() || foot.folk.awake() > 0)
        return nullptr; // first things first
    if (now) {
        const Task& t = now->tasks[step];
        if (t.what == Task::Fetch && set && len(pile - b.pos) < 2)
            return "Pick up";
        if (const Place* p = goal(); p && t.what == Task::Bring && loaded && len(p->door - b.pos) < 2.6f)
            return "Hand over";
    } else if (giver(foot, me))
        return "Talk";
    return foot.gap(car) < 2.6f && car.speed() < 3 ? "Get in" : nullptr;
}
bool Work::use(Foot& foot, const Car& car, Career& me, Guide& guide) {
    const char* what = prompt(foot, car, me);
    if (!what)
        return false;
    Body& b = foot.folk.me();
    if (!strcmp(what, "Talk")) {
        offer = giver(foot, me);
        const V3 d = stands(*offer) - b.pos;
        b.face = std::atan2(-d.x, -d.z);
        b.wish = {};
        b.vel = {};
    } else if (!strcmp(what, "Pick up")) {
        std::erase_if(foot.props, [](const Prop& p) { return p.kind == Prop::Crate; });
        b.act = Act::Lift;
        b.t = 0;
        b.vel = {};
        b.carrying = loaded = true;
        next(foot, guide, b.pos, foot.facing());
    } else if (!strcmp(what, "Hand over")) {
        const Job& j = *now;
        const bool again = me.jobs[j.id] > 0;
        paid = long(double(again ? j.pay * 2 / 5 : j.pay) * double(j.fragile ? .4f + .6f * whole : 1.f));
        me.money += paid;
        me.rep += again ? j.rep / 3 : j.rep;
        ++me.jobs[j.id];
        if (j.gift != Arm::Fists && !again) {
            b.rounds[size_t(j.gift)] = info(j.gift).holds;
            b.spare[size_t(j.gift)] += info(j.gift).holds * 3;
        }
        b.act = Act::Lift;
        b.t = 0;
        drop(End::Done, foot, guide);
    } else
        foot.enter(car);
    return true;
}
void Work::run(Foot& foot, const Car& car, Career&, Guide& guide, float dt) {
    since += dt;
    Body& b = foot.folk.me();
    if (!now) {
        crash = car.crash;
        return;
    }
    const V3 at = foot.out() ? b.pos : car.pos;
    if (const Place* p = goal(); p && !set && len(p->door - at) < 140)
        stage(foot);
    const Task& t = now->tasks[step];
    if (t.what == Task::Beat && set && foot.folk.standing() == 0)
        next(foot, guide, at, foot.facing());
    if (!now)
        return;
    if (loaded && now->fragile && car.crash > crash + .08f && !foot.out()) {
        whole -= .30f * (car.crash - .08f);
        if (whole <= .25f) {
            drop(End::Broken, foot, guide);
            return;
        }
    }
    crash = car.crash;
    if (loaded && b.standing())
        b.carrying = foot.steady(); // on the seat beside you while you drive
    if (now->pace > 0 && loaded) {
        left -= dt;
        if (left <= 0)
            drop(End::Late, foot, guide);
    }
}
