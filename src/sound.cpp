#include "sound.hpp"
#include "car.hpp"
using namespace asnd;
void Hear::from(const Car& c, float foot) {
    auto set = [](std::atomic<float>& a, float v) { a.store(v, std::memory_order_relaxed); };
    set(rpm, c.rpm); set(load, c.load); set(throttle, foot); set(boost, c.boost); set(cut, c.limiter > 0 ? 1.f : 0.f); set(speed, c.speed()); set(shift, c.shifting > 0 ? 1.f : 0.f);
    auto slide = [&](int i) { const Wheel& w = c.w[i]; return w.touching && w.road ? smooth(0.85f, 2.2f, w.slip) * std::min(1.4f, w.load / 3300) * smooth(1.5f, 6, std::hypot(w.slipX, w.slipY)) : 0.f; };
    set(slideF, (slide(0) + slide(1)) / 2); set(slideR, (slide(2) + slide(3)) / 2); set(side, std::clamp(c.drift() * 1.5f, -1.f, 1.f)); float r = 0; for (auto& w : c.w) r += w.touching && !w.road ? 0.25f : 0; set(rough, r);
}
CarSound::CarSound(float rate) : R(rate) {
    for (auto& d : header) d.size(int(R * 0.02f)); for (auto& d : echo) d.size(int(R * 0.12f)); pipe.size(int(R * 0.03f));
    rpm.time(0.012f, R); load.time(0.02f, R); thr.time(0.008f, R); boost.time(0.05f, R); speed.time(0.05f, R); sf.time(0.035f, R); sr.time(0.035f, R); side.time(0.1f, R); rough.time(0.05f, R); cut.time(0.004f, R); inside.time(0.15f, R); vol.time(0.05f, R); rpm.y = 900;
    headLp[0].set(6200, 0.6f, R); headLp[1].set(5800, 0.6f, R); pipeLp.set(2600, 0.6f, R); body.set(165, 1.1f, R); boom.set(82, 1.6f, R); tick.set(5200, 0.8f, R); roadLp.set(240, 0.6f, R); grav.set(1500, 0.7f, R); rumble.set(60, 0.8f, R);
}
void CarSound::render(const Hear& h, float* out, int frames) {
    auto get = [](const std::atomic<float>& a) { return a.load(std::memory_order_relaxed); };
    const float tRpm = get(h.rpm), tLoad = get(h.load), tThr = get(h.throttle), tBoost = get(h.boost), tSpeed = get(h.speed), tF = get(h.slideF), tR = get(h.slideR), tSide = get(h.side), tRough = get(h.rough), tCut = get(h.cut), tIn = get(h.inside), tVol = get(h.volume), tShift = get(h.shift);
    // Lifting off with the turbo spinning lets the pressure out.
    if (wasThr > 0.5f && tThr < 0.35f && boost.y > 0.42f && blowAge > 0.25f) { blowAge = 0; blowSize = boost.y; } wasThr = tThr;
    if (tShift > 0.5f && wasShift < 0.5f) shiftAge = 0; wasShift = tShift;
    static constexpr float kSize[6] = {1.00f, 0.93f, 1.05f, 0.96f, 1.07f, 0.91f}, kLate[6] = {0, 0.006f, -0.004f, 0.003f, -0.006f, 0.005f}; // no two cylinders are quite alike
    for (int f = 0; f < frames; ++f) {
        const float dt = 1 / R; wobble += (n4() - wobble) * 0.0006f; const float e = rpm(tRpm) * (1 + wobble * 0.05f * (1 - clamp01((rpm.y - 900) / 2500))), ld = load(tLoad), th = thr(tThr), bo = boost(tBoost), sp = speed(tSpeed), cu = cut(tCut), v01 = clamp01((e - 900) / 6400), in = inside(tIn);
        // --- firing: six times every two turns
        cycle += e / 120 * dt; if (cycle >= 1) { cycle -= 1; last = -1; }
        const int k = std::min(5, int(cycle * 6)); if (k != last && cycle * 6 - float(k) >= 0.02f + kLate[k] * 3) {
            last = k; Fire& c = cyl[size_t(k)]; const float over = (1 - clamp01(th * 5)) * smooth(2600, 4600, e); // lifted off at revs: rich, lazy burning
            c.age = 0; c.size = kSize[k] * (0.20f + 0.80f * ld) * (1 - 0.92f * cu) * (1 + 0.07f * n1()) * (over > 0.5f ? 0.55f + 0.5f * n1() : 1); c.tau = (0.00105f - 0.00050f * v01) * (1 + 0.04f * float(k & 1)); c.dirt = 0.16f + 0.34f * ld + 0.35f * over;
            if ((over > 0.3f && n1.unit() < 0.028f * over) || (cu > 0.5f && n1.unit() < 0.22f)) { popAge = -0.002f * n1.unit(); popSize = 0.5f + 0.9f * n1.unit(); }
        }
        float bank[2] = {0, 0}, breathe = 0;
        for (int i = 0; i < 6; ++i) { Fire& c = cyl[size_t(i)]; const float x = c.age / c.tau; c.age += dt; if (x > 14) continue; const float p = x * std::exp(1 - x) * c.size; const float suck = std::exp(-0.30f * (x - 7) * (x - 7)); bank[i & 1] += p * (1 + c.dirt * n1()) - 0.22f * suck * c.size; breathe += p; }
        // --- headers: each three share a pipe, open at the far end, so the pulse comes back upside down
        float sum = 0; for (int b = 0; b < 2; ++b) { const float len2 = R * (b ? 0.00196f : 0.00183f), back = headLp[size_t(b)].lp(header[size_t(b)].get(len2)); const float y = bank[b] - 0.50f * back; header[size_t(b)].put(y); sum += y; }
        float pop = 0; popAge += dt; if (popAge > 0 && popAge < 0.09f) pop = popSize * std::exp(-popAge * 75) * (n2() * 0.8f + std::sin(2 * kPi * 95 * popAge) * 1.2f);
        const float down = pipeLp.lp(pipe.get(R * 0.0097f)); const float tail = sum * 0.55f + pop * 1.5f - 0.40f * down; pipe.put(tail);
        // --- muffler: opens up with throttle and revs; two resonances give it a chest
        if ((f & 15) == 0) { muffle.set(620 + 5200 * ld * (0.25f + 0.75f * v01) + 1100 * v01, 0.8f, R); sing.set(620 + 900 * v01, 1.1f, R); intake.set(330 + 900 * v01, 1.6f, R); wind.set(420 + sp * 9, 0.55f, R); blow.set(2600 * std::exp(-std::min(blowAge, 1.f) * 3.2f) + 700, 1.2f, R);
            for (int i = 0; i < 4; ++i) { chirp[size_t(i & 1)] += (n3() - chirp[size_t(i & 1)]) * 0.02f; const float s = i < 2 ? sf.y : sr.y, base[4] = {905, 1430, 720, 1165}; squeal[size_t(i)].set(base[i] * (0.86f + 0.16f * std::min(1.2f, s) + 0.12f * chirp[size_t(i & 1)]) + sp * 1.5f, 11 + 6 * s, R); } }
        const float t0 = drive(tail * (0.9f + 0.9f * ld)); float eng = (muffle.lp(t0) + sing.bp(t0) * (0.5f + 1.1f * v01) * (0.4f + 0.6f * ld)) * 0.80f + body.bp(t0) * 0.45f * (1 - 0.7f * v01) + boom.bp(t0) * 0.6f * (1 - 0.8f * v01); eng = dc(eng);
        // --- the front of the car
        const float suckN = intake.bp(n1() * (0.10f + breathe * 0.55f)) * th * (0.4f + 0.6f * v01) * (0.5f + 0.5f * in), valve = tick.bp(n2()) * breathe * 0.05f * (0.4f + 0.6f * v01);
        const float spool = bo * (0.35f + 0.65f * v01); const float tur = (turbo(2300 + 6900 * spool, R) + 0.5f * turbo2(2300 * 1.502f + 6900 * 1.502f * spool, R)) * spool * spool * 0.018f + n2() * spool * 0.004f;
        blowAge += dt; flutter = blowAge < 0.6f ? 0.55f + 0.45f * std::sin(2 * kPi * (30 - 18 * blowAge) * blowAge) : 0; const float bov = blowAge < 0.6f ? blow.bp(n3()) * blowSize * std::exp(-blowAge * 6.5f) * std::min(1.f, blowAge * 400) * flutter * 0.55f : 0;
        const float gear = whine(sp * 23 + e * 0.02f, R) * 0.010f * smooth(8, 40, sp) * (0.3f + 0.7f * ld); shiftAge += dt; const float clunk = shiftAge < 0.12f ? std::sin(2 * kPi * 74 * shiftAge) * std::exp(-shiftAge * 55) * 0.22f + (shiftAge < 0.01f ? n2() * 0.05f : 0) : 0;
        // --- tyres: rubber sticking and letting go, a narrow voice that wavers, plus the breath of it
        const float a = sf(tF), b = sr(tR), nz = n4(); const float front = (squeal[0].bp(nz) + 0.6f * squeal[1].bp(nz)) * a * 1.25f + nz * a * 0.012f, rear = (squeal[2].bp(nz) + 0.6f * squeal[3].bp(nz)) * b * 1.45f + nz * b * 0.016f;
        const float s01 = clamp01(sp / 60), ro = rough(tRough); const float road = roadLp.lp(n3()) * (0.55f * std::sqrt(s01)) * (1 - 0.4f * in), air = wind.bp(n2()) * s01 * s01 * 0.34f; const float dirt = ro > 0.01f ? (grav.bp(n1()) * (0.35f + 0.8f * std::max(0.f, n4() - 0.55f) * 2) + rumble.lp(n3()) * 2.2f) * ro * clamp01(sp / 18) * 0.55f : 0;
        // --- place it: the exhaust in the middle, the tyres lean to the side that's sliding, the hills answer quietly
        const float mid = eng * (1.05f - 0.25f * in) + (suckN * 0.8f + valve) * (0.6f + 0.9f * in) + tur + bov + gear + clunk + pop * 0.12f, tyre = drive(front + rear) * 0.42f, pan = side(tSide) * 0.45f;
        echo[0].put(mid * 0.5f + tyre * 0.6f); echo[1].put(mid * 0.5f + tyre * 0.6f); const float l2 = echo[0].get(R * 0.031f) * 0.10f + echo[0].get(R * 0.083f) * 0.05f, r2 = echo[1].get(R * 0.037f) * 0.10f + echo[1].get(R * 0.097f) * 0.05f;
        const float g = vol(tVol) * 0.44f, amb = road + dirt; out[f * 2] = drive((mid + tyre * (1 - pan) + amb + air * (1 + 0.2f * wobble) + l2) * g); out[f * 2 + 1] = drive((mid + tyre * (1 + pan) + amb * 0.94f + air + r2) * g);
    }
}
