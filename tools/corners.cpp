// Takes sharp corners the way people do: too early, too late, too fast, with a fifth of a second of reaction and keys
// that are only on or off. The share of attempts that get round is what "hard to drive" means in numbers.
#include "sim/autopilot.hpp"

#include <cstdio>
#include <cstring>
#include <deque>
#include <future>
constexpr float dt = 1 / 400.f;
World W;
enum class Way { Brake, Late, Hand };
const char* const kNames[] = {"brake and turn", "braking late", "handbrake"};
struct Corner {
    Route route;
    int apex = 0;
    float bend = 1; // which way it goes, + right
};
struct Try {
    bool made = false;
    const char* why = "";
    float time = 0, slowest = 1e9f, widest = 0, exit = 0;
};
/// One attempt. `early`: metres the driver is wrong about where to brake and turn, + too early.
Try attempt(const Corner& t, Way way, float speed, float early, bool trace) {
    Car c;
    Hands h;
    const int from = t.apex - 60;
    c.place(W, t.route.at(from).p - t.route.at(from).right * (t.bend * .35f * t.route.width(from)),
            t.route.at(from).dir);
    for (int i = 0; i < 200; ++i)
        c.step(W, {}, dt);
    c.vel = t.route.at(from).dir * speed;
    for (Wheel& w : c.w)
        w.spin = speed / c.s.radius;
    h.gear = c.gear = speed > 25 ? 3 : 2;
    const V3 out = t.route.at(t.apex + 14).dir;
    std::deque<Keys> late; // what the eyes saw a moment ago is what the fingers do now
    Keys k;
    float pulled = 0, look = 0;
    bool turning = false, through = false;
    int at = from;
    Try r;
    for (; r.time < 12; r.time += dt) {
        look -= dt;
        if (look <= 0) {
            look = .05f;
            float off = 0;
            at = t.route.nearest(c.pos, at, &off);
            const float to = float(t.apex - at) * World::kStep - early, v = c.speed();
            const V3 head = norm(V3{c.vel.x, 0, c.vel.z});
            const float left = std::acos(std::clamp(dot(head, out), -1.f, 1.f)); // still to turn
            Keys n;
            // people brake for what looks right, about 45 km/h for a street corner, a little more with the handbrake
            const float into = way == Way::Hand ? 15.5f : way == Way::Late ? 18.f : 12.5f;
            const float need = std::max(0.f, (v * v - into * into) / (2 * 8.f)) + v * .25f;
            if (to < 9 + v * .22f)
                turning = true;
            if (turning && left < .32f)
                through = true;
            if (!turning) {
                n.brake = to < need + 10 && v > into;
                n.gas = !n.brake && to > need + 14;
            } else if (!through) {
                // holds the key, but eases off when the nose already points inside the way out
                const RoadPoint& aim = t.route.at(at + int(4 + v * .3f));
                const float err = -cross(v > 4 ? norm(c.vel + c.fwd() * 2) : c.fwd(), norm(aim.p - c.pos)).y * t.bend;
                (t.bend > 0 ? n.right : n.left) = err > -.02f;
                if (way == Way::Hand && pulled < .40f) {
                    n.hand = true;
                    pulled += .05f;
                } else
                    n.gas = way == Way::Hand || left < 1.1f;
                n.brake = way != Way::Hand && v > (way == Way::Late ? 14.f : into + 2.5f); // still braking as it turns
                n.gas = n.gas && !n.brake;
            } else {
                const RoadPoint& aim = t.route.at(at + int(5 + v * .4f));
                const float err = -cross(v > 4 ? norm(c.vel + c.fwd() * 2) : c.fwd(), norm(aim.p - c.pos)).y;
                n.gas = std::fabs(c.drift()) < .9f;
                n.right = err > .06f;
                n.left = err < -.06f;
            }
            late.push_back(n);
            if (late.size() > 4) {
                k = late.front();
                late.pop_front();
            }
            const float over = std::fabs(off) - t.route.width(at);
            if (trace)
                printf("  %4.1fs to %5.1f %3.0f km/h drift %4.0f left %4.0f off %5.1f edge %4.1f g%d keys %s%s%s%s%s "
                       "crash %.1f\n",
                       r.time, to, v * 3.6f, c.drift() * 57.3f, left * 57.3f, off, over, c.gear, k.gas ? "G" : "-",
                       k.brake ? "B" : "-", k.left ? "L" : "-", k.right ? "R" : "-", k.hand ? "H" : "-", c.crash);
            r.slowest = std::min(r.slowest, v);
            r.widest = std::max(r.widest, std::fabs(c.drift()));
            if (c.crash > .3f)
                return r.why = "hit something", r;
            if (over > 3.5f)
                return r.why = "ran wide", r;
            if (std::fabs(c.drift()) > 2.f && v > 4)
                return r.why = "spun", r;
            if (at > t.apex + 28 && through) {
                r.exit = v;
                r.made = v > 7;
                r.why = r.made ? "" : "crawled";
                return r;
            }
        }
        c.step(W, h(k, c, dt), dt);
    }
    r.why = "never got there";
    return r;
}
/// Real corners: every pair of long streets that cross near the middle of town.
std::vector<Corner> findCorners() {
    std::vector<Corner> corners;
    for (const Junction& j : W.junctions) {
        if (std::hypot(j.p.x, j.p.z) > 900 || j.on.size() < 2 || corners.size() >= 8)
            continue;
        const auto [ra, ia] = j.on[0];
        const auto [rb, ib] = j.on[1];
        const Road &A = W.roads[size_t(ra)], &B = W.roads[size_t(rb)];
        if (ra == rb || !A.isStreet() || !B.isStreet() || ia < 75 || ib < 40 || ib + 40 >= int(B.p.size()))
            continue;
        if (std::fabs(dot(A.at(ia).dir, B.at(ib).dir)) > .35f)
            continue; // sharp ones only
        for (int way : {-1, 1}) {
            const Route r(W, W.path({ra, ia - 70, 0}, {rb, ib + way * 38, 0}), false);
            if (r.p.size() < 100)
                continue;
            int apex = 0;
            float most = 0;
            for (int i = 60; i < int(r.p.size()) - 28; ++i)
                if (std::fabs(r.at(i).curve) > most)
                    most = std::fabs(r.at(i).curve), apex = i;
            if (most > .02f && apex + 28 < int(r.p.size()))
                corners.push_back({r, apex, r.at(apex).curve > 0 ? 1.f : -1.f});
        }
    }
    return corners;
}
int main(int argc, char** argv) {
    const bool trace = argc > 1 && !strcmp(argv[1], "trace");
    const std::vector<Corner> corners = findCorners();
    printf("%zu street corners, tightest radius of the driving line %.0f m, half width %.1f m\n", corners.size(),
           corners.empty() ? 0 : 1 / std::fabs(corners[0].route.at(corners[0].apex).curve),
           corners.empty() ? 0 : corners[0].route.width(corners[0].apex - 20));
    if (corners.size() < 6)
        return puts("  FAILED: not enough corners to tell"), 1;
    bool ok = true;
    for (Way way : {Way::Brake, Way::Late, Way::Hand}) {
        if (argc > 1 && !trace && atoi(argv[1]) != int(way))
            continue;
        int all = 0, made = 0;
        for (float speed : {17.f, 22.f, 28.f}) {
            int m = 0, n = 0, wide = 0, hit = 0, spun = 0, other = 0;
            float exit = 0, slow = 0, time = 0, angle = 0;
            std::vector<std::future<std::vector<Try>>> work; // two at a time: this is a test, not a race
            for (size_t half : {0u, 1u})
                work.push_back(std::async(std::launch::async, [&, half] {
                    std::vector<Try> out;
                    for (size_t i = half; i < corners.size(); i += 2)
                        for (float early : {-6.f, -3.f, 0.f, 3.f, 6.f})
                            out.push_back(attempt(corners[i], way, speed, early, false));
                    return out;
                }));
            if (trace && speed == 22)
                attempt(corners[size_t(argc > 2 ? atoi(argv[2]) : 0)], way, speed, 0, true);
            for (auto& half : work)
                for (const Try& r : half.get()) {
                    ++n;
                    m += r.made;
                    wide += !strcmp(r.why, "ran wide");
                    hit += !strcmp(r.why, "hit something");
                    spun += !strcmp(r.why, "spun");
                    if (r.made)
                        exit += r.exit, slow += r.slowest, time += r.time, angle += r.widest;
                }
            other = n - m - wide - hit - spun;
            const float d = float(std::max(1, m));
            printf("%-15s from %3.0f km/h: %3d%% get round (%d wide, %d hit, %d spun, %d other), slowest %.0f, out at "
                   "%.0f "
                   "km/h, %.1f s, widest slide %.0f deg\n",
                   kNames[int(way)], speed * 3.6f, 100 * m / n, wide, hit, spun, other, slow / d * 3.6f,
                   exit / d * 3.6f, time / d, angle / d * 57.3f);
            all += n;
            made += m;
        }
        // Measured when the car was made easier: 95, 90 and 80. Before that the handbrake got round 8 times in 100.
        const int least[] = {90, 84, 74};
        if (made * 100 < all * least[int(way)]) {
            printf("  FAILED: %d of %d get round; at least %d in 100 should\n", made, all, least[int(way)]);
            ok = false;
        }
    }
    return !ok;
}
