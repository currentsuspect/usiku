#include "game/places.hpp"
std::vector<Place> places(const World& world) {
    std::vector<Place> all = {
        {"garage", "Mama Wanjiru's Garage", "Your bed is upstairs. The car sleeps better than you do.", 10, 60},
        {"kahawa", "Kahawa Corner", "Coffee until four, news until five.", -130, -64},
        {"depot", "Gikomba Depot", "If it fell off a lorry, it landed here.", -590, 560},
        {"reli", "Reli Yard", "Old sidings, new business.", -60, 520},
        {"upperhill", "Upper Hill Tower", "Forty floors. The lift reaches thirty.", 390, -330},
        {"clinic", "Nuru Clinic", "Open all night. Bring your own chair.", 520, 250},
        {"kaskazini", "Kaskazini Fuel", "The last cold drink before the hills.", 90, -1270},
        {"factory", "Majani Tea Factory", "You smell it before the last bend.", 690, -3640},
        {"viewpoint", "Rift Viewpoint", "The whole valley, for nothing.", -2060, 118},
        {"jangwa", "Jangwa Halt", "Two houses, one tap, no questions.", -4240, 1500},
        {"chumvi", "Chumvi Salt Works", "Everything here is white, including the dogs.", -4950, 1560},
        {"volcano", "Mlima Moto Gate", "Rangers sleep here. The mountain does not.", -2560, -3800},
        {"plains", "Nyanda Crossing", "Where the cattle have right of way.", 700, 3400},
        {"ford", "Mto Ford", "Deep in April. Deeper than it looks in May.", 1450, 1850},
        {"harbour", "Dhow Harbour", "Boats leave when they are full.", 4030, 900},
        {"beach", "Pwani Beach", "The sea, and a man who sells coconuts.", 3950, -250},
    };
    for (Place& p : all) {
        p.road = world.nearest(p.x, p.z, 400);
        if (p.road.road < 0)
            continue;
        if (std::string(p.id) == "garage" && world.bay.on) { // at the mouth of the bay, just under the roof
            p.door = world.floor(-2.2f, 8.75f);
            p.face = std::atan2(-world.bay.z.x, -world.bay.z.z);
            p.road = world.nearest(p.door.x, p.door.z, 100);
            continue;
        }
        const Road& r = world.roads[size_t(p.road.road)];
        const RoadPoint& q = r.at(p.road.i);
        // The side of the road it was drawn on, on the pavement, clear of walls and posts
        const float side = dot(V3{p.x, 0, p.z} - q.p, q.right) < 0 ? -1.f : 1.f;
        std::vector<Solid> solid;
        float best = -1e9f;
        for (int along = -12; along <= 12; ++along)
            for (float sd : {side, -side})
                for (float out : {2.2f, 3.4f}) {
                    const RoadPoint& a = r.at(p.road.i + along);
                    const V3 at = a.p + a.right * (sd * (r.half + out));
                    world.solids(at, 6, solid);
                    float room = 4;
                    for (const Solid& o : solid) {
                        const V3 d = at - o.o;
                        const float gap = o.round
                                              ? std::hypot(d.x, d.z) - o.w
                                              : std::max(std::fabs(dot(d, o.x)) - o.w, std::fabs(dot(d, o.z)) - o.d);
                        room = std::min(room, gap);
                    }
                    if (world.ground(at.x, at.z).road)
                        room -= 9; // the mouth of another street
                    const float score =
                        std::min(room, 1.6f) * 4 - std::fabs(float(along)) * .1f - (sd == side ? 0.f : 1.f);
                    if (score > best) {
                        best = score;
                        p.door = {at.x, world.height(at.x, at.z), at.z};
                        p.face = std::atan2(sd * a.right.x, sd * a.right.z);
                    }
                }
    }
    return all;
}
