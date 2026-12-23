// The hill roads, driven wrong: everywhere along them, too fast and straight on where the road turns. Going wide has to
// cost you time and paint. It must not cost you the mountain.
#include "sim/car.hpp"

#include <cstdio>
#include <future>
constexpr float dt = 1 / 400.f;
World W;
struct Off {
    const char* road;
    int i;
    float drop, speed;
    bool steel; // there was a rail to stop it
};
int main(int argc, char**) {
    struct Case {
        size_t road;
        int i, way;
        float speed;
    };
    std::vector<Case> all;
    for (size_t k = 0; k < W.roads.size(); ++k) {
        const Road& r = W.roads[k];
        if (r.kind != RoadKind::Rural && r.kind != RoadKind::Highway)
            continue;
        const int n = int(r.p.size()), look = int(45 / World::kStep);
        for (int i = look; i < n - 2 * look; i += int(12 / World::kStep)) {
            if (r.town[size_t(i)] > .05f)
                continue;
            for (int way : {1, -1}) {
                const float turn =
                    std::acos(std::clamp(dot(norm(r.at(i).dir), norm(r.at(i + way * look).dir)), -1.f, 1.f));
                if (turn > .30f)
                    for (float speed : {27.f, 38.f})
                        all.push_back({k, i, way, speed});
            }
        }
    }
    auto run = [&](size_t part) {
        std::vector<Off> gone;
        for (size_t c = part; c < all.size(); c += 4) {
            const Road& r = W.roads[all[c].road];
            const RoadPoint& p = r.at(all[c].i);
            const V3 dir = p.dir * float(all[c].way);
            Car car;
            car.place(W, p.p, dir);
            const float speed = all[c].speed;
            car.vel = car.fwd() * speed;
            for (Wheel& w : car.w)
                w.spin = speed / car.s.radius;
            car.gear = 3;
            float drop = 0;
            for (float t = 0; t < 4; t += dt) { // eyes shut for the first half second, then a foot on the brake
                car.step(W, {.brake = t > .5f ? 1.f : 0.f, .gear = 3, .clutch = true}, dt);
                if (car.here.road >= 0)
                    drop = std::max(drop, W.at(car.here).p.y - car.pos.y);
            }
            if (drop > 3 || car.up().y < .5f) {
                bool steel = false;
                for (int q = 0; q < 40; ++q)
                    steel |= r.rail[size_t(std::clamp(all[c].i + all[c].way * q, 0, int(r.p.size()) - 1))] != 0;
                gone.push_back({r.name.c_str(), all[c].i, drop, all[c].speed, steel});
            }
        }
        return gone;
    };
    std::future<std::vector<Off>> parts[4];
    for (size_t k = 0; k < 4; ++k)
        parts[k] = std::async(std::launch::async, run, k);
    size_t lost = 0;
    for (auto& p : parts)
        for (const Off& o : p.get()) {
            ++lost;
            if (argc > 1)
                printf("      %s at %d: %.0f m down, from %.0f km/h%s\n", o.road, o.i, double(o.drop),
                       double(o.speed * 3.6f), o.steel ? ", through the rail" : "");
        }
    const float share = float(lost) / float(all.size());
    printf("%s  %zu of %zu mistakes in a bend end down the mountain (%.1f%%)\n", share < .01f ? "  ok" : "FAIL", lost,
           all.size(), double(share * 100));
    return share >= .01f;
}
