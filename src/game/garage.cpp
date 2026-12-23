#include "game/garage.hpp"
const ModelInfo& info(Model m) {
    static const ModelInfo all[kModels] = {
        {"kifaru", "Kifaru", "the rhino", "Painted by half the city. It stops traffic standing still.", 2.4f},
        {"nyuki", "Nyuki", "the bee", "Your aunt's. The spare on the roof has never been used.", 1},
        {"chiriku", "Chiriku", "the finch", "Wanjiku's. One door is off her uncle's matatu.", 1.6f},
    };
    return all[size_t(m)];
}
CarSpec factory(Model m) {
    CarSpec s;
    if (m == Model::Kifaru)
        return s;
    if (m == Model::Chiriku) { // low and quick to turn, with a tail that likes to come round
        s.mass = 980, s.ix = 1050, s.iy = 1130, s.iz = 300;
        s.front = 1.20f, s.rear = 1.17f, s.track = .745f, s.radius = .300f, s.wheelI = .75f;
        s.kF = 24000, s.kR = 22500, s.cF = 2300, s.cR = 2200, s.barF = 7600, s.barR = 5200;
        s.muF = 1.36f, s.muR = 1.31f;
        s.torque = 205, s.engineI = .10f;
        s.brake = 3500, s.hand = 2200;
        s.wide = .86f, s.longHalf = 1.98f;
        s.door = {-.56f, .67f, 1.18f};
        return s;
    }
    // Short, light and tall, with a small engine that likes to be wrung out
    s.mass = 840, s.ix = 760, s.iy = 860, s.iz = 270;
    s.front = 1.00f, s.rear = 1.08f, s.track = .655f, s.radius = .275f, s.wheelI = .62f;
    s.kF = 17500, s.kR = 16000, s.cF = 1800, s.cR = 1700, s.barF = 5600, s.barR = 3300;
    s.rest = .517f;
    s.muF = 1.30f, s.muR = 1.27f, s.aid = 6600;
    s.torque = 142, s.engineI = .085f, s.redline = 7000;
    s.final = 4.5f;
    s.brake = 2950, s.hand = 1900, s.lsdPre = 35;
    s.drag = .68f, s.lift = .08f;
    s.wide = .78f, s.longHalf = 1.70f;
    s.door = {-.56f, .46f, 1.27f};
    return s;
}
CarSpec built(Model m, const Parts& parts) {
    auto k = [&](Part p) { return float(parts[size_t(p)]) / float(kTop); };
    CarSpec s = factory(m);
    s.torque *= 1 + .38f * k(Part::Engine) + .30f * k(Part::Turbo);
    s.redline += 500 * k(Part::Turbo);
    s.engineI *= 1 - .22f * k(Part::Engine);
    s.final *= 1 - .07f * k(Part::Turbo); // the extra revs and power go into top speed, not into spinning wheels
    s.lsd += .16f * k(Part::Gearbox);
    for (int g = 2; g < 7; ++g)
        s.gears[g] = mix(s.gears[g], s.gears[g] * (1 + .05f * float(g - 2)), k(Part::Gearbox));
    s.muF *= 1 + .20f * k(Part::Tyres);
    s.muR *= 1 + .22f * k(Part::Tyres);
    const float firm = k(Part::Suspension);
    s.kF *= 1 + .30f * firm;
    s.kR *= 1 + .30f * firm;
    s.cF *= 1 + .28f * firm;
    s.cR *= 1 + .28f * firm;
    s.barF *= 1 + .35f * firm;
    s.barR *= 1 + .35f * firm;
    s.brake *= 1 + .30f * k(Part::Brakes);
    const float light = 1 - .15f * k(Part::Weight);
    s.mass *= light;
    s.ix *= light;
    s.iy *= light;
    s.iz *= light;
    return s;
}
std::string words(const Line& l) {
    const std::string n = std::to_string(l.much);
    switch (l.what) {
    case Line::What::Given:
        return l.about;
    case Line::What::Crash:
        return "Hit " + l.about + " at " + n + ".";
    case Line::What::Won:
        return "Won " + l.about + ".";
    case Line::What::Lost:
        return "Lost " + l.about + ".";
    case Line::What::Escaped:
        return "Got away from the police in " + l.about + ".";
    case Line::What::Caught:
        return "Caught by the police in " + l.about + ". Paid " + n + ".";
    case Line::What::Mended:
        return l.about + " Paid " + n + ".";
    default:
        return "Delivered for " + l.about + ".";
    }
}
Owned aunts() {
    Owned c;
    c.write({Line::What::Given, 1, 0, "Left to you by your aunt. The key was in a sugar tin."});
    return c;
}
void Owned::write(Line l) {
    if (book.size() >= kPages)
        book.erase(book.begin());
    book.push_back(std::move(l));
}
std::vector<Repair> repairs(const Owned& car) {
    const Wear& w = car.wear;
    std::vector<Repair> all;
    using What = Repair::What;
    auto offer = [&](What what, const char* name, const char* why, float cost, bool night = false) {
        all.push_back(
            {what, name, why, std::max(100L, long(std::round(cost * info(car.model).dear / 100)) * 100), night});
    };
    if (std::fabs(w.bend) > .08f)
        offer(What::Straighten, "Straighten the front",
              w.bend < 0 ? "Stops it pulling to the left" : "Stops it pulling to the right",
              600 + 3400 * std::fabs(w.bend));
    if (w.engine > .12f)
        offer(What::Engine, "Engine",
              w.engine > .55f ? "It smokes, and has little left" : "Brings back what it has lost",
              800 + 5200 * w.engine);
    for (int e = 0; e < 2; ++e) {
        const float t = std::max(w.tyre[size_t(e * 2)], w.tyre[size_t(e * 2 + 1)]);
        if (t > .30f)
            offer(e ? What::Rear : What::Front, e ? "Two rear tyres" : "Two front tyres",
                  t > .75f ? "Bald, and worst in the rain" : "Worn, with some life in them", 2400);
    }
    if (w.brakes > .30f)
        offer(What::Pads, "Brake pads", "Stops sooner", 1500);
    if (w.worst() > .22f)
        offer(What::Beat, "Beat the dents out",
              std::max({w.dent[3], w.dent[4], w.dent[5], w.dent[6]}) > .45f
                  ? "Quick and cheap. The door comes off another car"
                  : "Quick and cheap. You will still see where",
              500 + 1800 * w.dents());
    if (w.dents() > .06f || w.rust > .20f || w.door[0] || w.door[1])
        offer(What::Paint, "Body and paint", "As new. It stays here until tomorrow",
              1500 + 5500 * w.dents() + 2500 * w.rust, true);
    return all;
}
void mend(Owned& car, Repair::What what) {
    Wear& w = car.wear;
    using What = Repair::What;
    switch (what) {
    case What::Straighten:
        w.bend = 0;
        break;
    case What::Engine:
        w.engine = 0;
        break;
    case What::Front:
        w.tyre[0] = w.tyre[1] = 0;
        break;
    case What::Rear:
        w.tyre[2] = w.tyre[3] = 0;
        break;
    case What::Pads:
        w.brakes = 0;
        break;
    case What::Beat:
        for (size_t s = 0; s < 2; ++s)
            if (std::max(w.dent[3 + s * 2], w.dent[4 + s * 2]) > .45f)
                w.door[s] = 1 + (w.door[s] + int(s) + int(car.book.size())) % 4;
        for (float& d : w.dent)
            d *= .2f;
        w.rust = std::max(w.rust, .15f); // bare metal where the hammer was
        break;
    case What::Paint:
        w.dent.fill(0);
        w.door.fill(0);
        w.rust = 0;
    }
}
