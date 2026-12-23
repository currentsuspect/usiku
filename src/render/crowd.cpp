#include "render/crowd.hpp"

#include "render/facades.hpp"

#include <array>
namespace {
const V3 cloth[] = {{.55f, .10f, .06f}, {.08f, .30f, .34f}, {.62f, .42f, .08f}, {.24f, .10f, .30f},
                    {.60f, .54f, .44f}, {.10f, .22f, .10f}, {.62f, .24f, .06f}};
} // namespace
Shape vehicle(Ride ride, int look) { // in its own space: x right, y up from the road, -z ahead
    Shape s;
    const Frame f;
    Builder put{s};
    auto limb = [&](V3 a, V3 b, float ra, float rb, V3 col, int n = 5) { put.tube(a, b, ra, rb, col, n); };
    const V3 body[] = {{.60f, .52f, .38f}, {.06f, .28f, .32f}, {.55f, .09f, .05f}, {.20f, .06f, .24f}},
             trim[] = {{.62f, .20f, .04f}, {.70f, .48f, .08f}, {.72f, .62f, .42f}, {.65f, .30f, .05f}};
    const V3 c = body[look & 3], t = trim[look & 3], glass{.012f, .014f, .020f}, black{.015f, .015f, .017f};
    auto wheel = [&](float x, float z, float r, float w) {
        limb({x - w, r, z}, {x + w, r, z}, r, r, black, 12);
        for (float e : {-1.f, 1.f}) {
            const unsigned v = unsigned(s.v.size());
            put.corner({x + w * e, r, z}, {e, 0, 0}, {.30f, .28f, .26f}, .5f);
            for (int i = 0; i <= 12; ++i) {
                const float q = 6.2831853f * float(i) / 12;
                put.corner({x + w * e, r + r * .62f * std::cos(q), z + r * .62f * std::sin(q)}, {e, 0, 0},
                           {.24f, .22f, .20f}, .5f);
            }
            for (unsigned i = 0; i < 12; ++i) {
                s.i.push_back(v);
                s.i.push_back(v + (e > 0 ? 1 + i : 2 + i));
                s.i.push_back(v + (e > 0 ? 2 + i : 1 + i));
            }
        }
    };
    auto loft = [&](std::vector<std::array<float, 5>> P,
                    V3 col) { // z, half width, foot, shoulder, top: a van with soft edges
        const unsigned v = unsigned(s.v.size());
        constexpr unsigned K = 10;
        for (auto& p : P) {
            const float q[K][2] = {{p[1] * .92f, p[2]},         {p[1], p[2] + .12f}, {p[1], p[3]},
                                   {p[1] * .93f, p[4] - .10f},  {p[1] * .80f, p[4]}, {-p[1] * .80f, p[4]},
                                   {-p[1] * .93f, p[4] - .10f}, {-p[1], p[3]},       {-p[1], p[2] + .12f},
                                   {-p[1] * .92f, p[2]}};
            for (auto& e : q)
                put.corner({e[0], e[1], p[0]}, {}, col, .5f);
        }
        const size_t i0 = s.i.size();
        for (unsigned i = 0; i + 1 < P.size(); ++i)
            for (unsigned j = 0; j + 1 < K; ++j)
                for (unsigned k : {0u, 1u, K + 1, 0u, K + 1, K})
                    s.i.push_back(v + i * K + j + k);
        for (unsigned j = 1; j + 1 < K; ++j) {
            for (unsigned k : {0u, j + 1, j})
                s.i.push_back(v + k);
            const unsigned e = v + unsigned(P.size() - 1) * K;
            for (unsigned k : {0u, j, j + 1})
                s.i.push_back(e + k);
        }
        for (size_t i = i0; i < s.i.size(); i += 3) {
            Vtx &a = s.v[s.i[i]], &b = s.v[s.i[i + 1]], &d = s.v[s.i[i + 2]];
            const V3 n = cross(b.p - a.p, d.p - a.p);
            a.n += n;
            b.n += n;
            d.n += n;
        }
        for (size_t i = v; i < s.v.size(); ++i)
            s.v[i].n = norm(s.v[i].n);
    };
    if (ride == Ride::Matatu) {
        loft({{-2.38f, .74f, .32f, .74f, .92f},
              {-2.25f, .85f, .26f, .84f, 1.08f},
              {-1.85f, .89f, .24f, 1.05f, 1.32f},
              {-1.15f, .90f, .24f, 1.25f, 2.02f},
              {-.85f, .90f, .24f, 1.3f, 2.10f},
              {1.9f, .90f, .24f, 1.3f, 2.12f},
              {2.28f, .87f, .28f, 1.2f, 2.02f},
              {2.36f, .82f, .34f, 1.0f, 1.86f}},
             c);
        put.face({.74f, 1.30f, -1.94f}, {-.74f, 1.30f, -1.94f}, {-.66f, 1.93f, -1.265f}, {.66f, 1.93f, -1.265f}, glass,
                 .5f);
        for (float e : {-1.f, 1.f}) {
            const float x = .907f * e;
            for (int i = 0; i < 4; ++i) {
                const float a = -1.05f + .80f * float(i), b = a + .70f;
                if (e > 0)
                    put.face({x, 1.28f, b}, {x, 1.28f, a}, {x - .05f * e, 1.80f, a}, {x - .05f * e, 1.80f, b}, glass,
                             .5f);
                else
                    put.face({x, 1.28f, a}, {x, 1.28f, b}, {x - .05f * e, 1.80f, b}, {x - .05f * e, 1.80f, a}, glass,
                             .5f);
            }
            // the whole flank is a painting; every matatu has its own
            const float u0 = .5f * float(look & 1), v0 = .5f * float((look >> 1) & 1);
            const V3 p0{x + .006f * e, .42f, -1.0f}, p1{x + .006f * e, .42f, 1.95f}, p2{x + .004f * e, 1.22f, 1.95f},
                p3{x + .004f * e, 1.22f, -1.0f};
            if (e > 0)
                put.face(p1, p0, p3, p2, {1.1f, 1.1f, 1.1f}, kind::wall(face::Murals), u0, v0, u0 + .5f, v0 + .28f);
            else
                put.face(p0, p1, p2, p3, {1.1f, 1.1f, 1.1f}, kind::wall(face::Murals), u0, v0, u0 + .5f, v0 + .28f);
        }

        put.face({.70f, 1.35f, 2.345f}, {.70f, 1.80f, 2.31f}, {-.70f, 1.80f, 2.31f}, {-.70f, 1.35f, 2.345f}, glass,
                 .5f);
        put.block(f, {-.62f, 2.10f, -1.0f}, {.62f, 2.30f, -.86f}, t * 1.4f, .9f);
        for (float x : {-.6f, .6f})
            put.block(f, {x - .03f, 2.12f, -.4f}, {x + .03f, 2.24f, 1.9f}, black);
        for (int i = 0; i < 3; ++i)
            put.block(f, {-.55f + .3f * float(i), 2.14f, -.1f + .6f * float(i)},
                      {-.05f + .25f * float(i), 2.45f + .1f * float(i), .6f + .55f * float(i)},
                      cloth[size_t(look + i) % 7] * .7f);
        put.block(f, {-.88f, .24f, -2.44f}, {.88f, .44f, -2.28f}, black);
        put.block(f, {-.88f, .28f, 2.3f}, {.88f, .46f, 2.42f}, black);
        for (float x : {-.78f, .78f})
            for (float z : {-1.5f, 1.45f})
                wheel(x, z, .33f, .12f);
        for (float x : {-.58f, .58f}) {
            put.block(f, {x - .14f, .66f, -2.42f}, {x + .14f, .80f, -2.30f}, {1.8f, 1.5f, 1.05f}, .9f);
            put.block(f, {x * 1.28f - .06f, .75f, 2.30f}, {x * 1.28f + .06f, 1.15f, 2.385f}, {1.1f, .03f, .02f}, .9f);
        }
    } else if (ride == Ride::Boda) {
        wheel(0, -.62f, .30f, .045f);
        wheel(0, .62f, .30f, .06f);
        limb({0, .32f, .62f}, {0, .62f, .1f}, .05f, .07f, black);
        limb({0, .32f, -.62f}, {0, .95f, -.42f}, .03f, .03f, {.3f, .28f, .26f});
        put.ball({0, .74f, -.18f}, {.15f, .14f, .27f}, t);
        put.block(f, {-.13f, .72f, .05f}, {.13f, .80f, .75f}, black);
        put.block(f, {-.12f, .34f, -.2f}, {.12f, .58f, .2f}, {.10f, .10f, .10f});
        limb({-.32f, .98f, -.38f}, {.32f, .98f, -.38f}, .018f, .018f, black);
        put.block(f, {-.08f, .78f, -.60f}, {.08f, .92f, -.50f}, {1.8f, 1.5f, 1.05f}, .9f);
        put.block(f, {-.06f, .62f, .78f}, {.06f, .69f, .83f}, {1.1f, .03f, .02f}, .9f);
        for (int r = 0; r < 1 + (look & 1); ++r) {
            const float z = .18f + .36f * float(r);
            const V3 q = cloth[size_t(look * 3 + r * 2) % 7];
            limb({0, .82f, z}, {0, 1.34f, z - .06f}, .15f, .17f, q, 7);
            put.ball({0, 1.56f, z - .08f}, {.13f, .14f, .14f}, r ? V3{.08f, .045f, .03f} : t);
            for (float e : {-1.f, 1.f}) {
                limb({e * .10f, .84f, z}, {e * .20f, .58f, z - .30f}, .075f, .06f, {.05f, .05f, .08f});
                limb({e * .20f, .58f, z - .30f}, {e * .17f, .30f, z - .10f}, .055f, .045f, {.05f, .05f, .08f});
                limb({e * .17f, 1.28f, z - .06f}, r ? V3{e * .12f, 1.05f, z - .30f} : V3{e * .30f, 1.0f, -.36f}, .05f,
                     .04f, q * .9f);
            }
        }
    } else if (ride == Ride::Lorry) {
        loft({{-3.6f, 1.05f, .5f, 1.3f, 1.5f},
              {-3.5f, 1.12f, .45f, 1.5f, 2.3f},
              {-2.9f, 1.14f, .45f, 1.6f, 2.55f},
              {-1.95f, 1.14f, .45f, 1.6f, 2.55f}},
             c);
        put.face({.95f, 1.55f, -3.57f}, {-.95f, 1.55f, -3.57f}, {-.9f, 2.2f, -3.50f}, {.9f, 2.2f, -3.50f}, glass, .5f);
        put.block(f, {-1.15f, .75f, -1.85f}, {1.15f, 1.0f, 3.6f}, black);
        for (float x : {-1.13f, 1.07f})
            put.block(f, {x, 1.0f, -1.85f}, {x + .06f, 1.75f, 3.6f}, t);
        put.block(f, {-1.13f, 1.0f, 3.52f}, {1.13f, 1.75f, 3.6f}, t); // sacks of tea under a net
        for (int i = 0; i < 12; ++i)
            put.ball({-.55f + 1.1f * float(i & 1), 1.75f + .15f * float((i / 2) % 2), -1.4f + .86f * float(i / 2)},
                     {.62f, .55f, .56f}, V3{.34f, .27f, .15f} * (i % 3 ? 1.f : .8f), 8, 5);
        for (float x : {-.95f, .95f})
            for (float z : {-2.8f, 1.6f, 2.6f})
                wheel(x, z, .48f, .16f);
        for (float x : {-.8f, .8f}) {
            put.block(f, {x - .15f, .85f, -3.68f}, {x + .15f, 1.02f, -3.56f}, {1.8f, 1.5f, 1.05f}, .9f);
            put.block(f, {x * 1.15f - .1f, .80f, 3.58f}, {x * 1.15f + .1f, .95f, 3.64f}, {1.1f, .03f, .02f}, .9f);
        }
    } else if (ride == Ride::Saloon) { // an old four-door with a rack, or a taxi with its yellow line
        loft({{-2.12f, .70f, .34f, .56f, .70f},
              {-2.02f, .80f, .26f, .66f, .84f},
              {-1.05f, .84f, .22f, .78f, .96f},
              {-.98f, .84f, .22f, .80f, 1.00f},
              {1.32f, .84f, .22f, .82f, 1.02f},
              {2.05f, .80f, .28f, .74f, .98f},
              {2.14f, .72f, .36f, .62f, .84f}},
             c);
        loft({{-1.0f, .70f, .93f, .95f, .98f},
              {-.32f, .66f, .93f, 1.12f, 1.42f},
              {.85f, .66f, .93f, 1.14f, 1.44f},
              {1.55f, .70f, .93f, .96f, 1.00f}},
             glass);
        put.block(f, {-.57f, 1.41f, -.28f}, {.57f, 1.455f, .86f}, c);
        for (float e : {-1.f, 1.f})
            for (float z : {-.30f, .32f, .88f})
                limb({e * .70f, .95f,
                      z + (z < 0     ? -.62f
                           : z > .8f ? .58f
                                     : 0)},
                     {e * .575f, 1.43f, z}, .035f, .035f, c);
        if (look & 1) {
            for (float e : {-1.f, 1.f})
                put.block(f, {e * .843f - .012f, .60f, -1.0f}, {e * .843f + .012f, .72f, 1.5f}, {.80f, .50f, .03f},
                          kind::Gloss);
            put.block(f, {-.2f, 1.46f, .1f}, {.2f, 1.60f, .24f}, {1.6f, 1.05f, .25f}, kind::Lit);
        } else {
            // Bundles of odd sizes in sacking and mustard: two even ones in red and teal looked like the police
            const V3 pack[] = {{.30f, .21f, .11f}, {.48f, .31f, .07f}, {.17f, .11f, .06f}};
            const float from[] = {-.46f, -.08f, .22f}, wide[] = {.35f, .27f, .24f}, tall[] = {.17f, .27f, .12f},
                        deep[] = {.62f, .40f, .72f};
            for (int i = 0; i < 3; ++i)
                put.block(f, {from[i], 1.46f, -.05f}, {from[i] + wide[i], 1.46f + tall[i], -.05f + deep[i]}, pack[i]);
        }
        put.block(f, {-.78f, .30f, -2.17f}, {.78f, .44f, -2.04f}, {.20f, .19f, .18f}, kind::Gloss);
        put.block(f, {-.76f, .32f, 2.04f}, {.76f, .46f, 2.19f}, {.20f, .19f, .18f}, kind::Gloss);
        for (float x : {-.76f, .76f})
            for (float z : {-1.32f, 1.28f})
                wheel(x, z, .30f, .10f);
        for (float x : {-.56f, .56f}) {
            put.block(f, {x - .14f, .56f, -2.13f}, {x + .14f, .69f, -2.05f}, {1.8f, 1.5f, 1.05f}, kind::Lit);
            put.block(f, {x * 1.1f - .13f, .60f, 2.08f}, {x * 1.1f + .13f, .72f, 2.155f}, {1.1f, .03f, .02f},
                      kind::Lit);
        }
    } else { // three wheels, a hood and a lot of confidence
        loft({{-1.30f, .20f, .30f, .62f, .80f},
              {-1.05f, .42f, .26f, .80f, 1.02f},
              {-.75f, .56f, .24f, .66f, .74f},
              {.25f, .62f, .24f, .62f, .70f},
              {1.25f, .62f, .26f, .78f, .92f}},
             c);
        put.face({.40f, 1.0f, -1.02f}, {-.40f, 1.0f, -1.02f}, {-.46f, 1.60f, -.72f}, {.46f, 1.60f, -.72f}, glass,
                 kind::Gloss);
        loft({{-.80f, .55f, 1.58f, 1.62f, 1.68f},
              {-.2f, .62f, 1.60f, 1.66f, 1.76f},
              {.9f, .62f, 1.56f, 1.64f, 1.74f},
              {1.27f, .60f, .88f, 1.40f, 1.58f}},
             t);
        for (float e : {-1.f, 1.f}) {
            limb({e * .44f, 1.0f, -1.0f}, {e * .50f, 1.62f, -.72f}, .025f, .025f, black);
            limb({e * .60f, .7f, .15f}, {e * .60f, 1.62f, .15f}, .025f, .025f, black);
            wheel(e * .55f, .85f, .24f, .06f);
        }
        wheel(0, -1.0f, .24f, .06f);
        put.block(f, {-.5f, .70f, .45f}, {.5f, .84f, 1.0f}, cloth[size_t(look) % 7] * .6f);
        limb({0, .75f, -.05f}, {0, 1.25f, -.1f}, .16f, .17f, cloth[size_t(look * 3 + 1) % 7], 7);
        put.ball({0, 1.44f, -.12f}, {.11f, .13f, .12f}, {.085f, .045f, .028f});
        put.block(f, {-.09f, .70f, -1.36f}, {.09f, .84f, -1.26f}, {1.8f, 1.5f, 1.05f}, kind::Lit);
        for (float x : {-.48f, .48f})
            put.block(f, {x - .08f, .56f, 1.24f}, {x + .08f, .66f, 1.29f}, {1.1f, .03f, .02f}, kind::Lit);
    }
    return s;
}
namespace {
/// Somebody with nothing to do but be here: standing about, going home, sitting outside a shop.
Stance idly(const Person& p, float T, Body& b, float joy, float fear) {
    Stance s = stanceOf(b, T, 0, 0);
    const int habit = int(p.seed * 5) % 4;
    if (p.pose == Person::Sits) {
        s.pelvis = {0, .50f, .02f};
        s.chest = {0, 1.00f, .02f + .02f * std::sin(T * .6f)};
        s.head = s.chest + V3{0, .19f, -.03f};
        for (int i = 0; i < 2; ++i) {
            const float e = i ? 1.f : -1.f;
            s.foot[i] = {e * .13f, kAnkle, -.44f - .05f * float(i)};
            s.toe[i] = 0;
            s.hand[i] = {e * .14f, .62f, -.30f};
        }
    } else if (p.pose == Person::Stands) {
        if (habit == 0) { // on the phone
            s.hand[1] = {.115f, 1.60f, -.05f};
            s.roll = -.14f;
        } else if (habit == 1) { // telling a story
            s.hand[0] = {-.22f + .08f * std::sin(T * 2.1f), 1.14f + .09f * std::sin(T * 2.9f), -.30f};
            s.hand[1] = {.24f + .06f * std::sin(T * 1.7f + 1), 1.10f + .10f * std::sin(T * 2.3f + 2), -.28f};
        } else if (habit == 2) { // arms folded
            s.hand[0] = {.13f, 1.14f, -.20f};
            s.hand[1] = {-.12f, 1.19f, -.22f};
        }
    }
    if (joy > 0)
        for (int i = 0; i < 2; ++i)
            s.hand[i] = mix(s.hand[i],
                            V3{(i ? 1.f : -1.f) * (.30f + .08f * std::sin(T * 11 + float(i) * 2)), 1.95f, -.06f}, joy);
    if (fear > 0) { // down, with both arms over the head
        Stance q = s;
        q.pelvis = {0, .42f, .10f};
        q.chest = {0, .84f, -.14f};
        q.head = {0, .96f, -.28f};
        q.nod = .7f;
        q.foot[0] = {-.13f, kAnkle, -.16f};
        q.foot[1] = {.13f, kAnkle, .14f};
        q.toe[1] = .9f;
        q.hand[0] = {-.07f, 1.08f, -.22f};
        q.hand[1] = {.07f, 1.10f, -.20f};
        s = mix(s, q, fear);
    }
    return s;
}
} // namespace
namespace {
int nameOf(const Person& p) { // a number that stays theirs when their square of land is built again
    return int(p.a.x * 8) * 73856093 ^ int(p.a.z * 8) * 19349663;
}
V3 homeOf(const Person& p, float time) {
    if (p.pose != Person::Walks)
        return p.a;
    const float u = std::fmod((time + p.seed) * 1.25f / len(p.b - p.a), 2.f);
    return mix(p.a, p.b, u < 1 ? u : 2 - u);
}
} // namespace
V3 placeOf(const Person& p, float time, const Dodge& dodge) {
    const Dodge::Step* s = dodge.of(nameOf(p));
    return homeOf(p, time) + (s ? s->off : V3{});
}
void drawPeople(const World& world, const std::vector<const Person*>& people, const View& view, V3 player, float slide,
                float time, const Alarm& alarm, float rain, Dodge& dodge, const std::vector<Dodge::Threat>& cars,
                float dt, Shape& s) {
    Builder put{s};
    for (const Person* who : people) {
        const Person& p = *who;
        const float T = time + p.seed;
        Body b;
        b.pos = p.a;
        b.face = p.face;
        b.look = int(p.seed * 91);
        if (p.pose == Person::Walks) {
            constexpr float kPace = 1.25f;
            const float L = len(p.b - p.a), u = std::fmod(T * kPace / L, 2.f), k = u < 1 ? u : 2 - u;
            const V3 d = norm((p.b - p.a) * (u < 1 ? 1.f : -1.f));
            b.pos = mix(p.a, p.b, k);
            b.vel = d * kPace;
            b.pace = kPace;
            b.stride = std::fmod(T * kPace / (.95f + .36f * kPace), 1.f);
            b.face = std::atan2(-d.x, -d.z);
        }
        const Dodge::Step* leap = nullptr;
        if (len(b.pos - player) < 90) { // seen or not: they are there when you turn round
            b.pos = dodge.step(nameOf(p), b.pos, cars, dt);
            leap = dodge.of(nameOf(p));
        }
        const V3 to = player - b.pos;
        const float far = len(b.pos - view.eye), dc = len(to);
        if (far > 130 || !view.sees(b.pos + V3{0, 1, 0}, 1.3f))
            continue;
        // They turn to look as you come by, throw their arms up if you come by sideways, and get down when it is loud
        if (dc < 26 && p.pose == Person::Stands)
            b.face = std::atan2(-to.x, -to.z);
        const float joy = dc < 45 ? smooth(.15f, .4f, slide) : 0,
                    scared = len(alarm.at - b.pos) < 55 ? smooth(0, .35f, alarm.age - .04f * std::fmod(p.seed, 5.f)) *
                                                              smooth(9, 7.5f, alarm.age)
                                                        : 0;
        float fright = 0;
        if (leap) {
            b.pos.y = world.height(b.pos.x, b.pos.z);
            const float v = len(leap->vel);
            b.vel = leap->vel;
            b.pace = v;
            b.face = v > .8f ? std::atan2(-leap->vel.x, -leap->vel.z) : std::atan2(-to.x, -to.z);
            b.stride = std::fmod(T * (v > 2 ? 2.6f : .8f), 1.f);
            fright = smooth(2, 5, v) * .8f;
        }
        if (scared > 0)
            b.vel = {}, b.pace *= 1 - scared;
        b.pos.y += joy * std::fabs(std::sin(T * 9)) * .14f;
        Look l = passer(p.seed);
        l.tall *= p.scale;
        if (p.pose == Person::Sits) {
            const Frame f{p.a, b.right(), {0, 1, 0}, -b.forward()};
            for (float e : {-1.f, 1.f})
                for (float q : {-.12f, .20f})
                    put.block(f, {e * .17f - .018f, 0, q}, {e * .17f + .018f, .40f, q + .036f}, {.10f, .055f, .03f});
            put.block(f, {-.21f, .40f, -.15f}, {.21f, .44f, .26f}, {.42f, .10f, .06f});
        }
        Stance pose = idly(p, T, b, std::max(joy, fright), scared);
        const float open = smooth(.12f, .40f, rain - .15f * std::fmod(p.seed * 3.1f, 1.f)) * (1 - scared);
        if (open > 0 && std::fmod(p.seed * 7.7f, 1.f) < .72f) { // most people here own an umbrella
            const bool low = p.pose == Person::Sits;
            pose.hand[1] = mix(pose.hand[1], V3{.17f, low ? 1.02f : 1.24f, -.22f}, open);
            pose.fist = std::max(pose.fist, open);
            const float tall = l.tall, up = (low ? 1.62f : 2.06f) * tall, sway = .03f * std::sin(T * 1.7f);
            const Frame f{b.pos, b.right(), {0, 1, 0}, -b.forward()};
            const V3 hold = f(.17f * tall, pose.hand[1].y * tall, -.22f * tall), top = f(.09f + sway, up, -.10f),
                     c = passer(p.seed + 3.3f).main * 1.15f;
            put.tube(hold - V3{0, .10f, 0}, top, .011f, .009f, {.05f, .045f, .045f}, 4);
            const int n = far < 17 ? 8 : 5;
            const float r = .56f * open + .05f;
            for (int i = 0; i < n; ++i) { // eight ribs, every second panel a shade darker
                const float a0 = 6.2831853f * float(i) / float(n), a1 = 6.2831853f * float(i + 1) / float(n);
                const V3 e0 = top + V3{std::cos(a0) * r, -.20f * open, std::sin(a0) * r},
                         e1 = top + V3{std::cos(a1) * r, -.20f * open, std::sin(a1) * r},
                         m0 = top + V3{std::cos(a0) * r * .55f, -.05f, std::sin(a0) * r * .55f},
                         m1 = top + V3{std::cos(a1) * r * .55f, -.05f, std::sin(a1) * r * .55f};
                const V3 k = c * (i & 1 ? .78f : 1.f);
                put.triangle(top + V3{0, .03f, 0}, m0, m1, k);
                put.triangle(m0, e0, e1, k);
                put.triangle(m0, e1, m1, k);
            }
        }
        drawFigure(s, b.pos, b.face, pose, l, far < 6 ? Close::Near : far < 17 ? Close::Mid : Close::Far);
    }
}
/// Things to pick up. Small ones turn slowly and float a hand above the ground, so they are found in the dark.
void drawProps(const std::vector<Prop>& props, float time, Shape& s) {
    Builder put{s};
    for (const Prop& p : props) {
        const float a = p.kind == Prop::Crate ? p.turn : p.turn + time * 1.6f;
        Frame f{p.pos, {std::cos(a), 0, -std::sin(a)}, {0, 1, 0}, {std::sin(a), 0, std::cos(a)}};
        if (p.kind == Prop::Crate) {
            drawCrate(s, f);
            continue;
        }
        f.o.y += .28f + .05f * std::sin(time * 2.4f + p.turn) - .28f * std::exp(-p.age * 6);
        if (p.kind == Prop::Cash) {
            for (int i = 0; i < 3; ++i)
                put.block(f, {-.09f, .022f * float(i), -.045f}, {.09f, .022f * float(i) + .018f, .045f},
                          {.10f, .30f, .16f});
            put.block(f, {-.022f, -.002f, -.047f}, {.022f, .068f, .047f}, {.85f, .55f, .16f}, kind::Lit);
        } else if (p.kind == Prop::Tape) { // bigger than life, or nobody would ever find one
            const V3 shell{.72f, .16f, .30f}, paper{.80f, .74f, .62f}, dark{.02f, .018f, .022f};
            f.o.y += .22f;
            put.block(f, {-.24f, 0, -.035f}, {.24f, .30f, .035f}, shell);
            for (float e : {-1.f, 1.f}) {
                const Frame g{f.o, f.x * e, f.y, f.z * e};
                put.block(g, {-.205f, .10f, .035f}, {.205f, .27f, .039f}, paper, kind::Lit);
                put.block(g, {-.14f, .13f, .039f}, {.14f, .215f, .042f}, dark);
                for (float r : {-.08f, .08f})
                    put.tube(g(r, .172f, .042f), g(r, .172f, .048f), .030f, .030f, paper, 8);
            }
        } else {
            put.block(f, {-.07f, 0, -.05f}, {.07f, .085f, .05f}, {.30f, .11f, .04f});
            put.block(f, {-.072f, .05f, -.052f}, {.072f, .062f, .052f}, {.95f, .60f, .20f}, kind::Lit);
        }
    }
}
void drawBirds(V3 eye, float time, Shape& s) {
    Builder put{s};
    for (int g = 0; g < 3; ++g) { // cranes going home, three lines of them, always somewhere above you
        const V3 home{std::round(eye.x / 900) * 900, eye.y, std::round(eye.z / 900) * 900};
        const float a = time * (.018f + .004f * float(g)) + 2.1f * float(g);
        const V3 m{home.x + 330 * std::cos(a), home.y + 100 + 14 * float(g), home.z + 380 * std::sin(a)},
            d = norm({-330 * std::sin(a), 0, 380 * std::cos(a)}), sd{-d.z, 0, d.x};
        for (int i = 0; i < 9; ++i) {
            const float row = float((i + 1) / 2), e = i & 1 ? 1.f : -1.f, T = time * 5.2f - row * .6f + float(i);
            const V3 o = m - d * (row * 4.4f) + sd * (e * row * 3.8f) + V3{0, std::sin(time * .8f + float(i)) * .6f, 0};
            const float fl = std::sin(T) * .75f;
            const V3 c{.035f, .030f, .045f};
            auto tri = [&](V3 p, V3 q, V3 r2) { put.triangle(p, q, r2, c); };
            tri(o + d * 1.5f, o - sd * .12f - d * .2f, o + sd * .12f - d * .2f);
            tri(o - d * 1.2f, o - sd * .15f + d * .2f, o + sd * .15f + d * .2f);
            for (float w : {-1.f, 1.f}) {
                const V3 el = o + sd * (w * .85f) + V3{0, fl * .55f, 0} + d * .15f,
                         tip = o + sd * (w * 1.75f) + V3{0, fl * 1.15f - .1f, 0} - d * .25f;
                tri(o + d * .35f, el, o - d * .35f);
                tri(el, tip, o - d * .3f + sd * (w * .5f));
            }
        }
    }
}
