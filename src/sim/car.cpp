#include "sim/car.hpp"
namespace {
const Ground kBench{.height = 500, .drag = .012f, .road = true, .surface = Surface::Tarmac};
// Grip against slip: rises to 1 at the peak, then lets go gently. The gentle part is what makes a slide holdable.
float gripCurve(float s, float slide) {
    return s < 1 ? s * (1.5f - 0.5f * s * s) : slide + (1 - slide) * std::exp(-(s - 1) * 0.55f);
}
float torqueCurve(float rpm) {
    return 0.42f + 0.58f * smooth(1000, 3600, rpm) - 0.30f * smooth(5400, 7600, rpm);
}
} // namespace
void Car::place(const World& world, V3 at, V3 dir) {
    q = Quat::yaw(std::atan2(-dir.x, -dir.z));
    vel = om = {};
    pos = {at.x, (s.bench ? kBench.height : world.height(at.x, at.z)) + .49f, at.z};
    near.clear();
    nearAt = {1e9f, 0, 0};
    crash = water = 0;
    for (auto& x : w)
        x = Wheel{};
    const Ground under = s.bench ? kBench : world.ground(at.x, at.z);
    for (auto& x : w)
        x.ground = under.grip, x.drag = under.drag;
    rpm = s.idle;
    boost = load = steer = shifting = limiter = clutchHold = scrape = rough = 0;
    gear = 1;
    here = world.nearest(pos.x, pos.z);
}
void Car::step(const World& world, const Controls& c, float dt) {
    const V3 U = up(), F = fwd(), R = right();
    V3 force{0, -9.81f * s.mass, 0}, torque{};
    const float v = speed();
    steer = c.steer + s.pull;
    // Gearbox: a change takes a moment, with the clutch open.
    if (c.gear != gear && shifting <= 0) {
        gear = c.gear;
        shifting = 0.13f;
    }
    shifting = std::max(0.f, shifting - dt);
    const float r = gear == 0 ? 0 : ratio(gear);
    // Engine
    float th = c.throttle;
    if (rpm > s.redline)
        limiter = 0.055f;
    limiter -= dt;
    if (limiter > 0)
        th = 0;
    if (shifting > 0)
        th *= 0.15f;
    boost += (th * smooth(1500, 3900, rpm) - boost) * dt * (th > boost ? 2.8f : 7.f);
    const float idleHelp = std::clamp((s.idle - rpm) / 250, 0.f, 1.f) * 0.5f;
    load = std::max(th, idleHelp);
    const float push = s.torque * torqueCurve(rpm) * load * (0.62f + 0.38f * boost),
                hold = (20 + 0.0125f * rpm) *
                       (1 - 0.8f * load); // shut the throttle and it pumps against nothing: it brakes
    float we = rpm * 0.104719755f;
    we = std::max(20.f, we + (push - hold) / s.engineI * dt);
    // Clutch: solved as one step so it can't ring. It slips to pull away and is shut otherwise.
    const float wd = r * (w[2].spin + w[3].spin) / 2, share = r * r / (2 * s.wheelI);
    float bite = shifting > 0 || c.clutch || gear == 0
                     ? 0
                     // pulling away in earnest, the left foot keeps the engine where its strength is until the road has
                     // caught up; drop the clutch any faster and it only bogs down
                     : smooth(mix(s.idle * 1.08f, s.redline * mix(.15f, .40f, wound), th * float(gear == 1)),
                              mix(2500.f, s.redline * mix(.38f, .66f, wound), th * float(gear == 1)),
                              std::max(rpm, std::fabs(wd) * 9.5493f));
    if (c.handbrake > 0.3f)
        bite = 0;
    // Wound up against the handbrake, or with the wheel hard over to spin it round: then the clutch is let go in anger
    wound = (c.handbrake > .3f && rpm > s.redline * .55f) || (v < 9 && std::fabs(c.steer) > .3f && th > .8f)
                ? 1.f
                : std::max(0.f, wound - dt / 2);
    if (shifting > 0 && gear != 0) { // blip or lift so the new gear drops in
        if (std::fabs(wd) > we + 15)
            load = std::max(load, .55f); // a blip is a stab of throttle, and sounds like one
        we = toward(we, std::max(s.idle * 0.1047f, std::fabs(wd)), 1500 * dt);
    }
    clutchHold = shifting > 0 ? 0 : std::min(1.f, clutchHold + dt / 0.12f); // then the clutch comes up, not bangs
    const float cap = s.torque * mix(1.62f, 2.1f, wound) * bite * clutchHold,
                Tc = std::clamp((we - wd) / (dt * (1 / s.engineI + share)), -cap, cap);
    we -= Tc / s.engineI * dt;
    rpm = we * 9.5493f;
    const float axle = Tc * r;
    const float lock = std::clamp((w[2].spin - w[3].spin) * s.wheelI / (2 * dt),
                                  -(s.lsdPre + s.lsd * std::fabs(axle) / 2), s.lsdPre + s.lsd * std::fabs(axle) / 2);
    // Springs first, both ends of each axle, so the anti-roll bars can compare them.
    V3 hard[4];
    Ground gr[4];
    float was[4];
    for (int i = 0; i < 4; ++i) {
        const bool f = i < 2;
        hard[i] = pos + q.rot({(i & 1) ? s.track : -s.track, s.hub, f ? -s.front : s.rear});
        gr[i] = s.bench ? kBench : world.ground(hard[i].x, hard[i].z);
        { // the bumps under this wheel, and which way they lean
            constexpr float e = .15f;
            const float x = hard[i].x, z = hard[i].z, b = bumps(x, z), k = gr[i].rough / e;
            gr[i].height += gr[i].rough * b;
            gr[i].normal = norm(gr[i].normal - V3{(bumps(x + e, z) - b) * k, 0, (bumps(x, z + e) - b) * k});
        }
        was[i] = w[i].comp;
        const float drop = (hard[i].y - gr[i].height) * gr[i].normal.y / std::max(0.35f, dot(U, gr[i].normal));
        w[i].comp = s.rest - (drop - s.radius);
        w[i].touching = w[i].comp > 0;
        if (!w[i].touching)
            w[i].comp = 0;
        w[i].road = gr[i].road;
        const bool hardRoad = gr[i].surface == Surface::Tarmac || gr[i].surface == Surface::Paving;
        // Rubber takes a few metres to fill with earth, and longer to throw it off again
        const float grip = gr[i].grip * (hardRoad ? rainGrip : 1), rate = grip < w[i].ground ? 1.5f + v / 4 : 1 + v / 9;
        w[i].ground += (grip - w[i].ground) * std::min(1.f, rate * dt);
        w[i].drag += (gr[i].drag - w[i].drag) * std::min(1.f, rate * dt);
        w[i].surface = gr[i].surface;
    }
    // Roll control: with one side in the air the car tips far more easily than it did on four wheels, and good tyres
    // would finish the job. So the ones still down are eased until it settles, and only then.
    float sure = 1;
    if ((w[0].touching || w[2].touching) != (w[1].touching || w[3].touching)) {
        const V3 n = w[0].touching || w[2].touching ? gr[0].normal : gr[1].normal;
        sure -= .45f * smooth(.03f, .15f, std::fabs(dot(R, n)));
    }
    for (int i = 0; i < 4; ++i) {
        Wheel& x = w[i];
        const bool f = i < 2;
        const V3 n = gr[i].normal;
        const float mu0 = (f ? s.muF : s.muR) * s.hold[i] * x.ground;
        float fx = 0;
        if (x.touching) {
            const float rate = (x.comp - was[i]) / dt, bar = (f ? s.barF : s.barR) * (x.comp - w[i ^ 1].comp),
                        over = std::max(0.f, x.comp - s.travel);
            x.load = std::max(0.f, (f ? s.kF : s.kR) * x.comp + std::clamp((f ? s.cF : s.cR) * rate, -4500.f, 9000.f) +
                                       bar + over * 160000);
            x.contact = hard[i] - U * (s.rest - x.comp + s.radius);
            const V3 arm = x.contact - pos, cv = vel + cross(om, arm);
            V3 d = f ? F * std::cos(steer) + R * std::sin(steer) : F;
            d = norm(d - n * dot(d, n));
            const V3 side = cross(d, n);
            const float vx = dot(cv, d), vy = dot(cv, side), av = std::fabs(vx), sx = 0.28f, sy = 0.38f;
            // The tyre is a spring that has to wind up: that lag is what weight feels like, and it lets the car stand
            // still.
            x.lagX = (x.lagX + (x.spin * s.radius - vx) * dt) / (1 + av / sx * dt);
            x.lagY = (x.lagY - vy * dt) / (1 + av / sy * dt);
            float a = x.lagX / sx / s.peakSlip, b = x.lagY / sy / s.peakAngle, m = std::hypot(a, b);
            if (m > 6) {
                x.lagX *= 6 / m;
                x.lagY *= 6 / m;
                a *= 6 / m;
                b *= 6 / m;
                m = 6;
            }
            const float mu = mu0 * (1 - 0.05f * (x.load / 3300 - 1)),
                        g = m > 1e-4f ? mu * x.load * gripCurve(m, x.road ? s.slideGrip : 0.92f) / m : 0;
            const float calm = 1 - smooth(1, 5, av);
            fx = g * a + calm * (x.spin * s.radius - vx) * 260;
            const float fy = g * b * sure - calm * vy * 420;
            x.slip = m;
            x.slipX = x.spin * s.radius - vx;
            x.slipY = vy;
            const V3 push3 = d * (fx - x.load * x.drag * std::clamp(vx, -1.f, 1.f)) + side * fy + n * x.load;
            force += push3;
            torque += cross(arm, push3);
        } else {
            x.load = 0;
            x.slip = x.lagX = x.lagY = 0;
            x.contact = hard[i] - U * (s.rest + s.radius);
        }
        float T = -fx * s.radius;
        if (!f)
            T += axle / 2 + ((i & 1) ? lock : -lock);
        x.spin += T / s.wheelI * dt;
        float stop = c.brake * s.brake * (f ? s.brakeFront : 1 - s.brakeFront) / 2 * (f ? 1.f : 0.9f) +
                     (f ? 0 : c.handbrake * s.hand / 2);
        if (c.brake > 0 && c.handbrake < 0.1f && x.touching && std::fabs(vel.x) + std::fabs(vel.z) > 4) {
            const float k = -x.lagX / 0.28f / s.peakSlip;
            if (k > 0.15f)
                stop *= 1 - 0.95f * (f ? smooth(0.85f, 1.35f, x.slip) : smooth(0.55f, 1.0f, x.slip));
        } // anti-lock
        x.spin = toward(x.spin, 0, stop / s.wheelI * dt);
        x.turn += x.spin * dt;
    }
    // Air, and the body itself if it ever lands on something.
    force += vel * (-s.drag * v);
    force += U * (-s.lift * v * v);
    torque += om * -220;
    for (int i = 0; i < 8; ++i) {
        const V3 a = q.rot({((i & 1) ? 1.f : -1.f) * (s.wide - .06f), (i & 2) ? 0.80f : -0.30f,
                            (i & 4) ? s.longHalf - .12f : .02f - s.longHalf}),
                 p = pos + a;
        if (world.height(p.x, p.z) - p.y <= 0)
            continue;
        const Ground g = s.bench ? kBench : world.ground(p.x, p.z);
        const float in = g.height - p.y;
        const V3 cv = vel + cross(om, a);
        const float up = std::max(0.f, in * 90000 - dot(cv, g.normal) * 5000);
        const V3 slide = cv - g.normal * dot(cv, g.normal);
        const V3 f = g.normal * up - norm(slide) * (up * 0.4f * std::min(1.f, len(slide)));
        force += f;
        torque += cross(a, f);
    }
    // The stability system works through the tyres: no grip under them, no help from it.
    float held = 0;
    for (const Wheel& x : w)
        held += x.touching ? .25f * std::min(1.f, x.ground) : 0;
    torque += U * (-std::clamp(c.aid, -s.aid, s.aid) * held);
    water = 0;
    for (const Ground& g : gr)
        water += g.water / 4;
    if (water > .05f)
        force += V3{vel.x, 0, vel.z} * (-water * (120 + 22 * v));
    float lively = 0;
    for (const Ground& g : gr)
        lively += .25f * clamp01((g.rough - .003f) / .023f);
    rough += (lively - rough) * std::min(1.f, dt * (1.2f + v / 12));
    scrape = std::max(0.f, scrape - dt * 9);
    rails(world, force, torque);
    vel += force * (dt / s.mass);
    V3 L = q.inv(torque), o = q.inv(om);
    L = L - cross(o, V3{s.ix * o.x, s.iy * o.y, s.iz * o.z});
    om += q.rot({L.x / s.ix * dt, L.y / s.iy * dt, L.z / s.iz * dt});
    pos += vel * dt;
    q.spin(om, dt);
    here = world.nearest(pos.x, pos.z, 40);
    crash = std::max(0.f, crash - dt * 5);
    ringing = std::max(0.f, ringing - dt * 4);
    walls(world);
}
/// The steel beside the road: it pushes back and grates, but never catches you from behind.
void Car::rails(const World& world, V3& force, V3& torque) {
    if (here.road < 0)
        return;
    const Road& road = world.roads[size_t(here.road)];
    if (road.isStreet() || road.kind == RoadKind::Track)
        return;
    const int n = int(road.p.size());
    for (int i = 0; i < 4; ++i) {
        const V3 a = q.rot({(i & 1) ? s.wide : -s.wide, 0.05f, (i & 2) ? s.longHalf - .07f : .07f - s.longHalf}),
                 p = pos + a;
        int k = here.i;
        float best = 1e9f;
        for (int e = -3; e <= 3; ++e) {
            const V3 o = road.at(here.i + e).p;
            const float d = (o.x - p.x) * (o.x - p.x) + (o.z - p.z) * (o.z - p.z);
            if (d < best)
                best = d, k = here.i + e;
        }
        const RoadPoint& r = road.at(k);
        const V3 right3 = norm(V3{r.right.x, 0, r.right.z});
        const float lat = dot(p - r.p, right3), sd = lat < 0 ? -1.f : 1.f,
                    in = std::fabs(lat) - (road.railGap() - 0.10f);
        const int side = road.rail[size_t(road.loop ? ((k % n) + n) % n : std::clamp(k, 0, n - 1))];
        if (!(side & (lat < 0 ? 1 : 2)) || in <= 0 || in > 2.5f)
            continue;
        const V3 nn = right3 * -sd, cv = vel + cross(om, a);
        const float vn = dot(cv, nn);
        // It gives a little, then it folds and holds: folding only ever slows a car, and never throws it back
        const float folds = std::max(0.f, -vn) * 120000 * std::clamp(in - .1f, 0.f, .6f),
                    push = std::max(0.f, in * 110000 - vn * 9000) + folds;
        V3 along = cv - nn * vn;
        along.y = 0;
        if (vn < -1.2f)
            struck(-vn, Stuff::Steel, p);
        const V3 f = nn * push - norm(along) * (push * 0.16f * std::min(1.f, len(along)));
        force += f;
        torque += cross(V3{a.x, a.y * 0.3f, a.z}, f);
        if (push > 400 && len(along) > 2) {
            scrape = std::min(1.f, 0.35f + push / 30000);
            scrapeAt = p;
        }
    }
}
void Car::struck(float speed, Stuff on, V3 at) {
    const float hard = std::min(1.f, speed / 14);
    if (hard < ringing + .05f)
        return;
    ringing = hard;
    blow = {hard, speed, on, at, blow.count + 1};
}
/// One knock at a point on the body: stops it going further in, and spins the car by how far off centre it was.
void Car::knock(V3 arm, V3 n, float depth, float bounce, Stuff on) {
    pos += n * depth;
    // Head on, the weight goes on over the bumper: the nose goes down and the tail comes up. From the side it would
    // only roll the car over, so there it counts for less.
    arm.y *= mix(.25f, .45f, std::fabs(dot(n, fwd())));
    const V3 cv = vel + cross(om, arm);
    const float vn = dot(cv, n);
    if (vn >= 0)
        return;
    bounce /= 1 - vn / 5; // a tap springs back; at speed the metal folds, and folded metal gives nothing back
    const V3 turn = cross(arm, n);
    const V3 local = q.inv(turn);
    const float give = 1 / s.mass + local.x * local.x / s.ix + local.y * local.y / s.iy + local.z * local.z / s.iz;
    const float j = -(1 + bounce) * vn / give;
    V3 along = cv - n * vn;
    along.y = 0;
    const V3 impulse = n * j - norm(along) * std::min(j * .35f, len(along) * s.mass * .3f);
    vel += impulse * (1 / s.mass);
    const V3 L = q.inv(cross(arm, impulse));
    om += q.rot({L.x / s.ix, L.y / s.iy, L.z / s.iz});
    if (-vn > 1.2f) {
        crash = std::max(crash, std::min(1.f, -vn / 14));
        crashAt = pos + arm;
        struck(-vn, on, crashAt);
    } else if (len(along) > 2) {
        scrape = std::max(scrape, .5f);
        scrapeAt = pos + arm;
    }
}
/// Buildings, trees and posts.
void Car::walls(const World& world) {
    if (std::hypot(pos.x - nearAt.x, pos.z - nearAt.z) > 3) {
        world.solids(pos, 8, near);
        nearAt = pos;
    }
    const V3 F = norm(V3{fwd().x, 0, fwd().z}), R{-F.z, 0, F.x};
    const float wide = s.wide, longSide = s.longHalf;
    const V3 low{0, -.22f, 0}; // bumpers are lower than the weight: the nose goes down and the tail comes up
    for (const Solid& o : near) {
        if (pos.y > o.top + .3f)
            continue;
        const V3 to{o.o.x - pos.x, 0, o.o.z - pos.z};
        if (o.round) { // nearest point of the car's outline to the post
            const float x = dot(to, R), z = dot(to, F);
            const float cx = std::clamp(x, -wide, wide), cz = std::clamp(z, -longSide, longSide);
            V3 n = R * (cx - x) + F * (cz - z);
            float d = len(n);
            if (d >= o.w)
                continue;
            if (d < 1e-3f)
                n = norm(to) * -1.f, d = 1;
            knock(R * cx + F * cz + low, n * (1 / d), std::min(.2f, o.w - d), .12f, o.stuff);
            continue;
        }
        const V3 spots[] = {F * longSide + R * wide,
                            F * longSide - R * wide,
                            F * -longSide + R * wide,
                            F * -longSide - R * wide,
                            F * longSide,
                            F * -longSide,
                            R * wide,
                            R * -wide};
        for (const V3& a : spots) { // points of the car inside the building
            const V3 p = a - to;
            const float x = dot(p, o.x), z = dot(p, o.z), dx = o.w - std::fabs(x), dz = o.d - std::fabs(z);
            if (dx <= 0 || dz <= 0)
                continue;
            const V3 n = dx < dz ? o.x * (x < 0 ? -1.f : 1.f) : o.z * (z < 0 ? -1.f : 1.f);
            knock(a + low, n, std::min(.25f, std::min(dx, dz)), .1f, o.stuff);
        }
        for (float sx : {-1.f, 1.f})
            for (float sz : {-1.f, 1.f}) { // corners of the building inside the car
                const V3 c = to + o.x * (o.w * sx) + o.z * (o.d * sz);
                const float x = dot(c, R), z = dot(c, F), dx = wide - std::fabs(x), dz = longSide - std::fabs(z);
                if (dx <= 0 || dz <= 0)
                    continue;
                const V3 n = dx < dz ? R * (x < 0 ? 1.f : -1.f) : F * (z < 0 ? 1.f : -1.f);
                knock(c + low, n, std::min(.25f, std::min(dx, dz)), .1f, o.stuff);
            }
    }
}
/// Two cars meeting, as two boxes seen from above. Works for any pair with real physics.
void collide(Car& a, Car& b) {
    const V3 gap = b.pos - a.pos;
    if (std::fabs(gap.x) + std::fabs(gap.z) > 7 || std::fabs(gap.y) > 1.6f)
        return;
    auto flat = [](V3 v) { return norm(V3{v.x, 0, v.z}); };
    for (int turn = 0; turn < 2; ++turn) {
        Car &p = turn ? b : a, &o = turn ? a : b; // corners of p inside o
        const V3 pf = flat(p.fwd()), pr{-pf.z, 0, pf.x}, of = flat(o.fwd()), oR{-of.z, 0, of.x};
        for (float sx : {-1.f, 1.f})
            for (float sz : {-1.f, 0.f, 1.f}) {
                const V3 arm = pr * (p.s.wide * sx) + pf * (p.s.longHalf * sz), at = p.pos + arm - o.pos;
                const float x = dot(at, oR), z = dot(at, of), dx = o.s.wide - std::fabs(x),
                            dz = o.s.longHalf - std::fabs(z);
                if (dx <= 0 || dz <= 0)
                    continue;
                const V3 n = dx < dz ? oR * (x < 0 ? -1.f : 1.f) : of * (z < 0 ? -1.f : 1.f);
                const V3 rel = p.vel + cross(p.om, arm) - o.vel - cross(o.om, at);
                const float vn = dot(rel, n), depth = std::min(.12f, std::min(dx, dz));
                p.pos += n * (depth * .5f);
                o.pos += n * (depth * -.5f);
                if (vn >= 0)
                    continue;
                const float ta = cross(arm, n).y, tb = cross(at, n).y;
                const float j = -1.15f * vn / (1 / p.s.mass + 1 / o.s.mass + ta * ta / p.s.iy + tb * tb / o.s.iy);
                p.vel += n * (j / p.s.mass);
                o.vel += n * (-j / o.s.mass);
                p.om.y += ta * j / p.s.iy;
                o.om.y -= tb * j / o.s.iy;
                const float hard = std::min(1.f, -vn / 11);
                if (hard > .04f)
                    p.struck(-vn, Stuff::Panel, p.pos + arm), o.struck(-vn, Stuff::Panel, p.pos + arm);
                for (Car* c : {&p, &o})
                    if (hard > c->crash) {
                        c->crash = hard;
                        c->crashAt = p.pos + arm;
                    }
            }
    }
}
static constexpr float kDamp = 0.20f;
// How long a key is leant on before the wheel goes past the tyres, how far past, how much help is left then
static constexpr float kOver0 = .45f, kOver1 = 1.5f, kFront = 1.7f, kLost = .8f, kTap = .20f;
Controls Hands::operator()(const Keys& k, const Car& c, float dt) {
    Controls o;
    const float v = c.speed(), fwd = c.ahead(), beta = c.drift();
    // Feet: a tapped key is a quick press, not a switch.
    const bool rev = gear < 0;
    const bool go = rev ? k.brake : k.gas, stop = rev ? k.gas : k.brake;
    // Half of the pedal comes at once and the rest is leant on, so tapping it holds a pace. After rolling along for a
    // while nobody is in a hurry: then the foot takes its time, and the box stays in the high gear it went to.
    lazy = k.brake || k.hand || v > 19 || fwd < 1
               ? 0
               : std::clamp(lazy + dt * (k.gas ? (gas > .98f ? -3.f : 0.f) : 1.f), 0.f, 1.6f);
    const bool easy = lazy > .8f;
    gas = toward(gas, go ? 1.f : 0.f, dt * (!go ? 9.f : gas < .5f || k.hand ? 5.5f : easy ? 1.1f : 5.5f));
    // The pads bite at once, then the foot leans in; let go, and the nose comes back up instead of snapping
    brk = toward(brk, stop ? 1.f : 0.f, dt * (stop ? (brk < .55f ? 8.f : 3.2f) : 6.f));
    hand = toward(hand, k.hand ? 1.f : 0.f, dt * 10);
    // Hands: the key asks for a tyre slip angle, not a wheel angle. With no key the wheels follow the way the car is
    // really going, as a wheel does through your fingers, so a slide is caught by letting go and steered by leaning on
    // it.
    // Arms have weight: they start slowly and then gather way, and the faster the road comes the slower and the less
    // they turn. Catching a slide is the exception, there they are as quick as they can be.
    const float want = float(k.right) - float(k.left), loose = std::max(hand, smooth(.14f, .32f, std::fabs(beta))),
                calm = smooth(14.f, 55, v) * (1 - loose), quick = mix(3.9f, 2.2f, calm);
    if (want * wheel < 0 || want == 0) { // letting go: the wheel runs back by itself
        wheel = toward(wheel, want, dt * quick * mix(2.6f, 1.6f, calm));
        arms = 0;
    } else {
        arms = toward(std::max(arms, quick * mix(.56f, kTap, smooth(17.f, 24.f, v))), quick,
                      dt * quick * mix(5.f, 3.f, smooth(17.f, 24.f, v)));
        wheel = toward(wheel, want, dt * arms);
    }
    // Keep leaning on the key and they keep winding the wheel on, past what the tyres can hold. In town that is how a
    // corner is taken; on a fast road it is how a car is lost, and nothing here will stop you.
    held = want != 0 && want * wheel > 0 ? std::min(2.f, held + dt) : std::max(0.f, held - dt * 5);
    const float over = smooth(kOver0, kOver1, held) * smooth(17, 32, v) * (1 - smooth(.6f, 1.f, std::fabs(beta)));
    // On top of that they chase the turn rate the corner needs, which damps the car: it settles instead of fishtailing.
    const float path = v < 2.5f ? 0 : std::atan2(dot(c.vel, c.right()), std::max(1.f, std::fabs(fwd))),
                turning = -dot(c.om, c.up());
    // What the keys may ask of the road, metres a second each second: a street corner takes all the tyres have, but
    // nobody throws a car at 200 km/h into one
    const float bend = mix(mix(13.f, 6.8f, calm), 17.f, over), corner = bend / std::max(v, 7.5f), slow = 0.60f,
                fast = c.s.peakAngle * mix(mix(1.f, .42f, calm), kFront, over),
                lean = mix(slow, fast, smooth(3, 16, v)), help = fwd > 0 ? smooth(4, 10, v) : 0;
    o.steer = std::clamp(path * help * 0.96f + wheel * lean + help * kDamp * (wheel * corner - turning), -0.80f, 0.80f);
    steer = toward(steer, o.steer, dt * 7.5f);
    o.steer = steer; // arms are only so fast
    // The aid turns the nose towards what the keys ask. Leaning into a corner it brings the car round, more so on the
    // handbrake; leaning the other way, or letting go, it calls the slide off. How far out the tail may hang is
    // limited.
    if (fwd > 2) {
        const float out = -beta * (wheel < 0 ? -1.f : 1.f); // + when the nose already points further into the turn
        const float room = 1 - smooth(.50f, .85f, out), swing = hand > .3f ? 1.6f : corner * (gas > .5f ? 1.25f : 1.1f);
        const float settle = std::clamp(beta, -.9f, .9f) * (std::fabs(want) < .5f ? 2.6f
                                                            : want * beta > 0     ? 3.4f
                                                                                  : 0.f);
        // It helps a car that is nearly right. One thrown about at speed has too much weight on the move for that, and
        // one going round and round on the spot is meant to
        const float lost = std::max(over, smooth(.10f, .30f, std::fabs(beta)) * smooth(20, 42, v)),
                    donut = smooth(11, 7, v) * gas * float(want * wheel > 0);
        const float ask = wheel * swing * room + settle * (1 - kLost * lost);
        // It takes hold over a quarter of a second: first the car leans, then it comes round
        float help2 = std::clamp((ask - turning) * 6500.f, -c.s.aid, c.s.aid) * smooth(2, 7, fwd);
        if (help2 * wheel < 0) // it would hold the car back
            help2 *= (1 - kLost * lost) * (1 - donut);
        aid = help2 * aid < 0 ? 0 : aid;
        aid = toward(aid, help2,
                     dt * c.s.aid * (std::fabs(help2) > std::fabs(aid) ? mix(4.5f, 1.6f, calm) + 6 * hand : 14.f));
        o.aid = aid;
    }
    // Throttle foot: no pointless wheelspin in a straight line, and it eases off before a slide becomes a spin.
    float foot = gas;
    const float spin = std::max(c.w[2].slip, c.w[3].slip), wide = std::fabs(beta);
    if (!rev && c.gear > 0) {
        const float straight = 1 - smooth(0.08f, 0.2f, wide);
        if (!k.hand)
            foot *= 1 - mix(.6f, mix(.22f, .6f, smooth(5, 13, v)), c.wound) * straight * smooth(1.2f, 2.6f, spin);
        foot *= 1 - 0.75f * smooth(0.70f, 0.95f, wide) * smooth(7, 12, v);
        if (want * beta > 0 || (want == 0 && !k.hand)) // coming out of a slide: let the back wheels find their grip
            foot *= 1 - (want == 0 ? .35f : .7f) * smooth(.16f, .40f, wide);
    }
    if (!k.gas && !k.brake && v < 1.2f)
        brk = std::max(brk, 0.25f); // hold it on a hill
    o.throttle = foot;
    o.brake = brk;
    o.handbrake = hand;
    // Gears
    const bool up = k.up && !wasUp, down = k.down && !wasDown;
    wasUp = k.up;
    wasDown = k.down;
    wait -= dt;
    if (automatic) {
        if (std::fabs(fwd) < 1.2f && wait <= 0) {
            if (k.brake && !k.gas && gear > 0) {
                gear = -1;
                wait = 0.4f;
            } else if (k.gas && gear < 0) {
                gear = 1;
                wait = 0.4f;
            }
        }
        if (gear > 0 && wait <= 0) {
            // By road speed, not wheel speed: a spinning wheel must not shift the car out of its slide.
            const float roadRpm = std::max(0.f, v) / c.s.radius * 9.5493f;
            const float now = roadRpm * c.ratio(gear), lower = gear > 1 ? roadRpm * c.ratio(gear - 1) : 1e9f;
            const bool sliding = wide > 0.17f;
            if (easy && !sliding) {
                if (gear < 5 && now > 3000)
                    ++gear, wait = .45f;
                else if (gear > 1 && lower < 2300)
                    --gear, wait = .32f;
            } else
                // A lifted foot keeps its gear: the engine holds the car back, and is there when you want it again. It
                // comes down through the box as the car slows, sooner on the brakes, each change with its blip.
                if (gear < 6 && now > (sliding || !k.gas ? std::min(7050.f, c.s.redline - 150)
                                                         : std::min(6700.f, c.s.redline - 400))) {
                    ++gear;
                    wait = 0.45f;
                } else if (gear > 1 && lower < (sliding     ? 5300.f
                                                : k.gas     ? 5600.f
                                                : gear == 2 ? 2200.f
                                                : k.brake   ? 5200.f
                                                            : 3700.f)) {
                    --gear;
                    wait = 0.32f;
                }
        }
    } else {
        if (up && gear < 6)
            gear = gear < 0 ? 1 : gear + 1;
        if (down && gear > -1 &&
            c.ratio(std::max(1, gear - 1)) * v / c.s.radius * 9.55f < std::min(7700.f, c.s.redline + 400))
            gear = gear <= 1 ? (std::fabs(fwd) < 2 ? -1 : 1) : gear - 1;
    }
    o.gear = gear;
    return o;
}
