#include "render/effects.hpp"
Effects::Effects() : sparks(120), puffs(520), skids(3600) {}
float Effects::rnd() {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return float(seed & 0xffffff) / 16777216.f;
}
void Effects::puff(V3 p, V3 v, float life, float size, float heavy, float tint) {
    puffs[nextPuff] = {p, v, 0, life, size, heavy, rnd(), tint};
    nextPuff = (nextPuff + 1) % puffs.size();
}
void Effects::dust(V3 at, V3 dir, int n, float tint, float size) {
    for (int i = 0; i < n; ++i) {
        puff(at + V3{(rnd() - .5f) * .2f, .03f, (rnd() - .5f) * .2f},
             dir * (.4f + rnd()) + V3{(rnd() - .5f) * 1.1f, .3f + .8f * rnd(), (rnd() - .5f) * 1.1f},
             .45f + .5f * rnd(), size * (.7f + .6f * rnd()), .34f, tint);
        puffs[(nextPuff + puffs.size() - 1) % puffs.size()].grow = .22f; // a boot's worth, not a tyre's
    }
}
void Effects::breath(V3 at, V3 vel, float tint, float size, float thick) {
    puff(at, vel + V3{(rnd() - .5f) * .3f, .15f * rnd(), (rnd() - .5f) * .3f}, .8f + .6f * rnd(), size, thick, tint);
    puffs[(nextPuff + puffs.size() - 1) % puffs.size()].grow = .30f;
}
void Effects::chips(V3 at, V3 dir, int n) {
    for (int i = 0; i < n; ++i) {
        sparks[nextSpark] = {at, dir * (-2.5f * rnd()) + V3{(rnd() - .5f) * 5, 1 + 3 * rnd(), (rnd() - .5f) * 5}, 0};
        nextSpark = (nextSpark + 1) % sparks.size();
    }
}
void Effects::lift() {
    for (Track& t : tracks)
        for (bool& b : t.on)
            b = false;
}
void Effects::update(const World& world, const std::vector<Pose>& cars, const std::vector<V3>& fires, float dt,
                     float time) {
    clock = time;
    tracks.resize(cars.size());
    for (size_t n = 0; n < cars.size(); ++n) {
        const Car& car = *cars[n].car;
        Track& t = tracks[n];
        if (n && len(car.pos - cars[0].p) > 220) { // nobody sees it
            for (bool& b : t.on)
                b = false;
            continue;
        }
        for (int i = 0; i < 4; ++i) {
            const Wheel& w = car.w[i];
            const float sp = std::hypot(w.slipX, w.slipY);
            const float hard =
                w.touching ? smooth(1.0f, 2.6f, w.slip) * smooth(1.2f, 5, sp) * std::min(1.f, w.load / 2500) : 0;
            const bool wet = car.water > .03f, tar = w.surface == Surface::Tarmac || w.surface == Surface::Paving;
            const float dark = wet ? 0 : tar ? hard * .85f : hard * .4f;
            if (dark > .04f && dt > 0) {
                const V3 c{w.contact.x, world.height(w.contact.x, w.contact.z) + .045f, w.contact.z};
                const V3 across = norm(cross(len(car.vel) > 1 ? norm(car.vel) : cars[n].f, cars[n].u)) * .115f,
                         l = c - across, r = c + across;
                if (!t.on[i]) {
                    t.on[i] = true;
                    t.l[i] = l;
                    t.r[i] = r;
                    t.k[i] = 0;
                } else if (len(c - (t.l[i] + t.r[i]) * .5f) > .22f) {
                    skids[nextSkid] = {t.l[i], t.r[i], r, l, t.k[i], dark};
                    nextSkid = (nextSkid + 1) % skids.size();
                    t.l[i] = l;
                    t.r[i] = r;
                    t.k[i] = dark;
                }
            } else
                t.on[i] = false;
            const float loose = w.surface == Surface::Sand || w.surface == Surface::Salt ? 1.25f
                                : w.surface == Surface::Murram                           ? 1.f
                                                                                         : .7f;
            const float dust = !tar && w.touching && !wet ? smooth(4, 20, car.speed()) * loose : 0;
            const float spray = wet ? smooth(2, 12, car.speed()) : 0,
                        make = std::max({hard * (wet ? 0.f : 1.f), dust, spray});
            t.wait[i] -= dt * make * (wet ? 60 : 42);
            if (make < .12f || t.wait[i] > 0)
                continue;
            t.wait[i] = 1;
            const V3 at = w.contact + V3{(rnd() - .5f) * .3f, .1f, (rnd() - .5f) * .3f};
            if (wet)
                puff(at,
                     car.vel * .45f + cars[n].r * ((i & 1 ? 1.f : -1.f) * (1 + 2 * rnd())) +
                         V3{0, 2.2f + 2.4f * rnd(), 0},
                     .5f + .3f * rnd(), .28f, .5f * spray, 1.5f);
            else
                puff(at, car.vel * .22f + V3{(rnd() - .5f) * 1.6f, .5f + rnd() * .9f, (rnd() - .5f) * 1.6f},
                     (1.0f + 1.3f * rnd()) * (tar ? 1.f : 1.2f), .35f + .3f * rnd(), make * (tar ? .34f : .26f),
                     tar            ? 1.f
                     : loose > 1.1f ? .85f
                                    : .55f);
        }
        const float grind = std::max(car.scrape, car.crash > .85f ? 1.f : 0.f);
        const V3 at = car.scrape > .3f ? car.scrapeAt : car.crashAt;
        for (int i = 0; i < 3 && grind > .3f && dt > 0; ++i) {
            sparks[nextSpark] = {
                at + V3{0, .1f, 0},
                car.vel * (.55f + .3f * rnd()) + V3{(rnd() - .5f) * 4, 1 + 3 * rnd(), (rnd() - .5f) * 4}, 0};
            nextSpark = (nextSpark + 1) % sparks.size();
        }
    }
    for (Puff& p : puffs)
        if (p.age < p.life) {
            p.age += dt;
            p.p += p.v * dt;
            p.v = p.v * std::exp(-1.7f * dt);
            p.v.y += (p.tint > 1.2f ? -7.f : .25f) * dt; // water falls back, smoke rises
        }
    for (Spark& q : sparks)
        if (q.age < .6f) {
            q.age += dt;
            q.p += q.v * dt;
            q.v.y -= 9 * dt;
        }
    fireWait.resize(fires.size(), 0.f);
    for (size_t i = 0; i < fires.size(); ++i) {
        fireWait[i] -= dt;
        if (fireWait[i] < 0 && len(fires[i] - cars[0].p) < 140) {
            fireWait[i] = .32f + .2f * rnd();
            puff(fires[i] + V3{0, .8f, 0}, {.5f + .4f * rnd(), 1.5f, .3f}, 4.5f, .30f, .13f, .8f);
        }
    }
    flame = std::max(0.f, flame - dt * 14);
    for (Flash& f : stars)
        f.age += dt;
    for (Trace& f : traces)
        f.age += dt;
    const Car& me = *cars[0].car;
    const float slide = std::fabs(me.drift()), want = me.speed() > 8 ? smooth(.24f, .55f, slide) : 0;
    side = me.drift() > 0 ? 1.f : -1.f;
    show += (want - show) * (1 - std::exp(-dt * (want > show ? 7.f : 3.5f)));
}
void Effects::marks(const View& v, std::vector<FxV>& out) const {
    auto at = [&](V3 p, float a, float u) { out.push_back({p, {0, 0, 0, a}, u, 0}); };
    for (const Skid& s : skids)
        if (s.k0 + s.k1 > 0 && len(s.a - v.eye) < 200) {
            at(s.a, s.k0, -1);
            at(s.b, s.k0, 1);
            at(s.c, s.k1, 1);
            at(s.a, s.k0, -1);
            at(s.c, s.k1, 1);
            at(s.d, s.k1, -1);
        }
}
void Effects::smoke(const View& v, std::vector<FxV>& out) const {
    const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (size_t i = 0; i < puffs.size(); ++i) {
        const Puff& p = puffs[(nextPuff + i) % puffs.size()];
        if (p.age >= p.life)
            continue;
        const bool water = p.tint > 1.2f;
        const float x = p.age / p.life, r = p.size + (water ? .9f : 2.1f * p.life * .8f) * p.grow * x;
        const float a = p.heavy * (1 - x) * std::min(1.f, x * 8) * smooth(1.2f, 4, len(p.p - v.eye));
        const float beat = std::floor(p.age * 10); // animated on twos, as a hand would
        const float an = p.seed * 6.28f + beat * .09f, ca = std::cos(an) * r, sa = std::sin(an) * r;
        const V3 ax = v.right * ca + v.up * sa, ay = v.up * ca - v.right * sa;
        for (int j : {0, 1, 2, 0, 2, 3})
            out.push_back({p.p + ax * q[j][0] + ay * q[j][1],
                           {p.seed + beat * .021f, p.seed * .37f - beat * .013f, p.tint, a},
                           q[j][0],
                           q[j][1]});
    }
}
void Effects::rain(const View& v, const World& w, float much, float wind, V3 moving, float light,
                   std::vector<FxV>& out) const {
    // Every drop owns a column of air that repeats every few metres, so the shower stands still in the world and the
    // eye moves through it.
    const V3 fall{1.4f * wind, -9.5f, .8f * wind};
    const V3 seen = fall - moving; // what a drop does as seen from a moving car: it comes at you
    const V3 streak = seen * std::min(.045f, .95f / std::max(1.f, len(seen)));
    constexpr float kBox = 15, kTall = 11;
    const V3 mid = v.eye + v.dir * (kBox * .42f);
    const int drops = int(460 * much);
    for (int i = 0; i < drops; ++i) {
        const float speed = .85f + .3f * hash2(i, 74);
        V3 p{hash2(i, 71) * kBox + fall.x * clock * speed, hash2(i, 72) * kTall + fall.y * clock * speed,
             hash2(i, 73) * kBox + fall.z * clock * speed};
        p.x += kBox * std::round((mid.x - p.x) / kBox);
        p.y += kTall * std::round((mid.y - p.y) / kTall);
        p.z += kBox * std::round((mid.z - p.z) / kBox);
        const V3 to = p - v.eye;
        const float d = dot(to, v.dir);
        if (d < .9f || w.bay.in(p))
            continue;
        const float a = (.24f + .30f * hash2(i, 75)) * smooth(.9f, 2.2f, d) * (.6f + .4f * much);
        const V3 s = norm(cross(streak, to)) * (.0045f + .0017f * d);
        for (V3 z : {p, p + streak - s, p + streak + s})
            out.push_back({z, {.78f * light, .84f * light, .96f * light, a}, 0, 0});
    }
    // Where it lands: two short strokes thrown up, somewhere else each time
    const int crowns = int(80 * much);
    for (int i = 0; i < crowns; ++i) {
        const float life = .17f, t = clock / life + hash2(i, 76), age = t - std::floor(t);
        const int turn = int(std::floor(t));
        const float r = 3 + 15 * hash2(i, turn), g = (hash2(turn, i + 7) - .5f) * 1.7f;
        const V3 flat = norm(V3{v.dir.x, 0, v.dir.z}), side = V3{-flat.z, 0, flat.x};
        V3 p = v.eye + flat * r + side * (g * r * .6f);
        p.y = w.height(p.x, p.z) + .02f;
        if (w.bay.in(p))
            continue;
        const float up = .03f + .10f * age, out1 = .02f + .07f * age, a = .55f * (1 - age);
        for (float e : {-1.f, 1.f}) {
            const V3 tip = p + v.right * (e * out1) + V3{0, up, 0}, n = v.right * (.004f + .0009f * r);
            for (V3 z : {p - n, p + n, tip})
                out.push_back({z, {.80f * light, .85f * light, .95f * light, a}, 0, 0});
        }
    }
}
void Effects::air(const View& v, const Pose& me, float much, float light, std::vector<FxV>& out) const {
    constexpr float kBox = 26, kTall = 2.6f;
    const V3 vel = me.car->vel, way = norm(vel), across = norm(cross(way, {0, 1, 0})), mid = me.p + way * (kBox * .30f);
    const V3 streak = vel * -.040f;
    const int n = int(130 * much);
    for (int i = 0; i < n; ++i) { // they hang still in the world; it is the car that moves
        V3 p{hash2(i, 91) * kBox, hash2(i, 92) * kTall, hash2(i, 93) * kBox};
        p.x += kBox * std::round((mid.x - p.x) / kBox);
        p.z += kBox * std::round((mid.z - p.z) / kBox);
        p.y += me.p.y - .4f;
        const V3 to = p - v.eye;
        const float d = dot(to, v.dir), aside = std::fabs(dot(p - me.p, across));
        if (d < 1.2f || aside < 1.7f) // never across the car or the way ahead
            continue;
        const float a = .34f * much * smooth(1.2f, 3, d) * smooth(1.7f, 3, aside) * (.4f + .6f * hash2(i, 94));
        const V3 s = norm(cross(streak, to)) * (.0035f + .0012f * d);
        for (V3 z : {p, p + streak - s, p + streak + s})
            out.push_back({z, {.97f * light, .93f * light, .84f * light, a}, 0, 0});
    }
}
/// Pen strokes in the air: redrawn ten times a second like a flip book, thrown out on the side the car slides towards.
void Effects::strokes(const View& v, const Pose& me, std::vector<FxV>& out) const {
    // A blow, the way a pen would put it: wedges thrown out from the point of contact, redrawn as they fly
    for (const Flash& f : stars) {
        const bool heavy = f.kind == Star::Heavy, parry = f.kind == Star::Parry;
        const bool crash = f.kind == Star::Crash;
        const float lasts = crash ? .26f : heavy || parry ? .20f : .13f;
        if (f.age > lasts)
            continue;
        const float t = f.age / lasts, fly = 1 - (1 - t) * (1 - t);
        const int seed0 = int(f.at.x * 100) + int(f.at.z * 100), n = crash ? 17 : heavy ? 11 : parry ? 14 : 7;
        const V3 o = f.at + (v.eye - f.at) * .12f;
        const float size = crash ? .7f + 1.5f * f.much : heavy ? .62f : parry ? .55f : .36f;
        for (int i = 0; i < n; ++i) {
            const float a = 6.2831853f * (float(i) + .7f * hash2(seed0, i)) / float(n), ca = std::cos(a),
                        sa = std::sin(a), r1 = size * (.55f + .45f * hash2(i, seed0)) * (.35f + .65f * fly),
                        r0 = r1 * mix(.12f, .92f, t),
                        w = .030f * (1 - t) *
                            (crash   ? 1.6f + 2.6f * f.much
                             : heavy ? 1.4f
                                     : 1.f);
            const V3 d = v.right * ca + v.up * sa, s = v.up * ca - v.right * sa;
            const V3 c = i % 3 == 0 ? (parry ? V3{.16f, .80f, .78f} : V3{1, .36f, .10f}) : V3{.97f, .94f, .86f};
            for (V3 z : {o + d * r0 - s * w, o + d * r0 + s * w, o + d * r1})
                out.push_back({z, {c.x, c.y, c.z, .95f}, 0, 0});
        }
    }
    for (const Spark& q : sparks) { // hot metal: a stroke along the way it flies, cooling from paper to orange
        if (q.age > .55f || len(q.p - v.eye) > 60)
            continue;
        const V3 back = q.v * -.035f, s = norm(cross(back, q.p - v.eye)) * (.014f * (1 - q.age * 1.5f));
        const float cool = clamp01(q.age * 3.5f);
        for (V3 z : {q.p + s, q.p - s, q.p + back})
            out.push_back({z, {1, mix(.93f, .36f, cool), mix(.80f, .10f, cool), .95f}, 0, 0});
    }
    for (const Trace& f : traces) { // a round is a streak that has already gone by
        if (f.age > .07f)
            continue;
        const V3 d = f.to - f.from;
        const float l = len(d), a = std::min(.85f, f.age / .07f), b = std::min(1.f, a + .45f);
        const V3 p = f.from + d * (a * .9f), q = f.from + d * b,
                 s = norm(cross(d, p - v.eye)) * std::min(.022f, l * .01f);
        for (V3 z : {p, q - s, q + s})
            out.push_back({z, {1, .80f, .50f, .8f}, 0, 0});
    }
    if (show < .06f)
        return;
    const int frame = int(clock * 10);
    auto h = [&](int i, int k) { return hash2(frame * 31 + i * 7, k * 13 + i); };
    const float paper[4] = {.97f, .94f, .86f, .95f * show}, hot[4] = {1, .36f, .10f, .95f * show},
                teal[4] = {.16f, .80f, .78f, .95f * show};
    auto stroke = [&](const V3* p, int n, float w, const float* c) { // thick in the middle, pointed at both ends
        V3 a0, b0;
        for (int i = 0; i < n; ++i) {
            const V3 d = p[std::min(i + 1, n - 1)] - p[std::max(i - 1, 0)], s = norm(cross(d, p[i] - v.eye));
            const float t = float(i) / float(n - 1), k = w * std::sin(3.1416f * std::min(1.f, .08f + t * .92f));
            const V3 a = p[i] - s * k, b = p[i] + s * k;
            if (i)
                for (V3 z : {a0, b0, b, a0, b, a})
                    out.push_back({z, {c[0], c[1], c[2], c[3]}, 0, 0});
            a0 = a;
            b0 = b;
        }
    };
    const V3 back = me.car->speed() > 1 ? norm(me.car->vel) * -1.f : me.f * -1.f, lead = me.r * side;
    for (int i = 0; i < 7; ++i) { // curls coming off the rear corner
        if (h(i, 1) > .45f + .5f * show)
            continue;
        const float reach = .8f + 1.8f * h(i, 2), high = .1f + 1.1f * h(i, 3), curl = 1.2f + 2.2f * h(i, 4);
        const V3 o = me.p - me.f * (1.2f + .9f * h(i, 5)) + lead * (.95f + .25f * h(i, 6)) + me.u * (high - .3f);
        V3 p[9];
        for (int k = 0; k < 9; ++k) {
            const float t = float(k) / 8;
            p[k] = o + back * (reach * t) + lead * (.55f * std::sin(t * curl) * reach * .6f) +
                   V3{0, .5f * t * t * reach * std::cos(t * curl * 1.3f), 0};
        }
        stroke(p, 9, .035f + .03f * h(i, 7), i % 3 == 0 ? hot : i % 3 == 1 ? paper : teal);
    }
    for (int i = 0; i < 3; ++i) { // jagged bolts over the roof when it is really going
        if (show < .6f || h(i, 11) > .55f)
            continue;
        const V3 o =
            me.p + me.u * (.95f + .2f * h(i, 12)) + me.f * (1.1f - 2.2f * h(i, 13)) + me.r * (1.4f * (h(i, 14) - .5f));
        V3 p[5];
        for (int k = 0; k < 5; ++k)
            p[k] = o + V3{0, .19f * float(k), 0} + lead * ((k & 1 ? .16f : -.07f) + .05f * float(k)) +
                   back * (.06f * float(k));
        stroke(p, 5, .04f, i ? paper : hot);
    }
}
void drawLitter(const Litter& litter, const View& v, float light, std::vector<FxV>& out) {
    for (const Litter::Scrap& s : litter.all) {
        if (s.down > Litter::kLies || s.age > 20 || len(s.p - v.eye) > 70 || !v.sees(s.p, .2f))
            continue;
        // Lying, it is flat; in the air it turns over, and shows its edge twice each time round
        const float over = s.down > 0 ? 1.45f : s.turn,
                    a = smooth(Litter::kLies, Litter::kLies - 1.5f, s.down) * smooth(.8f, 2.2f, len(s.p - v.eye));
        const V3 x{std::cos(s.turn * .3f), 0, std::sin(s.turn * .3f)}, flat{-x.z, 0, x.x},
            y = flat * std::sin(over) + V3{0, std::cos(over), 0};
        const V3 q[4] = {s.p - x * s.size, s.p + y * (s.size * .55f), s.p + x * s.size, s.p - y * (s.size * .55f)};
        const V3 c = s.colour * (light * (.75f + .35f * std::fabs(std::sin(over))));
        for (int k : {0, 1, 2, 0, 2, 3})
            out.push_back({q[k], {c.x, c.y, c.z, a}, 0, 0});
    }
}
