#include "sim/wear.hpp"
V3 Wear::place(int i, const CarSpec& s) {
    static constexpr float at[kDents][2] = {{-.80f, -1}, {0, -1},   {.80f, -1}, {-1, -.40f}, {-1, .40f},
                                            {1, -.40f},  {1, .40f}, {-.80f, 1}, {0, 1},      {.80f, 1}};
    return {at[i][0] * s.wide, .06f, at[i][1] * s.longHalf};
}
float Wear::step(const Car& c, float brake, float dt) {
    const float v = c.speed();
    // Rubber goes where it slides, a little where it rolls
    for (size_t i = 0; i < 4; ++i) {
        const Wheel& x = c.w[i];
        if (x.touching)
            tyre[i] = std::min(1.f, tyre[i] + dt * (std::min(20.f, x.slip > .8f ? std::hypot(x.slipX, x.slipY) : 0.f) *
                                                        std::min(2.f, x.load / 3300) * (x.road ? 1.f : .35f) / 3200 +
                                                    v / 500000));
    }
    const float work = brake * std::max(0.f, v - 1) * dt;
    brakes = std::min(1.f, brakes + work / 16000);
    heat = std::min(1.f, std::max(0.f, heat + work / 330 - heat * dt / 22));
    if (c.limiter > 0)
        engine = std::min(1.f, engine + dt / 1500);
    if (c.scrape > .3f)
        rust = std::min(1.f, rust + dt * c.scrape / 90);
    rust = std::min(1.f, rust + v * dt / 900000);
    // Coming down hard on one side knocks that wheel out of true
    const bool down = c.w[0].comp > c.s.travel + .035f || c.w[1].comp > c.s.travel + .035f;
    if (down && !landed)
        bend = std::clamp(bend + (c.w[1].comp > c.w[0].comp ? .07f : -.07f), -1.f, 1.f);
    landed = down;
    if (!known || c.blow.count == heard) {
        known = true;
        heard = c.blow.count;
        return 0;
    }
    heard = c.blow.count;
    const float hard = std::clamp((c.blow.speed - 3) / 22, 0.f, 1.f); // a nudge leaves nothing
    if (hard <= 0)
        return c.blow.speed;
    const V3 at = c.q.inv(c.blow.at - c.pos);
    for (int i = 0; i < kDents; ++i) {
        const V3 p = place(i, c.s);
        const float gap = std::hypot(p.x - at.x, p.z - at.z), near = std::exp(-gap * gap * 2.2f);
        dent[size_t(i)] = std::min(1.f, dent[size_t(i)] + hard * near * .85f);
    }
    const float front = smooth(-.35f, -.85f, at.z / c.s.longHalf), off = std::clamp(at.x / c.s.wide, -1.f, 1.f);
    engine = std::min(1.f, engine + front * hard * hard * .30f);
    bend = std::clamp(bend + off * front * hard * .45f, -1.f, 1.f);
    rust = std::min(1.f, rust + hard * .03f);
    return c.blow.speed;
}
float Wear::worst() const {
    return *std::max_element(dent.begin(), dent.end());
}
float Wear::dents() const {
    float sum = 0;
    for (float d : dent)
        sum += d;
    return std::min(1.f, sum / 4);
}
float Wear::all() const {
    float t = 0;
    for (float x : tyre)
        t += x / 4;
    return clamp01(.30f * dents() + .22f * engine + .14f * std::fabs(bend) + .12f * t + .10f * brakes + .12f * rust +
                   .25f * std::max({engine, dents(), rust}) * smooth(.5f, 1, std::max({engine, dents(), rust})));
}
const char* Wear::words() const {
    const float a = all();
    return a < .10f ? "Cared for" : a < .28f ? "Used" : a < .55f ? "Tired" : "Nearly done";
}
CarSpec worn(CarSpec s, const Wear& w, float wet) {
    for (size_t i = 0; i < 4; ++i)
        s.hold[i] *= 1 - w.tyre[i] * w.tyre[i] * (.15f + .14f * wet);
    s.brake *= (1 - .32f * w.brakes) * (1 - .35f * smooth(.60f, 1, w.heat));
    s.torque *= 1 - .38f * w.engine;
    s.pull = .012f * w.bend;
    return s;
}
