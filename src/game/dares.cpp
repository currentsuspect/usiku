#include "game/dares.hpp"

#include "world/landmarks.hpp"
namespace {
/// Speeds measured with tools/dare_check: a car as it left the factory makes the first two stars of a line, the third
/// wants parts or a very long run at it.
std::vector<Dare> list() {
    using D = Dare;
    return {
        {D::Fast,
         "kaskazini",
         "Kaskazini Flat Out",
         "The north side avenue, end to end.",
         "Barabara ya Kaskazini",
         610,
         610,
         {150, 190, 230},
         {}},
        {D::Fast,
         "uhuru",
         "Uhuru, No Brakes",
         "Six lanes of patience, and you.",
         "Uhuru Avenue",
         430,
         430,
         {150, 190, 230},
         {}},
        {D::Fast,
         "harambee",
         "Harambee Express",
         "All together now, through every light.",
         "Harambee Avenue",
         410,
         410,
         {150, 190, 230},
         {}},
        {D::Fast,
         "ukingo",
         "Before the Edge",
         "The last straight before the land falls away.",
         "Rift Descent",
         900,
         900,
         {130, 155, 172},
         {}},
        {D::Fast,
         "vumbi",
         "Vumbi Mile",
         "Nothing out here to hit, almost.",
         "Jangwa Road",
         1800,
         1800,
         {160, 195, 230},
         {}},
        {D::Fast,
         "kusini",
         "Kusini Straight",
         "The long road south, before the cattle.",
         "Southern Highway",
         1000,
         1000,
         {160, 195, 230},
         {}},
        {D::Fast,
         "nyanda",
         "Grass Both Sides",
         "The plains have no speed limit. They have cows.",
         "Nyanda Road",
         2600,
         2600,
         {150, 190, 230},
         {}},
        {D::Fast,
         "pwani",
         "Smell of the Sea",
         "On the way down to the coast.",
         "Coast Highway",
         700,
         700,
         {160, 200, 235},
         {}},
        {D::Fast,
         "minazi",
         "Palm Run",
         "Two rows of palms and no excuse.",
         "Pwani Road",
         1300,
         1300,
         {150, 185, 225},
         {}},
        {D::Fast,
         "chai",
         "Late for Tea",
         "Uphill, with the cold air coming in.",
         "Northern Highway",
         1000,
         1000,
         {150, 180, 205},
         {}},
        {D::Fast,
         "mlima",
         "Foot of the Mountain",
         "Black ground, long view.",
         "Volcano Road",
         3000,
         3000,
         {150, 190, 230},
         {}},
        {D::Fast,
         "nyeupe",
         "White Ground",
         "Salt under the wheels. It holds until it does not.",
         "Chumvi Track",
         400,
         400,
         {140, 175, 210},
         {}},
        {D::Slide,
         "kona1",
         "First Hairpin",
         "Where the lorries hold their breath.",
         "Rift Descent",
         1073,
         1161,
         {130, 220, 320},
         {}},
        {D::Slide,
         "kona2",
         "The Long Fall",
         "It goes on for longer than you think.",
         "Rift Descent",
         1456,
         1563,
         {160, 260, 390},
         {}},
        {D::Slide,
         "kona3",
         "Bottom Gear Bend",
         "The last one, with the valley waiting.",
         "Rift Descent",
         1779,
         1877,
         {150, 240, 360},
         {}},
        {D::Slide, "majani1", "Tea Cup", "Tight, green, and round.", "Majani Loop", 1060, 1123, {90, 150, 230}, {}},
        {D::Slide, "majani2", "Second Cup", "The other way round.", "Majani Loop", 1228, 1291, {90, 150, 230}, {}},
        {D::Slide,
         "majani3",
         "Pickers' Corner",
         "They stop working to watch.",
         "Majani Loop",
         1415,
         1543,
         {200, 320, 470},
         {}},
        {D::Slide, "moto1", "Ash Bend", "Loose, black, and uphill.", "Mlima Climb", 687, 814, {200, 320, 460}, {}},
        {D::Slide,
         "moto2",
         "Last Bend Before the Sky",
         "There is only one more after this.",
         "Mlima Climb",
         862,
         988,
         {200, 320, 460},
         {}},
    };
}
struct SightInfo {
    const char *id, *name, *about;
};
constexpr SightInfo kSights[] = {
    // in the order of landmarks.hpp
    {"mnara", "The Tower", "You can see it from the escarpment. Now see it from below."},
    {"kiwanda", "The Tea Factory", "It hums all night, and smells of rain."},
    {"chumvini", "The Salt Works", "White hills somebody made with a shovel."},
    {"taa", "The Lighthouse", "Still lit, for whoever is late."},
    {"garimoshi", "The Old Engine", "It built the town, and then it stopped here."},
    {"lango", "The Mountain Gate", "After this it is all uphill."},
    {"ukingoni", "The Viewpoint", "The whole valley, for nothing."},
    {"boma", "The Boma", "Smoke, cattle, and good manners."},
    {"upepo", "The Windpump", "Water, one creak at a time."},
};
} // namespace
Dares::Dares(const World& world) : all(list()), w(world) {
    for (Dare& d : all) {
        d.way = w.roadNamed(d.road);
        if (d.way >= 0)
            d.at = w.roads[size_t(d.way)].at((d.from + d.to) / 2).p;
    }
    for (int tz = 0; tz < w.tilesAcross(); ++tz)
        for (int tx = 0; tx < w.tilesAcross(); ++tx)
            for (const Thing& t : w.things(tx, tz))
                if (t.kind == ThingKind::Landmark && t.seed < std::size(kSights)) {
                    const SightInfo& s = kSights[t.seed];
                    const Landmark& m = landmarks()[t.seed];
                    all.push_back(
                        {Dare::Sight, s.id, s.name, s.about, "", 0, 0, {1, 1, 1}, t.o, -1, std::hypot(m.w, m.d) + 32});
                }
}
int Dares::stars(const Dare& d, const Career& me) const {
    const auto had = me.dares.find(d.id);
    if (had == me.dares.end())
        return 0;
    if (d.kind == Dare::Sight)
        return had->second > 0;
    int n = 0;
    for (int need : d.need)
        n += had->second >= need;
    return n;
}
int Dares::stars(const Career& me) const {
    int n = 0;
    for (const Dare& d : all)
        n += stars(d, me);
    return n;
}
int Dares::most() const {
    int n = 0;
    for (const Dare& d : all)
        n += d.kind == Dare::Sight ? 1 : 3;
    return n;
}
void Dares::reset() {
    have = doing = false;
    ahead = nullptr;
    points = done = idle = 0;
    close = 0;
    closeFor = 0;
}
void Dares::judge(const Dare& d, int score, Career& me) {
    const int had = stars(d, me), before = stars(me);
    int& best = me.dares[d.id];
    last = {&d, score, had, had, before, score > best, 0, 0};
    best = std::max(best, score);
    last.now = stars(d, me);
    for (int s = had; s < last.now; ++s) {
        last.paid += d.kind == Dare::Sight ? kSightPay : kPay[size_t(s)];
        me.rep += d.kind == Dare::Sight ? kSightRep : kRep[size_t(s)];
    }
    last.total = stars(me);
    if (last.total == most() && before < last.total)
        last.paid += kAllPay;
    me.money += last.paid;
    fresh = fresh || last.best;
}
void Dares::seen(V3 at, Career& me) {
    for (const Dare& d : all)
        if (d.kind == Dare::Sight && std::hypot(at.x - d.at.x, at.z - d.at.z) < d.reach && !stars(d, me))
            judge(d, 1, me);
}
void Dares::step(const Car& car, bool driving, const std::vector<Mover>& others, float knock, Career& me, float dt) {
    last.since += dt;
    closeSince += dt;
    closeEnded += dt;
    if (!driving) {
        reset();
        return;
    }
    if (have && len(car.pos - was) > 8 + car.speed() * dt * 2) // picked up and put somewhere else
        reset();
    const V3 from = have ? was : car.pos;
    was = car.pos;
    have = true;
    pass(car, others, knock, me, dt);
    const Spot& here = car.here;
    const Dare* next = nullptr;
    float far = 320;
    bool in = false;
    for (const Dare& d : all) {
        if (d.kind == Dare::Sight || here.road != d.way)
            continue;
        const Road& r = w.roads[size_t(d.way)];
        const RoadPoint& p = r.at(d.from);
        if (d.kind == Dare::Fast && std::abs(here.i - d.from) < 10 && std::fabs(here.lateral) < r.half + 3) {
            const float a = dot(from - p.p, p.dir), b = dot(car.pos - p.p, p.dir);
            if ((a <= 0) != (b <= 0))
                judge(d, int(car.speed() * 3.6f + .5f), me);
        }
        const bool inside = d.kind == Dare::Slide && here.i >= d.from && here.i <= d.to;
        // Coming towards it, whichever way that is
        const float turn = dot(car.fwd(), r.at(here.i).dir) >= 0 ? 1.f : -1.f,
                    gap = inside ? 0 : World::kStep * float((turn > 0 ? d.from : d.to) - here.i) * turn;
        if (gap >= 0 && gap < far)
            far = gap, next = &d, in = inside;
    }
    if (doing && (!in || next != ahead)) { // out at the other end, or back out where you came in
        if (done > .6f * World::kStep * float(ahead->to - ahead->from) && points > .4f * float(ahead->need[0]))
            judge(*ahead, int(points), me);
        doing = false;
    }
    if (in && !doing)
        points = done = 0;
    doing = in;
    ahead = next;
    metres = far;
    if (!doing)
        return;
    const float b = std::fabs(car.drift()), go = car.speed() * dt;
    done += go;
    if (b > .22f && b < 1.9f && car.speed() > 8 && std::fabs(here.lateral) < w.roads[size_t(ahead->way)].half + 2 &&
        car.crash < .3f)
        points += go * (std::min(b, .9f) + .25f) * 2.4f;
}
/// Going past somebody with no room to spare. Touch anybody and the whole chain is gone.
void Dares::pass(const Car& car, const std::vector<Mover>& others, float knock, Career& me, float dt) {
    if (knock > .3f || car.crash > .3f) {
        close = 0;
        closeFor = 0;
        return;
    }
    const V3 f = car.fwd(), r = car.right();
    for (const Mover& m : others) {
        const V3 d = m.pos - car.pos;
        const float past = dot(car.vel - m.vel, f), ahead_ = dot(d, f), gap = std::fabs(dot(d, r)) - m.half - .95f;
        if (car.speed() < 19 || past < 9 || std::fabs(d.y) > 3 || gap > 1.15f || ahead_ > 0 || ahead_ + past * dt <= 0)
            continue;
        ++close;
        closeFor = 5;
        closeSince = 0;
    }
    if (!close || (closeFor -= dt) > 0)
        return;
    closePaid = worth(close);
    closeEnded = 0;
    me.money += closePaid;
    me.rep += 2L * close;
    close = 0;
}
