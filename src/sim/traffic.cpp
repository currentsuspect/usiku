#include "sim/traffic.hpp"
void Traffic::fill(const Track& t, int count, int clear) {
    all.clear();
    const float n = float(t.pts.size());
    unsigned r = 9173;
    auto rnd = [&] {
        r = r * 1664525u + 1013904223u;
        return float((r >> 8) & 0xffff) / 65535.f;
    };
    for (int i = 0; i < count; ++i) {
        Mover m;
        const float k = rnd();
        m.kind = k < .55f ? 0 : k < .82f ? 1 : 2;
        m.look = int(rnd() * 4);
        m.dir = i & 1 ? 1.f : -1.f;
        m.s = std::fmod(float(clear) + 90 + (n - 150) * (float(i) + .6f * rnd()) / float(count), n);
        if (m.kind == 1)
            m.half = .35f, m.longHalf = 1.0f, m.mass = 220;
        if (m.kind == 2)
            m.half = 1.15f, m.longHalf = 3.6f, m.mass = 7000;
        m.cruise = (m.kind == 0 ? 17 : m.kind == 1 ? 13 : 12) + 3 * rnd();
        m.v = m.cruise;
        m.lane = (m.kind == 1 ? 3.5f : 2.35f) * -m.dir;
        all.push_back(m);
    } // lane: metres right of the middle, seen in the road's own direction; they keep left
}
void Traffic::step(const Track& t, Car& c, float dt) {
    const float n = float(t.pts.size());
    hit = std::max(0.f, hit - dt * 5);
    int hh = c.hint;
    const Ground me = t.ground(c.pos.x, c.pos.z, hh);
    const float myV = dot(c.vel, t.at(hh).dir);
    for (auto& m : all) {
        // Look ahead: bends, the village, the one in front, you
        const int at = int(m.s);
        float want = m.cruise;
        for (int k = 0; k < 24; k += 4) {
            const float cu = std::fabs(t.at(at + int(m.dir) * k).curve);
            want = std::min(want, std::sqrt(3.6f / std::max(cu, 1e-3f)));
        }
        if (t.village[size_t(((at % int(n)) + int(n)) % int(n))] > .3f)
            want = std::min(want, 9.f);
        auto gapTo = [&](float s) {
            float d = (s - m.s) * m.dir;
            d -= n * std::round(d / n);
            return d * Track::kStep;
        };
        for (auto& o : all)
            if (&o != &m && o.dir == m.dir) {
                const float g = gapTo(o.s) - o.longHalf - m.longHalf;
                if (g > -3 && g < 6 + m.v * 1.4f)
                    want = std::min(want, std::max(0.f, o.v + (g - 5) * .5f));
            }
        const float g = gapTo(me.along) - 2.2f - m.longHalf, mine = myV * m.dir;
        const bool inWay = std::fabs(me.lateral - m.lane) < m.half + 1.3f;
        m.calm -= dt;
        if (inWay && g > -2 && g < 8 + (m.v - mine) * 2.2f) {
            want = std::min(want, std::max(0.f, mine + (g - 4) * .45f));
            if (m.v - mine > 5 && m.calm <= 0) {
                m.horn = m.kind == 1 ? .28f : .55f;
                m.calm = 9;
            }
        }
        if (g > 0 && g < 45 && mine < -12 && std::fabs(me.lateral - m.lane) < 2.6f && m.calm <= 0) {
            m.horn = .8f;
            m.calm = 9;
        } // you, in their lane, coming at them
        const float a = std::clamp((want - m.v) * 1.5f, -8.f, m.kind == 2 ? 1.1f : 2.2f);
        m.brake = a < -.8f ? 1 : std::max(0.f, m.brake - dt * 4);
        m.v = std::max(0.f, m.v + a * dt);
        m.horn = std::max(0.f, m.horn - dt);
        // A knock throws them off line; they gather it up again
        m.offV += (-m.off * 5 - m.offV * 2.6f) * dt;
        m.off += m.offV * dt;
        m.yawV += (-m.yaw * 12 - m.yawV * 3) * dt;
        m.yaw += m.yawV * dt;
        m.s += m.dir * m.v * dt / Track::kStep;
        m.s = std::fmod(m.s + n, n);
        m.turn += m.v / .33f * dt;
        const int i = int(m.s);
        const float f = m.s - float(i);
        const RoadPoint &p = t.at(i), &q = t.at(i + 1);
        const V3 rt = norm(mix(p.right, q.right, f)), d = norm(mix(p.dir, q.dir, f)) * m.dir;
        const V3 was = m.pos;
        m.pos = mix(p.p, q.p, f) + rt * (m.lane + m.off);
        m.up = norm(cross(rt, d) * m.dir);
        m.fwd = norm(d * std::cos(m.yaw) + cross(d, m.up) * std::sin(m.yaw));
        m.vel = len(m.pos - was) < 3 ? (m.pos - was) * (1 / dt) : V3{};
        // Contact, as two boxes seen from above
        const V3 dl = c.pos - m.pos;
        if (std::fabs(dl.x) + std::fabs(dl.z) > 9 || std::fabs(dl.y) > 3)
            continue;
        const V3 ms = norm(cross(m.fwd, m.up));
        const float co = std::fabs(dot(c.fwd(), m.fwd)), si = std::sqrt(std::max(0.f, 1 - co * co)),
                    hx = m.half + .90f * co + 2.05f * si, hz = m.longHalf + 2.05f * co + .90f * si, x = dot(dl, ms),
                    z = dot(dl, m.fwd), px = hx - std::fabs(x), pz = hz - std::fabs(z);
        if (px <= 0 || pz <= 0)
            continue;
        const bool sideHit = px < pz * .8f;
        const V3 nn = sideHit ? ms * (x < 0 ? -1.f : 1.f) : m.fwd * (z < 0 ? -1.f : 1.f);
        c.pos += nn * (std::min(px, pz) * .35f);
        const float vn = dot(c.vel - m.vel, nn);
        if (vn >= 0)
            continue;
        const float jj = -1.18f * vn / (1 / c.s.mass + 1 / m.mass);
        c.vel += nn * (jj / c.s.mass);
        const V3 kick = nn * (-jj / m.mass);
        const float arm = std::clamp(sideHit ? -z : x, -2.f, 2.f);
        c.om += c.up() * (std::clamp(jj * arm / c.s.iy * (sideHit ? .25f : -.25f) * (x < 0 ? -1.f : 1.f), -2.2f, 2.2f));
        m.offV += dot(kick, rt);
        m.v = std::clamp(m.v + dot(kick, d), 0.f, 45.f);
        m.yawV += std::clamp(arm * jj / m.mass * .5f, -4.f, 4.f);
        hit = std::max(hit, std::min(1.f, -vn / 11));
        hitAt = c.pos - nn * .95f;
        if (m.calm < 2) {
            m.horn = .7f;
            m.calm = 3;
        }
    }
}
