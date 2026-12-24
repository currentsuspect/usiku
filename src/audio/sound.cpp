#include "audio/sound.hpp"

#include "sim/car.hpp"
using namespace asnd;
constexpr float kCar = .70f; // the car against the world around it, and the music in it
const Engine& engine(Motor m) {
    static const Engine all[] = {
        // A straight six with a turbo: even, deep, and it shouts at the top
        {.cylinders = 6,
         .size = {1.00f, 0.93f, 1.05f, 0.96f, 1.07f, 0.91f},
         .late = {0, 0.006f, -0.004f, 0.003f, -0.006f, 0.005f},
         .push = .00105f,
         .quick = .00050f,
         .header = .00183f,
         .header2 = .00196f,
         .back = .50f,
         .pipe = .0097f,
         .pipeBack = .40f,
         .shut = 620,
         .open = 5200,
         .sing = 620,
         .singTop = 900,
         .voice = 1,
         .body = 165,
         .bodyQ = 1.1f,
         .bodyMuch = .45f,
         .boom = 82,
         .boomQ = 1.6f,
         .boomMuch = .6f,
         .spool = 1,
         .pops = 1,
         .gears = 23,
         .gearsMuch = .010f,
         .tick = .05f,
         .breath = 1,
         .lope = .05f,
         .tin = 0,
         .shout = .95f,
         .much = 1,
         .crank = .55f},
        // Three small ones and nothing to hide them: an uneven thrum at rest, a hard buzz when it is wrung out, a thin
        // pipe, straight-cut gears, and a heat shield that has been loose for years
        {.cylinders = 3,
         .size = {1.00f, 0.84f, 1.10f, 0, 0, 0},
         .late = {0, 0.014f, -0.009f, 0, 0, 0},
         .push = .00050f,
         .quick = .00026f,
         .header = .00060f,
         .header2 = .00060f,
         .back = .62f,
         .pipe = .0046f,
         .pipeBack = .42f,
         .shut = 1300,
         .open = 7600,
         .sing = 880,
         .singTop = 1050,
         .voice = 3.0f,
         .body = 262,
         .bodyQ = 2.0f,
         .bodyMuch = .30f,
         .boom = 118,
         .boomQ = 1.5f,
         .boomMuch = .34f,
         .spool = 0,
         .pops = .16f,
         .gears = 37,
         .gearsMuch = .030f,
         .tick = .17f,
         .breath = 1.7f,
         .lope = .11f,
         .tin = 1,
         .shout = .10f,
         .much = 1.95f,
         .crank = .70f},
    };
    return all[size_t(m)];
}
void Hear::from(const Car& c, float foot) {
    auto set = [](std::atomic<float>& a, float v) { a.store(v, std::memory_order_relaxed); };
    set(rpm, c.rpm);
    set(load, c.load);
    set(throttle, foot);
    set(boost, c.boost);
    set(cut, c.limiter > 0 ? 1.f : 0.f);
    set(speed, c.speed());
    set(shift, c.shifting > 0 ? 1.f : 0.f);
    auto slide = [&](int i) {
        const Wheel& w = c.w[i];
        return w.touching && w.road ? smooth(0.85f, 2.2f, w.slip) * std::min(1.4f, w.load / 3300) *
                                          smooth(1.5f, 6, std::hypot(w.slipX, w.slipY))
                                    : 0.f;
    };
    set(slideF, (slide(0) + slide(1)) / 2);
    set(slideR, (slide(2) + slide(3)) / 2);
    set(side, std::clamp(c.drift() * 1.5f, -1.f, 1.f));
    set(rough, c.rough);
}
CarSound::CarSound(float rate) : R(rate) {
    for (auto& d : header)
        d.size(int(R * 0.02f));
    pipe.size(int(R * 0.03f));
    rpm.time(0.012f, R);
    load.time(0.02f, R);
    thr.time(0.008f, R);
    boost.time(0.05f, R);
    speed.time(0.05f, R);
    sf.time(0.035f, R);
    sr.time(0.035f, R);
    side.time(0.1f, R);
    rough.time(0.05f, R);
    cut.time(0.004f, R);
    inside.time(0.15f, R);
    on.time(0.25f, R);
    vol.time(0.05f, R);
    rpm.y = 900;
    headLp[0].set(6200, 0.6f, R);
    headLp[1].set(5800, 0.6f, R);
    pipeLp.set(2600, 0.6f, R);
    fit(Motor::Six);
    tick.set(5200, 0.8f, R);
    roadLr[0].set(250, 0.6f, R);
    roadLr[1].set(290, 0.6f, R);
    for (size_t i = 0; i < 2; ++i) {
        hiss[i].set(i ? 5200 : 4600, 0.35f, R);
        wash[i].set(i ? 760 : 690, 0.5f, R);
    }
    pat.set(1500, 1.6f, R);
    patLow.set(420, 1.1f, R);
    pour.time(0.8f, R);
    dark.time(2, R);
    wood.time(1.5f, R);
    dry.time(1.5f, R);
    leaf[0].set(2100, 0.5f, R);
    leaf[1].set(2500, 0.5f, R);
    low[0].set(210, 0.6f, R);
    low[1].set(240, 0.6f, R);
    cicada[0].set(5600, 5, R);
    cicada[1].set(6100, 5, R);
    metal.set(2350, 3.5f, R);
    metal2.set(860, 5, R);
    bangBody.set(2100, 0.6f, R);
    bangSnap.set(420, 0.6f, R);
    hills.make(R, 0.113f, 2100, 0.55f);
    for (auto& d : wall)
        d.size(int(R * 0.03f));
    wl.time(0.06f, R);
    wr.time(0.06f, R);
    vil.time(0.6f, R);
    own.time(0.5f, R);
    scr.time(0.02f, R);
    calm.time(0.5f, R);
    oth.time(0.03f, R);
    othPan.time(0.04f, R);
    othRush.time(0.05f, R);
    hornS.time(0.012f, R);
    dies.set(420, 0.7f, R);
    rush[0].set(620, 0.5f, R);
    rush[1].set(690, 0.5f, R);
    radio.set(950, 0.45f, R);
    horns.set(2400, 0.7f, R);
    wail.set(1150, 0.8f, R);
    wailTop.set(2600, 0.6f, R);
    sir.time(0.12f, R);
    sirPan.time(0.08f, R);
    sirRush.time(0.10f, R);
    for (size_t i = 0; i < cr.size(); ++i)
        cr[i].wait = 0.3f * float(i);
    grav.set(1500, 0.7f, R);
    rumble.set(60, 0.8f, R);
}
void CarSound::fit(Motor m) {
    motor = m;
    const Engine& e = engine(m);
    body.set(e.body, e.bodyQ, R);
    boom.set(e.boom, e.boomQ, R);
    starter.set(1250, 1.2f, R);
    shield.set(2750, 7, R);
    sheet.set(1050, .5f, R);
    spray[0].set(3300, .45f, R);
    spray[1].set(3900, .45f, R);
    damp.time(.4f, R);
    cyl = {};
    last = -1;
}
void CarSound::crack(Hear& h, float size) {
    Bang& b = bang[nextBang];
    nextBang = (nextBang + 1) % bang.size();
    // big ones burn longer, so they are deeper; no two are alike
    const float longer = 0.0016f + 0.0034f * size * (0.6f + 0.8f * n5.unit());
    b = {0, size, longer, 0.4f + 0.6f * n5.unit(), n5() * 0.30f};
    if (size > 0.55f)
        h.bangs.fetch_add(1, std::memory_order_relaxed);
}
void CarSound::render(Hear& h, float* out, int frames) {
    auto get = [](const std::atomic<float>& a) { return a.load(std::memory_order_relaxed); };
    const float tRpm = get(h.rpm), tLoad = get(h.load), tThr = get(h.throttle), tBoost = get(h.boost),
                tSpeed = get(h.speed), tF = get(h.slideF), tR = get(h.slideR), tSide = get(h.side),
                tRough = get(h.rough), tCut = get(h.cut), tIn = get(h.inside), tVol = get(h.volume),
                tShift = get(h.shift), tWl = get(h.wallL), tWr = get(h.wallR), tVil = get(h.village),
                tRain = get(h.rain), tDark = get(h.dark), tWood = get(h.wood), tBare = get(h.bare),
                tScr = get(h.scrape), tNear = get(h.nearGap), tPan = get(h.nearPan), tRush = get(h.nearRush),
                tKind = get(h.nearKind), tHorn = get(h.horn), tOn = get(h.running), tSir = get(h.siren),
                tSirPan = get(h.sirenPan), tSirRush = get(h.sirenRush), tOwn = get(h.music);
    if (const Motor m = h.motor.load(std::memory_order_relaxed); m != motor)
        fit(m);
    const Engine& E = engine(motor);
    const float spools = std::max(E.spool, get(h.turbo) * (1 - E.spool) * .7f) * (E.spool > 0 ? get(h.turbo) : 1),
                tWet = get(h.wet);
    if (tOn > .5f && !ran)
        crank = 0; // the key
    ran = tOn > .5f;
    // Lifting off with the turbo spinning lets the pressure out.
    if (wasThr > 0.5f && tThr < 0.35f && boost.y > 0.42f && blowAge > 0.25f) {
        blowAge = 0;
        blowSize = boost.y * spools;
    }
    wasThr = tThr;
    if (tShift > 0.5f && wasShift < 0.5f) {
        shiftAge = 0;
        if (tThr > 0.6f && rpm.y > 5200) {
            crack(h, 0.8f + 0.4f * n5.unit());
        }
    }
    wasShift = tShift;
    const float fires = float(E.cylinders);
    for (int f = 0; f < frames; ++f) {
        const float dt = 1 / R;
        wobble += (n4() - wobble) * 0.0006f;
        const float e = rpm(tRpm) * (1 + wobble * E.lope * (1 - clamp01((rpm.y - 900) / 2500))), ld = load(tLoad),
                    th = thr(tThr), bo = boost(tBoost), sp = speed(tSpeed), cu = cut(tCut),
                    v01 = clamp01((e - 900) / 6400), in = inside(tIn),
                    turning = crank < E.crank ? 1.f : 0.f, // the starter has it
            lives = on(turning > 0 ? 0.f : tOn);
        crank += dt;
        // --- firing: each cylinder once every two turns
        cycle += e / 120 * dt;
        if (cycle >= 1) {
            cycle -= 1;
            last = -1;
        }
        const int k = std::min(E.cylinders - 1, int(cycle * fires));
        if (k != last && cycle * fires - float(k) >= 0.02f + E.late[size_t(k)] * 3) {
            last = k;
            Fire& c = cyl[size_t(k)];
            const float over = (1 - clamp01(th * 5)) * smooth(2600, 4600, e); // lifted off at revs: rich, lazy burning
            c.age = 0;
            c.size = E.size[size_t(k)] * std::min(1.f, 0.20f + 0.80f * v01 + 0.80f * ld) * (1 - 0.92f * cu) *
                     (1 + 0.07f * n1()) * (over > 0.5f ? 0.55f + 0.5f * n1() : 1);
            c.tau = (E.push - E.quick * v01) * (1 + 0.04f * float(k & 1));
            c.dirt = 0.16f + 0.34f * ld + 0.35f * over;
            // Fuel left in the pipe goes off when a stroke lights it, so pops land on the engine's own beat. Most are a
            // soft burble; now and then enough has gathered for a real one, and then it takes a moment to gather again.
            gap -= 120 / std::max(900.f, e) / fires;
            if (cu > 0.5f && gap <= 0 && n1.unit() < 0.30f * E.pops) {
                crack(h, 0.6f + 0.5f * n1.unit());
                gap = 0.09f;
            } else if (th < 0.12f && e > 2100 && gap <= 0 && n5.unit() < fuel * (0.10f + 0.30f * heat) * E.pops) {
                const float luck = n5.unit(), size = (0.10f + 0.22f * luck + 0.75f * luck * luck * luck * luck * luck) *
                                                     (0.45f + 0.55f * heat);
                crack(h, size);
                fuel = std::max(0.f, fuel - 0.02f - 0.16f * size);
                gap = 0.012f + 0.30f * size * (0.6f + 0.8f * n5.unit());
            }
        }
        float bank[2] = {0, 0}, breathe = 0;
        for (int i = 0; i < 6; ++i) {
            Fire& c = cyl[size_t(i)];
            const float x = c.age / c.tau;
            c.age += dt;
            if (x > 14)
                continue;
            const float p = x * std::exp(1 - x) * c.size;
            const float suck = std::exp(-0.30f * (x - 7) * (x - 7));
            bank[E.cylinders > 3 ? i & 1 : 0] += p * (1 + c.dirt * n1()) - 0.22f * suck * c.size;
            breathe += p;
        }
        // --- headers: each three share a pipe, open at the far end, so the pulse comes back upside down
        float sum = 0;
        for (int b = 0; b < 2; ++b) {
            const float len2 = R * (b ? E.header2 : E.header), back = headLp[size_t(b)].lp(header[size_t(b)].get(len2));
            const float y = bank[b] - E.back * back;
            header[size_t(b)].put(y);
            sum += y;
        }
        // Pulling hard soaks the pipe in heat. Lift, and the leftover fuel goes off in runs that thin out as it burns
        // away.
        heat += ((ld * v01 > 0.3f ? 1.f : 0.f) - heat) * dt * (ld * v01 > 0.3f ? 0.9f : 0.45f);
        if (th > 0.4f)
            fuel = std::min(1.f, fuel + dt * 1.6f * ld);
        else if (th < 0.12f)
            fuel = std::max(0.f, fuel - dt * 0.30f);
        float body2 = 0, snap = 0, bl = 0, br = 0;
        for (auto& x : bang) {
            if (x.age > 0.25f)
                continue;
            // The shape of a real blast: a sudden push, then a longer pull below still air, then torn gas rushing
            // after.
            const float a2 = x.age, q0 = a2 / x.push;
            x.age += dt;
            const float gut = (1 - q0) * std::exp(-q0) * std::min(1.f, a2 * 4500) * 1.5f,
                        gas = n6() * std::exp(-a2 / (x.push * 5)) * std::min(1.f, a2 * 1500) * (0.35f + 0.65f * x.snap);
            body2 += x.size * gut;
            const float q = x.size * gas * 0.55f;
            snap += q;
            bl += q * (0.5f - x.pan);
            br += q * (0.5f + x.pan);
        }
        const float pop = bangBody.lp(drive(body2 * 1.6f) + snap * 0.8f), crackL = bangSnap.hp(bl + br) * lives;
        const float down = pipeLp.lp(pipe.get(R * E.pipe));
        const float tail = sum * 0.55f + pop * 1.5f - E.pipeBack * down;
        pipe.put(tail);
        // --- muffler: opens up with throttle and revs; two resonances give it a chest
        if ((f & 15) == 0) {
            muffle.set(E.shut + E.open * ld * (0.25f + 0.75f * v01) + (1100 + 1300 * (1 - ld)) * v01, 0.8f, R);
            sing.set(E.sing + E.singTop * v01, 1.1f, R);
            intake.set(330 + 900 * v01, 1.6f, R);
            airLr[0].set(330 + sp * 13 + 90 * gust, 0.55f, R);
            airLr[1].set(370 + sp * 13 - 90 * gust, 0.55f, R);
            blow.set(1500 * std::exp(-std::min(blowAge, 1.f) * 4.5f) + 520, 0.55f, R); // one breath, falling
            for (int i = 0; i < 4; ++i) {
                chirp[size_t(i & 1)] += (n3() - chirp[size_t(i & 1)]) * 0.02f;
                const float s = i < 2 ? sf.y : sr.y, base[4] = {905, 1430, 720, 1165};
                squeal[size_t(i)].set(base[i] * (0.86f + 0.16f * std::min(1.2f, s) + 0.12f * chirp[size_t(i & 1)]) +
                                          sp * 1.5f,
                                      11 + 6 * s, R);
            }
        }
        const float t0 = drive(tail * (0.9f + 0.9f * ld));
        float eng = (muffle.lp(t0) + sing.bp(t0) * E.voice * (0.5f + 1.1f * v01) * (0.4f + 0.6f * ld)) * 0.80f +
                    body.bp(t0) * E.bodyMuch * (1 - 0.7f * v01 * (1 - 0.8f * ld)) +
                    boom.bp(t0) * E.boomMuch * (1 - 0.8f * v01) * (1 + 1.6f * ld); // pulling, it is felt in the chest
        eng = dc(eng) * E.much *
              (1 + E.shout * smooth(4600, 7000, e)); // it should shout at the top, not run out of breath
        // --- the front of the car
        const float suckN = intake.bp(n1() * (0.10f + breathe * 0.55f)) * E.breath * th * (0.4f + 0.6f * v01) *
                            (0.5f + 0.5f * in),
                    valve = tick.bp(n2()) * breathe * E.tick * (0.4f + 0.6f * v01),
                    // the loose shield answers only some revs, and a hard pull
            tin = E.tin > 0 ? shield.bp(n6() * breathe + tail * .25f) * E.tin * .30f *
                                  (smooth(1900, 2250, e) * smooth(2850, 2500, e) +
                                   .6f * smooth(4300, 4700, e) * smooth(5500, 5000, e) + .10f)
                            : 0;
        const float spool = bo * (0.35f + 0.65f * v01) * spools;
        const float tur = (turbo(2300 + 6900 * spool, R) + 0.5f * turbo2(2300 * 1.502f + 6900 * 1.502f * spool, R)) *
                              spool * spool * 0.018f +
                          n2() * spool * 0.004f;
        blowAge += dt;
        const float bov =
            blowAge < 0.9f ? blow.bp(n3()) * blowSize * std::exp(-blowAge * 5.2f) * smooth(0, 0.018f, blowAge) * 0.42f
                           : 0;
        const float gear = whine(sp * E.gears + e * 0.02f, R) * E.gearsMuch * smooth(8, 40, sp) * (0.3f + 0.7f * ld);
        shiftAge += dt;
        const float clunk = shiftAge < 0.12f ? std::sin(2 * kPi * 74 * shiftAge) * std::exp(-shiftAge * 55) * 0.22f +
                                                   (shiftAge < 0.01f ? n2() * 0.05f : 0)
                                             : 0;
        // --- tyres: rubber sticking and letting go, a narrow voice that wavers, plus the breath of it
        const float a = sf(tF), b = sr(tR), nz = n4();
        const float front = (squeal[0].bp(nz) + 0.6f * squeal[1].bp(nz)) * a * 1.25f + nz * a * 0.012f,
                    rear = (squeal[2].bp(nz) + 0.6f * squeal[3].bp(nz)) * b * 1.45f + nz * b * 0.016f;
        const float s01 = clamp01(sp / 60), ro = rough(tRough);
        const float roadA = 0.52f * std::sqrt(s01) * (1 - 0.4f * in), rL = roadLr[0].lp(n3()) * roadA,
                    rR = roadLr[1].lp(n5()) * roadA,
                    airA = (0.14f * s01 + 0.62f * s01 * s01) * (1 - 0.35f * in) * (1 + 0.25f * gust),
                    aL = airLr[0].bp(n2()) * airA, aR = airLr[1].bp(n6()) * airA;
        // Water: the tread throws it up, and it tears off in a sheet behind you. Gone the moment you slow down
        const float sea = damp(tWet) * (1 - ro) * smooth(3, 26, sp), sp1 = n3(), sp2 = n5(),
                    wash2 = sheet.bp(sp1) * sea * .075f,
                    wetL = spray[0].bp(sp1) * sea * .085f * (1 - .45f * in) + wash2,
                    wetR = spray[1].bp(sp2) * sea * .085f * (1 - .45f * in) + wash2;
        // The starter: a small motor leaning on a big one, slower each time it meets a full cylinder
        float churn = 0;
        if (turning > 0) {
            // One note, give or take: it hardly slows at all, so what you hear of the engine is the push against
            // each full cylinder, a soft chug under the chatter of the teeth
            const float beat = crank * 9.5f - std::floor(crank * 9.5f),
                        hard = std::exp(-beat * 5) * smooth(0, .06f, beat),
                        hz = 540 * smooth(-.05f, .09f, crank) * (1 - .025f * hard),
                        w = smooth(0, .02f, crank) * smooth(E.crank, E.crank - .06f, crank);
            churn = (starter.bp(.35f * drive(3 * whirr(hz, R)) + .20f * whirr2(hz * 2.03f, R) + 1.5f * n1()) *
                         (.75f + .35f * hard) +
                     2.2f * boom.bp(n3() * .5f + hard * .5f) * hard) *
                    w * .17f;
        }
        const float dirt =
            ro > 0.01f ? (grav.bp(n1()) * (0.35f + 0.8f * std::max(0.f, n4() - 0.55f) * 2) + rumble.lp(n3()) * 2.2f) *
                             ro * clamp01(sp / 18) * 0.55f
                       : 0;
        // --- the night: crickets either side, leaves moving in gusts, a bird now and then. It never stops; speed only
        // covers it.
        const float still = 1 - 0.72f * calm(clamp01(sp / 42));
        float nL = 0, nR = 0;
        for (size_t i = 0; i < cr.size(); ++i) {
            Cricket& c = cr[i];
            c.wait -= dt;
            if (c.wait <= 0 && c.left <= 0) {
                c.left = 3 + int(4 * n5.unit());
                c.t = 0;
                c.hz = 3700 + 420 * float(i) + 160 * n5();
                c.pan = std::clamp(-1.f + 0.5f * float(i) + 0.2f * n5(), -1.f, 1.f);
                c.size = 0.35f + 0.65f * n5.unit();
                c.wait = 0.5f + 1.7f * n5.unit();
            }
            if (c.left > 0) {
                c.t += dt;
                const float beat = 0.038f, x = c.t / beat;
                if (x >= 1) {
                    c.t = 0;
                    --c.left;
                } else if (x < 0.62f) {
                    const float q = std::sin(kPi * x / 0.62f), v = crV[i](c.hz, R) * q * q * c.size * 0.030f;
                    nL += v * (0.55f - 0.45f * c.pan);
                    nR += v * (0.55f + 0.45f * c.pan);
                }
            }
        }
        // --- rain: a wide hiss off the road, a deeper wash off everything else, and drops on the roof overhead
        const float po = pour(tRain), grows = 1 - dry(tBare),
                    open = (1 - wood(tWood)) * (.15f + .85f * grows),       // a forest has its own voices: see Wild
            hush = (1 - 0.85f * po) * (0.25f + 0.75f * dark(tDark)) * open; // crickets wait it out
        nL *= hush;
        nR *= hush;
        if (po > 0.003f) {
            const float r1 = n1(), r2 = n6(), lift = std::sqrt(po);
            if (n4() > 1 - 0.0045f * po)
                drop = 0.5f + 0.5f * n5.unit();
            if (n3() > 1 - 0.0016f * po)
                dropLow = 0.5f + 0.5f * n5.unit();
            const float roof = pat.bp(n2() * drop) * 0.55f + patLow.bp(n4() * dropLow) * 0.9f;
            drop *= 0.9965f;
            dropLow *= 0.998f;
            const float cover = 0.45f + 0.55f * on.y; // under a roof, or out in it
            nL += (hiss[0].bp(r1) * 0.085f * (1 - 0.45f * in) + wash[0].bp(r2) * 0.085f) * lift +
                  roof * po * cover * 0.30f;
            nR += (hiss[1].bp(r2) * 0.085f * (1 - 0.45f * in) + wash[1].bp(r1) * 0.085f) * lift +
                  roof * po * cover * 0.26f;
        }
        gustWait -= dt;
        if (gustWait <= 0) {
            gustWait = 2 + 4 * n5.unit();
            gustTo = 0.15f + 0.85f * n5.unit() * n5.unit();
        }
        gust += (gustTo - gust) * dt * 0.7f;
        slow += dt;
        const float cic = 0.5f + 0.5f * std::sin(slow * 0.37f);
        const float w1 = n5(), w2 = n6();
        nL += leaf[0].bp(w1) * (0.020f + 0.085f * gust) * grows + low[0].lp(w1) * 0.24f * gust +
              cicada[0].bp(w2) * 0.020f * cic * open;
        nR += leaf[1].bp(w2) * (0.020f + 0.075f * gust) * grows + low[1].lp(w2) * 0.24f * gust +
              cicada[1].bp(w1) * 0.024f * (1 - cic) * open;
        birdWait -= dt;
        if (birdWait <= 0) {
            birdWait = 7 + 14 * n5.unit();
            birdT = 0;
            birdPan = n5();
            birdHz = 760 + 420 * n5.unit();
        }
        float call = 0;
        if (birdT < 1.1f) {
            birdT += dt;
            const float seg = std::fmod(birdT, 0.36f);
            if (seg < 0.21f)
                call =
                    bird(birdHz * (1 + 0.22f * std::sin(kPi * seg / 0.21f)), R) * std::sin(kPi * seg / 0.21f) * 0.030f;
        }
        nL += call * (0.5f - 0.4f * birdPan) * open;
        nR += call * (0.5f + 0.4f * birdPan) * open;
        const float vi = vil(tVil);
        if (vi > 0.01f) {
            song += dt;
            const float beat = 0.129f;
            const int at = int(song / beat) & 63;
            if (at != note) {
                note = at; // a shop radio: two guitars chasing each other over a soft kick
                static constexpr int A[16] = {0, 7, 12, 7, 16, 12, 7, 12, 0, 7, 14, 7, 17, 14, 11, 7},
                                     root[4] = {0, 5, 7, 5};
                const int bar = at / 16, st = at % 16;
                plHz[st & 1] = 392 * std::exp2(float(A[st] + root[bar]) / 12);
                pl[st & 1] = st % 4 == 0 ? 1.f : 0.7f;
                if (st % 4 == 2) {
                    plHz[2] = 98 * std::exp2(float(root[bar]) / 12);
                    pl[2] = 1;
                }
                if (st % 4 == 0)
                    kick = 0;
                sizz = 1;
            }
            float sg = 0;
            for (int i = 0; i < 3; ++i) {
                plP[i] += plHz[i] * dt;
                plP[i] -= std::floor(plP[i]);
                const float w = std::fabs(plP[i] * 4 - 2) - 1;
                sg += (i == 2 ? 1.1f : 0.7f) * w * pl[i];
                pl[i] *= 1 - dt * (i == 2 ? 6.f : 8.5f);
            }
            kick += dt;
            sizz *= 1 - dt * 40;
            sg += std::sin(2 * kPi * 70 * kick) * std::exp(-kick * 22) + n5() * sizz * 0.25f;
            const float rad = radio.bp(sg) * vi * 0.13f * (1 - own(tOwn));
            nL += rad * 0.9f;
            nR += rad * 0.6f;
        }
        // --- place it: exhaust in the middle, tyres lean to the side that slides, walls answer close and the hills
        // answer late
        const float bite = scr(tScr), grind = bite > 0.01f ? (metal.bp(n1()) * 1.3f + metal2.bp(n2())) * bite *
                                                                 (0.7f + 0.3f * n4()) * 0.8f
                                                           : 0;
        // Foot down it speaks up, rolling along it hums; and an ear gets used to what goes on and on, so that the
        // street, and the song, come back through it. What is new is a shove: that is what makes it strong
        const float effort = ld * (0.45f + 0.55f * v01);
        used += (effort - used) * dt * (effort > used ? 0.40f : 0.9f);
        const float mid = (eng * (1.05f - 0.25f * in) + tin + (suckN * 0.8f + valve) * (0.6f + 0.9f * in) + tur + bov +
                           gear + clunk + pop * 0.62f) *
                          lives * (0.36f + 0.42f * effort + 0.42f * (1 - ld) * smooth(2500, 4400, e)) *
                          (1 - 0.34f * used) * (1 + 0.75f * std::max(0.f, effort - used) + 0.22f * effort),
                    tyre = drive(front + rear) * 0.42f, pan = side(tSide) * 0.45f;
        const float loud = mid * 0.55f + tyre * 0.6f + crackL * 0.5f;
        wall[0].put(loud);
        wall[1].put(loud);
        const float wL = wall[0].get(R * 0.0085f) * wl(tWl) * 0.42f, wR = wall[1].get(R * 0.0098f) * wr(tWr) * 0.42f;
        float hL, hR;
        hills(loud * 0.5f + crackL * 0.5f + grind * 0.4f, hL, hR);
        // --- whoever is nearest: a tired diesel, the rush of air as you pass, and the horn
        const float nr = oth(std::exp(-std::max(0.f, tNear - 2) * 0.095f)), np = othPan(tPan), ru = othRush(tRush);
        othP += (tKind > 0.5f && tKind < 1.5f ? 62.f : 34.f) * (1 + 0.012f * ru) * dt;
        othP -= std::floor(othP);
        const float dz = dies.lp((othP < 0.35f ? 1 - othP * 5 : -0.4f) + n1() * 0.35f) * nr * 0.20f,
                    air2 = nr * nr * std::min(1.f, std::fabs(ru) / 40) * 0.55f, aA = rush[0].bp(n3()) * air2,
                    aB = rush[1].bp(n5()) * air2;
        const float hz = (tKind > 0.5f && tKind < 1.5f ? 610.f
                          : tKind > 1.5f               ? 233.f
                                                       : 415.f) *
                         (1 + ru * 0.0029f),
                    ho = hornS(tHorn),
                    hn = ho > 0.001f ? horns.lp(drive(3 * h1v(hz, R)) + drive(3 * h2v(hz * 1.26f, R))) * ho *
                                           (0.10f + 0.9f * nr) * 0.24f
                                     : 0;
        const float oL = dz * (1 - 0.7f * np) + aA * (1 - 0.9f * np) + hn * (1 - 0.6f * np),
                    oR = dz * (1 + 0.7f * np) + aB * (1 + 0.9f * np) + hn * (1 + 0.6f * np);
        // --- a siren: one horn that climbs and falls, a second a little behind it, softened by the air between
        const float si = sir(tSir), spn = sirPan(tSirPan), srs = sirRush(tSirRush);
        float sirL = 0, sirR = 0;
        if (si > 0.001f) {
            sirT += dt * 0.42f;
            sirT -= std::floor(sirT);
            const float up = sirT < 0.38f ? sirT / 0.38f : 1 - (sirT - 0.38f) / 0.62f,
                        sHz = (520 + 560 * up * (2 - up)) * (1 + srs * 0.0029f);
            sirP += sHz * dt;
            sirP -= std::floor(sirP);
            sirP2 += sHz * 1.007f * dt;
            sirP2 -= std::floor(sirP2);
            const float tri = std::fabs(sirP * 4 - 2) - 1 + 0.6f * (std::fabs(sirP2 * 4 - 2) - 1),
                        s = wailTop.lp(wail.bp(drive(tri * 1.6f)) * 1.1f + tri * 0.25f * si) * si * 0.20f *
                            (1 - 0.45f * in);
            sirL = s * (1 - 0.6f * spn);
            sirR = s * (1 + 0.6f * spn);
        }
        const float g = vol(tVol) * 0.46f, wide = 0.20f + 0.10f * vi;
        out[f * 2] = drive(((mid + crackL * 0.55f + bl * 0.25f + tyre * (1 - pan) + grind + churn + wetL + rL + aL +
                             dirt + wL + hL * wide) *
                                kCar +
                            nL * still * 3.6f + oL + sirL) *
                           g);
        out[f * 2 + 1] = drive(((mid + crackL * 0.55f + br * 0.25f + tyre * (1 + pan) + grind + churn + wetR + rR + aR +
                                 dirt * 0.94f + wR + hR * wide) *
                                    kCar +
                                nR * still * 3.6f + oR + sirR) *
                               g);
    }
}
