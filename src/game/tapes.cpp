#include "game/tapes.hpp"

#include <cstring>
namespace {
/// The places were found with tools/tape_check, which also proves that each can be walked to.
std::vector<Tape> list() {
    return {
        {"mwema", "Usiku Mwema", "Jiji", "Behind the shops, one street from the middle of town.", 52, -87, 12, {}},
        {"taa", "Taa za Mji", "Jiji", "Where the west side keeps its back doors.", -204, 150, 12, {}},
        {"ghorofa", "Ghorofa ya Tisa", "Jiji", "In the shadow of the Upper Hill towers.", 516, -474, 12, {}},
        {"gikomba", "Mitumba", "Gikomba", "Between the sheds, where the bales come in.", -654, 440, 12, {}},
        {"mabati", "Mabati", "Gikomba", "Tin walls on every side.", -435, 622, 10, {}},
        {"fundi", "Fundi wa Radio", "Gikomba", "The far corner, past the last workshop.", -699, 699, 12, {}},
        {"majani", "Majani Mabichi", "Majani Highlands", "Under the trees, inside the big loop.", 771, -3066, 22, {}},
        {"ukungu", "Ukungu", "Majani Highlands", "Up where the mist sits in the morning.", 1436, -3422, 25, {}},
        {"baridi", "Baridi Kali", "Majani Highlands", "On the way up, before the first tea.", 420, -2560, 25, {}},
        {"kona", "Kona Kali", "The Escarpment", "Inside a hairpin, where nobody ever stops.", -2510, -150, 14, {}},
        {"ukingo", "Ukingoni", "The Escarpment", "Near the edge, with the whole valley below.", -2090, 60, 18, {}},
        {"upepo", "Upepo", "The Escarpment", "High and windy, before the road falls away.", -1330, 20, 25, {}},
        {"vumbi", "Vumbi", "Jangwa", "Where the sand turns white, just north of the halt.", -4150, 1330, 30, {}},
        {"chumvi", "Chumvi", "Jangwa", "On the white ground, where the track bends.", -5000, 1850, 35, {}},
        {"lugga", "Lugga", "Jangwa", "Along the dry stream, in the north of the sand.", -4680, -630, 25, {}},
        {"moto", "Moto Chini", "Mlima Moto", "Not far inside the mountain gate.", -2699, -4098, 20, {}},
        {"majivu", "Majivu", "Mlima Moto", "Half way up, on black ground.", -3150, -4440, 16, {}},
        {"kilele", "Kilele", "Mlima Moto", "As high as a car can go, then a short walk.", -3650, -4500, 14, {}},
        {"pwani", "Pwani", "The Coast", "Close enough to hear the sea.", 4032, -191, 25, {}},
        {"mkongwe", "Mji Mkongwe", "The Coast", "In the old town, off the narrow streets.", 3757, 883, 9, {}},
        {"nazi", "Nazi Mbili", "The Coast", "North along the shore, among the palms.", 3888, -960, 22, {}},
        {"ngombe", "Ng'ombe", "Nyanda Plains", "Where the cattle cross.", 754, 3526, 30, {}},
        {"mvua", "Mvua ya Aprili", "Nyanda Plains", "By the track that floods.", 1470, 2480, 25, {}},
        {"safari", "Safari Ndefu", "Nyanda Plains", "Beside the long road south.", -240, 2150, 30, {}},
    };
}
} // namespace
Tapes::Tapes(const World& w) : all(list()) {
    for (Tape& t : all) {
        t.at = {t.x, w.height(t.x, t.z), t.z};
        t.turn = 6.28f * hash2(int(t.x), int(t.z));
    }
}
V3 Tapes::circle(const Tape& t) const {
    const float a = 6.28f * hash2(int(t.x) + 7, int(t.z)), r = kCircle * .8f * hash2(int(t.x), int(t.z) + 7);
    return t.at + V3{std::cos(a) * r, 0, std::sin(a) * r};
}
int Tapes::count(const char* region) const {
    int n = 0;
    for (const Tape& t : all)
        n += !region || !strcmp(t.region, region);
    return n;
}
int Tapes::found(const Career& me, const char* region) const {
    int n = 0;
    for (const Tape& t : all)
        if (!region || !strcmp(t.region, region)) {
            const auto k = me.tapes.find(t.id);
            n += k != me.tapes.end() && k->second == 2;
        }
    return n;
}
void Tapes::hint(V3 at, Career& me) {
    const Tape* best = nullptr;
    float far = 1e9f;
    for (const Tape& t : all)
        if (const float d = std::hypot(t.at.x - at.x, t.at.z - at.z); !me.tapes.contains(t.id) && d < far)
            far = d, best = &t;
    if (!best)
        return;
    me.tapes[best->id] = 1;
    told = best;
    toldAgo = 0;
    fresh = true;
}
void Tapes::step(V3 at, bool afoot, Career& me, float dt) {
    since += dt;
    toldAgo += dt;
    near = nullptr;
    float d = kRange;
    for (const Tape& t : all) {
        const float gap = std::hypot(t.at.x - at.x, t.at.z - at.z);
        if (gap >= d)
            continue;
        if (const auto k = me.tapes.find(t.id); k != me.tapes.end() && k->second == 2)
            continue;
        d = gap;
        near = &t;
    }
    signal = near ? 1 - d / kRange : 0;
    if (!near)
        return;
    int& known = me.tapes.try_emplace(near->id, 0).first->second;
    if (known == 0 && d < kHeard)
        known = 1, fresh = true;
    if (known == 0)
        me.tapes.erase(near->id);
    if (d > (afoot ? 1.5f : 2.9f) || std::fabs(at.y - near->at.y) > 3)
        return;
    me.tapes[near->id] = 2;
    got = near;
    since = 0;
    fresh = true;
    paid = kPay;
    me.rep += kRep;
    if (found(me, near->region) == count(near->region))
        paid += kSetPay, me.rep += kSetRep;
    if (found(me) == count())
        paid += kAllPay, me.rep += kAllRep;
    me.money += paid;
    near = nullptr;
    signal = 0;
}
