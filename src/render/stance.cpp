#include "render/stance.hpp"
Stance mix(const Stance& a, const Stance& b, float k) {
    Stance s;
    s.pelvis = mix(a.pelvis, b.pelvis, k);
    s.chest = mix(a.chest, b.chest, k);
    s.head = mix(a.head, b.head, k);
    s.hips = mix(a.hips, b.hips, k);
    s.shoulders = mix(a.shoulders, b.shoulders, k);
    s.gaze = mix(a.gaze, b.gaze, k);
    s.nod = mix(a.nod, b.nod, k);
    s.roll = mix(a.roll, b.roll, k);
    for (int i = 0; i < 2; ++i) {
        s.hand[i] = mix(a.hand[i], b.hand[i], k);
        s.foot[i] = mix(a.foot[i], b.foot[i], k);
        s.toe[i] = mix(a.toe[i], b.toe[i], k);
        s.out[i] = mix(a.out[i], b.out[i], k);
    }
    s.fist = mix(a.fist, b.fist, k);
    s.elbows = mix(a.elbows, b.elbows, k);
    s.tip = mix(a.tip, b.tip, k);
    s.over = b.tip > .01f ? b.over : a.over;
    s.drop = mix(a.drop, b.drop, k);
    s.fore = mix(a.fore, b.fore, k);
    s.palm = mix(a.palm, b.palm, k);
    s.jaw = mix(a.jaw, b.jaw, k);
    s.lids = mix(a.lids, b.lids, k);
    s.brows = mix(a.brows, b.brows, k);
    return s;
}
V3 bend(V3 a, V3& b, float la, float lb, V3 pole) {
    V3 d = b - a;
    float l = len(d);
    const float most = (la + lb) * .998f, least = std::fabs(la - lb) + .02f;
    if (l > most || l < least) {
        const float want = std::clamp(l, least, most);
        d = l > 1e-4f ? d * (want / l) : V3{0, -want, 0};
        b = a + d;
        l = want;
    }
    const V3 n = d * (1 / l);
    V3 p = pole - n * dot(pole, n);
    p = len(p) > 1e-3f ? norm(p) : norm(cross(n, {1, 0, 0}));
    const float along = (la * la - lb * lb + l * l) / (2 * l);
    return a + n * along + p * std::sqrt(std::max(0.f, la * la - along * along));
}
namespace {
constexpr float kPi = 3.14159265f;
float hump(float x) { // 0 at both ends, 1 in the middle
    return x <= 0 || x >= 1 ? 0 : std::sin(x * kPi);
}
/// A foot through the air: leaves and lands with something of the ground's speed, so it reaches, then draws back.
float carried(float from, float to, float leaves, float lands, float q) {
    const float a = q * q, c = a * q;
    return (2 * c - 3 * a + 1) * from + (c - 2 * a + q) * leaves + (3 * a - 2 * c) * to + (c - a) * lands;
}
/// Standing and going: the feet hold the ground they are put down on, everything above follows from that. The numbers
/// are what is measured on people: a walk rolls from heel to toe over a nearly straight leg, a run falls from one bent
/// leg to the other and has both feet off the ground in between.
Stance going(const Body& b, float time) {
    Stance s;
    const V3 r = b.right(), f = b.forward(), flat{b.vel.x, 0, b.vel.z};
    const float v = b.pace, moving = smooth(.1f, .9f, v), run = smooth(2.0f, 3.0f, v), fast = smooth(3, 6.2f, v),
                along = dot(flat, f);
    V3 dir{dot(flat, r), 0, -along};
    dir = len(dir) > .05f ? norm(dir) : V3{0, 0, -1};
    const float back = along < -.3f * len(flat) ? -1.f : 1.f, ahead = std::fabs(dir.z);
    const float cycle = .95f + .36f * v, duty = mix(mix(.63f, .58f, smooth(1, 2, v)), mix(.36f, .25f, fast), run),
                reach = duty * cycle * .5f,
                // less in front of you than behind, and the faster the more so
        shift = mix(.03f, .15f, run) * ahead * (back > 0 ? 1.f : 0.f);
    const float breath = std::sin(time * 1.9f), rest = 1 - moving;
    for (int i = 0; i < 2; ++i) {
        const float e = i ? 1.f : -1.f, off = mix(.95f, 1.15f, run); // off: how steep the foot is when it leaves
        float p = b.stride + (i ? .5f : 0);
        p -= std::floor(p);
        float at, lift, toe;
        if (p < duty) {
            const float q = p / duty;
            at = reach * (1 - 2 * q) - shift;
            toe = -mix(.32f, .08f, run) * smooth(.16f, 0, q) + off * smooth(mix(.52f, .45f, run), 1, q);
            lift = .135f * std::sin(std::max(0.f, toe)); // it turns about the ball, so the heel has to come up
        } else {
            const float q = (p - duty) / (1 - duty), pull = -2 * reach * (1 - duty) / duty;
            at = carried(-reach - shift, reach - shift, pull * .35f, pull * mix(.30f, .22f, run), q);
            const float leave = .135f * std::sin(off) * (1 - smooth(0, mix(.75f, .6f, run), q));
            lift = leave + mix(.050f * hump(std::pow(q, .55f)) + .022f * hump((q - .45f) * 1.8f),
                               mix(.27f, .43f, fast) * hump(std::pow(q, .72f)), run);
            toe = mix(off, -mix(.32f, .08f, run), smooth(mix(0.f, .25f, run), .92f, q));
        }
        s.foot[i] = V3{e * mix(.115f, mix(.075f, .055f, run), moving), kAnkle, .02f} + dir * (back * at * moving) +
                    V3{0, lift * moving, 0} + V3{0, 0, rest * (i ? .06f : -.05f)};
        s.toe[i] = toe * moving * back;
        s.out[i] = mix(.24f, mix(.10f, .04f, run), moving);
    }
    // Highest over the standing leg when walking, lowest there when running; and always over the foot that carries
    const float turn = 2 * kPi * b.stride, over = turn - duty * kPi, twice = std::cos(2 * over);
    const float lean = (mix(.035f, .06f + .10f * fast, run) * (back > 0 ? 1.f : -.4f) - b.push.z * .022f) * moving,
                // into a turn the whole body tips over its feet, a little; it does not fold at the waist
        side = mix(.04f, .15f, fast) * std::tanh(b.push.x / 9) * moving;
    s.pelvis = {-mix(.024f, .012f, run) * std::cos(over) * moving + .018f * std::sin(time * .55f) * rest + side * .90f,
                .999f - mix(.020f, .048f, run) * moving - side * side * .45f + twice * moving * mix(.022f, -.028f, run),
                0};
    const float swing = std::cos(turn) * moving * ahead;
    s.hips = -mix(.09f, .15f, run) * swing;
    s.shoulders = mix(.10f, .20f, run) * swing; // against the hips
    s.chest = s.pelvis + V3{side * .47f, .470f + .006f * breath * rest, -std::sin(lean) * .50f};
    s.head = s.chest + V3{-side * .02f - (s.pelvis.x - side * .90f) * .5f, .180f, -.015f - lean * .06f};
    s.nod = -lean * .25f + .02f * std::sin(time * .8f) * rest;
    s.roll = side * .25f;
    s.gaze = .22f * std::sin(time * .37f + b.look) * std::sin(time * .21f) * rest;
    for (int i = 0; i < 2; ++i) {
        const float e = i ? 1.f : -1.f, sw = std::cos(turn) * e * back; // each arm goes with the other side's leg
        // Arms hang and swing from the shoulder, and the elbow closes as they come forward
        const float upper = mix(-.08f + .36f * sw * std::min(1.f, v / 1.3f), -.42f + mix(.50f, .78f, fast) * sw, run),
                    elbow = mix(.30f + .16f * sw, mix(1.50f, 1.62f, fast) + .22f * sw, run),
                    in = mix(.030f, -.035f - .055f * sw, run);
        const V3 joint = swung({e * .158f, -.072f, 0}, s.shoulders),
                 arm{e * in, -kUpper * std::cos(upper) - kFore * std::cos(upper + elbow),
                     -kUpper * std::sin(upper) - kFore * std::sin(upper + elbow)};
        const V3 calm{e * (.235f + .010f * breath), .83f, -.045f};
        s.hand[i] = mix(calm, s.chest + joint + arm, moving);
    }
    s.elbows = mix(.30f, mix(.16f, .24f, run), moving);
    s.fist = .35f + .4f * run;
    if (!b.grounded && b.air > .05f) { // off the ground
        const float k = smooth(.05f, .2f, b.air);
        s.foot[0] = mix(s.foot[0], {-.11f, .30f, -.18f}, k);
        s.foot[1] = mix(s.foot[1], {.11f, .16f, .20f}, k);
        s.toe[1] = mix(s.toe[1], .8f, k);
        s.hand[0] = mix(s.hand[0], {-.42f, 1.18f, -.12f}, k);
        s.hand[1] = mix(s.hand[1], {.42f, 1.10f, .06f}, k);
    }
    return s;
}
/// Goes back a little, snaps out, stays, and returns without hurry.
float thrown(float t, const Blow& k) {
    const float a = k.hits * .22f, b = k.hits;
    if (t < a)
        return -.30f * std::sin(t / a * kPi * .5f);
    if (t < b) {
        const float q = (t - a) / (b - a);
        return mix(-.30f, 1, q * q * (3 - 2 * q));
    }
    return smooth(k.ends, b + .05f, t);
}
} // namespace
void Steps::hold(const Body& b, V3 where, float face, Stance& s, float dt) {
    const float moving = smooth(.1f, .9f, b.pace);
    const bool stands = b.grounded && b.standing() && !b.busy();
    for (int i = 0; i < 2; ++i) {
        const float e = i ? -1.f : 1.f;
        const V3 home = where + swung(s.foot[i], face);
        const float toe = face + e * s.out[i];
        if (!known || !stands || moving > .97f || len(home - at[i]) > .9f) { // walking sees to its own feet
            at[i] = home, toes[i] = toe, t[i] = 1;
            continue;
        }
        const float off = std::hypot(home.x - at[i].x, home.z - at[i].z),
                    askew = std::fabs(std::remainder(toe - toes[i], 2 * kPi));
        if (t[i] >= 1 && t[1 - i] >= 1 && (off > .13f || askew > .45f)) {
            const V3 other = where + swung(s.foot[1 - i], face);
            if (i == 1 ||
                off >= std::hypot(other.x - at[1].x, other.z - at[1].z)) // the one that is further out goes first
                t[i] = 0, from[i] = at[i], was[i] = toes[i];
        }
        float up = 0;
        if (t[i] < 1) {
            t[i] = std::min(1.f, t[i] + dt * (4.6f + 5 * off));
            const float k = smooth(.08f, .92f, t[i]);
            at[i] = mix(from[i], home, k);
            toes[i] = was[i] + std::remainder(toe - was[i], 2 * kPi) * k;
            up = .075f * std::sin(t[i] * kPi);
        }
        const V3 held = swung(at[i] - where, -face);
        s.foot[i] = mix(V3{held.x, s.foot[i].y + up, held.z}, s.foot[i], moving);
        s.out[i] = mix(std::clamp(std::remainder(toes[i] - face, 2 * kPi) * e, -.9f, 1.2f), s.out[i], moving);
    }
    known = true;
}
/// The things hands and feet find to do. `s`: standing about, as a start.
Stance idling(Habit h, Stance s, float time) {
    const float slow = std::sin(time * .7f), breath = std::sin(time * 1.9f) * .006f;
    s.fist = .3f;
    if (h == Habit::Lean) { // against the car behind, arms folded, one foot over the other
        s.pelvis = {0, .87f, .10f};
        s.chest = {0, 1.38f + breath, .13f};
        s.head = {0, 1.57f + breath, .09f};
        s.foot[0] = {-.07f, kAnkle, -.27f};
        s.foot[1] = {-.17f, kAnkle, -.33f};
        s.toe[1] = .2f;
        s.hand[0] = {.13f, 1.17f + breath, -.13f};
        s.hand[1] = {-.12f, 1.13f + breath, -.15f};
        s.elbows = .2f;
        s.gaze = .55f * slow;
    } else if (h == Habit::Call) { // on the phone, weight on one leg, the other hand explaining
        s.pelvis.x += .035f;
        s.hand[1] = {.115f, 1.565f, -.035f};
        s.hand[0] = {-.24f + .05f * std::sin(time * 1.7f), 1.10f + .09f * std::sin(time * 2.3f), -.27f};
        s.roll = .13f;
        s.gaze = .35f * slow;
        s.nod += .05f * std::sin(time * 2.9f);
        s.foot[0] = s.foot[0] + V3{-.05f, 0, -.10f};
    } else if (h == Habit::Write) { // both thumbs
        s.hand[0] = {-.045f, 1.17f, -.29f};
        s.hand[1] = {.045f, 1.17f, -.29f};
        s.nod += .50f;
        s.head = s.head + V3{0, -.012f, -.035f};
        s.elbows = .25f;
    } else if (h == Habit::Stretch) { // a long drive, or a long night
        const float up = smooth(-.25f, .75f, std::sin(time * .9f));
        s.hand[0] = mix(V3{-.20f, .98f, .10f}, V3{-.13f, 1.98f, .03f}, up);
        s.hand[1] = mix(V3{.20f, .98f, .10f}, V3{.13f, 1.98f, .03f}, up);
        s.chest.z += .05f * up;
        s.nod -= .28f * up;
        s.toe[0] = s.toe[1] = .35f * up;
        s.pelvis.y += .02f * up;
        s.elbows = .9f;
    } else if (h == Habit::Lace) { // down on one knee
        s.pelvis = {0, .46f, .02f};
        s.chest = {0, .88f, -.20f};
        s.head = {0, 1.03f, -.32f};
        s.foot[0] = {-.11f, kAnkle, -.30f};
        s.foot[1] = {.12f, kAnkle + .05f, .30f};
        s.toe[0] = 0, s.toe[1] = 1.0f;
        const float tug = .025f * std::sin(time * 5);
        s.hand[0] = {-.15f - tug, .20f, -.36f};
        s.hand[1] = {-.05f + tug, .20f, -.36f};
        s.nod += .45f;
        s.fist = .8f;
    }
    return s;
}
V3 giving(float age) { // up from her side, held out, and back once they have gone
    const float out = smooth(1.05f, 1.85f, age) * smooth(kDrops + 1.35f, kDrops + .45f, age);
    return mix(V3{.235f, .88f, -.06f}, V3{.02f, 1.235f, -.50f}, out);
}
V3 taking(float age) { // a palm under it, a small dip as the weight lands, then in close, to look at what it is
    const float out = smooth(1.6f, 2.35f, age), home = smooth(kDrops + .70f, kDrops + 1.45f, age),
                dip = age > kCaught ? std::exp(-(age - kCaught) * 9) * std::sin((age - kCaught) * 26) : 0;
    const V3 held = mix(V3{.235f, .84f, -.05f}, V3{.03f, 1.07f, -.45f}, out);
    return mix(held, V3{.13f, 1.12f, -.27f}, home) + V3{0, -.030f * dip, 0};
}
/// Hands that belong to what is being said. `s`: standing about; `v`: how far the mouth is open, which the hands
/// follow.
Stance speaking(Say how, Stance s, float time, float age, float v) {
    if (how == Say::None)
        return s;
    const float slow = std::sin(time * .9f), beat = std::sin(age * 5.2f) * smooth(0, .4f, v),
                breath = std::sin(time * 1.9f) * .005f;
    s.gaze *= .25f; // the eyes are on whoever it is
    s.fist = .15f;
    s.pelvis.x += .022f * slow;
    s.nod += .035f * beat;
    s.brows = .25f * v;
    auto hands = [&](V3 l, V3 r) { s.hand[0] = l + V3{0, breath, 0}, s.hand[1] = r + V3{0, breath, 0}; };
    if (how == Say::Tell) { // one hand does the explaining
        hands({-.235f, .88f, -.10f}, {.21f + .03f * slow, 1.12f + .055f * beat, -.33f - .02f * beat});
    } else if (how == Say::Point) { // there. No, there
        hands({-.235f, .86f, -.08f}, {.46f, 1.30f + .02f * beat, -.36f});
        s.gaze = -.55f * hump(clamp01(age / 1.5f));
        s.shoulders -= .14f;
        s.fist = .55f;
    } else if (how == Say::Shrug) {
        const float up = .5f + .5f * smooth(1.3f, .5f, age);
        hands({-.36f, 1.02f + .10f * up, -.28f}, {.36f, 1.02f + .10f * up, -.28f});
        s.head.y -= .018f * up;
        s.roll = .13f * up;
        s.brows = .8f * up;
    } else if (how == Say::Give) {
        const float out = smooth(1.05f, 1.85f, age) * smooth(kDrops + 1.35f, kDrops + .45f, age);
        hands({-.235f, .86f, -.06f}, giving(age));
        s.chest.z -= .06f * out;
        s.head.z -= .04f * out;
        s.fist = age < kDrops ? .85f : mix(.85f, .1f, smooth(kDrops, kDrops + .10f, age)); // two fingers, then none
        s.nod += .22f * out;
    } else if (how == Say::Take) {
        const float out = smooth(1.6f, 2.35f, age) * smooth(kDrops + 1.55f, kDrops + .75f, age);
        hands({-.235f, .84f, -.05f}, taking(age));
        s.palm = smooth(1.6f, 2.2f, age) * smooth(kDrops + 1.25f, kDrops + .75f, age);
        s.chest.z -= .05f * out;
        s.fist = smooth(kCaught + .02f, kGrips, age) * .95f;
        s.nod += .30f * out;
    } else if (how == Say::Fold) { // arms crossed: this has been waiting to be said
        hands({.135f, 1.20f, -.205f}, {-.125f, 1.13f, -.235f});
        s.elbows = .9f;
        s.fore = 1.25f;
        s.chest.z += .02f;
        s.fist = .3f;
    } else if (how == Say::Hips) {
        hands({-.205f, .985f, -.03f}, {.205f, .985f, -.03f});
        s.elbows = 1.1f;
        s.fist = .8f;
        s.roll = .05f * slow;
    } else if (how == Say::Laugh) {
        const float ha = std::fabs(std::sin(age * 9)) * smooth(1.6f, .2f, age);
        hands({-.10f, 1.10f, -.24f}, {.25f, .95f, -.16f});
        s.nod -= .20f * smooth(1.9f, .3f, age);
        s.chest.y += .014f * ha, s.head.y += .018f * ha;
        s.brows = .7f;
        v = std::max(v, .8f * ha);
    } else if (how == Say::Listen) { // now and then: yes, go on
        const float yes = hump(std::fmod(age, 3.1f) / .7f);
        s.nod += .11f * yes;
        s.roll = .07f * std::sin(time * .35f);
    }
    s.jaw = v;
    return s;
}
Stance stanceOf(const Body& b, float time, float tense, float bent) {
    Stance s = going(b, time);
    const float up = std::asin(std::clamp(b.wish.look.y, -.9f, .9f)), moving = smooth(.1f, .9f, b.pace);
    // A little spread and low when there is trouble about
    if (b.carrying)
        s.elbows = .45f;
    if (const float k = std::max(b.guard, tense * (b.arm == Arm::Fists ? .55f : .2f)); k > .01f && b.standing()) {
        const float bounce = .012f * std::sin(time * 9) * (1 - moving);
        s.pelvis.y -= .095f * k - bounce;
        s.chest = s.chest + V3{0, -.055f * k + bounce, -.07f * k};
        s.head = s.head + V3{0, -.075f * k + bounce, -.09f * k};
        const float still = (1 - moving) * k;
        s.foot[0] = s.foot[0] + V3{-.05f, 0, -.17f} * still;
        s.foot[1] = s.foot[1] + V3{.07f, 0, .19f} * still;
        s.toe[1] += .35f * still;
        s.out[1] += .5f * still;
        s.hips = mix(s.hips, -.35f, still);
        s.shoulders = mix(s.shoulders, -.45f, k * .8f);
        if (b.arm == Arm::Fists) {
            const float sway = .02f * std::sin(time * 4.3f);
            const V3 open[2] = {{-.13f, 1.30f + sway, -.44f}, {.13f, 1.26f - sway, -.27f}},
                     shut[2] = {{-.075f, 1.47f, -.33f}, {.085f, 1.45f, -.25f}};
            for (int i = 0; i < 2; ++i) {
                const V3 to = mix(open[i], shut[i], b.guard);
                s.hand[i] = mix(s.hand[i], to + V3{0, b.recoil * -.03f, b.recoil * .07f}, std::min(1.f, k * 1.6f));
            }
            s.elbows = mix(s.elbows, .45f, k);
            s.fist = mix(s.fist, 1, k);
            s.nod += .16f * k;
        }
    }
    if (b.arm == Arm::Pistol) {
        const V3 low = mix(V3{.25f, .84f, -.10f}, s.hand[1], .6f * moving);
        const float kick = b.recoil * b.recoil, y = 1.44f + std::tan(up) * .60f;
        s.hand[1] = mix(low, {.055f, y + kick * .085f, -.58f + kick * .10f}, smooth(0, 1, b.aim));
        s.hand[0] = mix(s.hand[0], {.012f, y - .035f + kick * .07f, -.545f + kick * .09f}, smooth(.25f, 1, b.aim));
        s.shoulders = mix(s.shoulders, -.12f, b.aim);
        s.nod = mix(s.nod, -up * .6f + .05f, b.aim);
        s.chest = s.chest + V3{0, 0, kick * .025f};
        s.fist = 1;
    } else if (b.arm == Arm::Shotgun) {
        const float kick = b.recoil * b.recoil, y = 1.36f, dy = std::tan(up), aim = smooth(0, 1, b.aim);
        const float sway = .03f * std::sin(6.2831853f * b.stride) * moving;
        s.hand[1] = mix(V3{.19f + sway, 1.00f, -.17f}, {.14f, y + dy * .30f + kick * .05f, -.27f + kick * .12f}, aim);
        s.hand[0] =
            mix(V3{-.10f + sway, 1.17f, -.36f}, {.03f, y + dy * .62f + .02f + kick * .09f, -.60f + kick * .12f}, aim);
        // The left hand works the slide after each one
        const float since = b.recoil < .5f && b.recoil > 0 ? hump(1 - b.recoil * 2) : 0;
        s.hand[0].z += .13f * since;
        s.shoulders = mix(s.shoulders, -.42f, aim);
        s.nod = mix(s.nod, -up * .6f + .08f, aim);
        s.roll = -.14f * aim;
        s.chest = s.chest + V3{0, 0, kick * .06f};
        s.fist = 1;
    }
    if (b.carrying) {
        s.hand[0] = {-.235f, 1.06f, -.36f};
        s.hand[1] = {.235f, 1.06f, -.36f};
        s.chest = s.chest + V3{0, 0, .055f};
        s.head = s.head + V3{0, 0, .04f};
        s.shoulders *= .3f;
        s.fist = .4f;
    }
    if (b.settled > 0)
        s = mix(s, idling(b.habit, s, time), smooth(0, 1, b.settled));
    if (b.sayAge < .5f || b.say != Say::None)
        s = mix(speaking(b.sayWas, s, time, 9, 0), speaking(b.say, s, time, b.sayAge, b.voice),
                smooth(0, .42f, b.sayAge));
    const float blink = std::fmod(time + float(b.look) * .77f, 3.9f);
    s.lids = blink < .15f ? hump(blink / .15f) : 0;
    if (bent > 0) { // folded up to fit through a door
        Stance q = s;
        q.elbows = .45f;
        q.pelvis = {0, .52f, .06f};
        q.chest = {0, .98f, -.12f};
        q.head = {0, 1.15f, -.20f};
        q.foot[0] = {-.12f, kAnkle, -.30f};
        q.foot[1] = {.12f, kAnkle, -.26f};
        q.hand[0] = {-.24f, .86f, -.40f};
        q.hand[1] = {.30f, .92f, -.36f};
        s = mix(s, q, smooth(0, 1, bent));
    }
    const float t = b.t;
    switch (b.act) {
    case Act::Jab:
    case Act::Cross:
    case Act::Hook:
    case Act::Kick:
    case Act::Charge: {
        const Blow& k = blow(b.act);
        const float slow = b.side == 0 ? 1 : 2.6f, at = t < k.hits * slow ? t / slow : t - k.hits * (slow - 1);
        const float x = thrown(at, k), on = smooth(0, k.hits * .4f, at) * smooth(k.ends, k.ends - .12f, at),
                    go = std::max(0.f, x);
        Stance q = s;
        q.elbows = .45f;
        q.pelvis = {0, .87f, -.06f - .12f * go};
        q.chest = q.pelvis + V3{0, .49f, -.10f - .10f * go};
        q.head = q.chest + V3{0, .18f, -.05f};
        q.nod = .12f;
        q.fist = 1;
        q.foot[0] = {-.14f, kAnkle, -.26f - .16f * go};
        q.foot[1] = {.17f, kAnkle, .26f};
        q.toe[1] = .5f + .3f * go;
        // The hand that rests stays by the chin, wherever the chest goes: any nearer the shoulder and the arm folds up
        q.hand[0] = q.chest + V3{-.09f, .06f, -.26f};
        q.hand[1] = q.chest + V3{.09f, .04f, -.26f};
        if (b.act == Act::Jab) {
            q.hips = -.30f - .15f * x;
            q.shoulders = -.35f - .55f * x;
            q.hand[0] = {mix(-.13f, .01f, go), mix(1.40f, 1.50f, go), mix(q.chest.z - .24f, -.86f, go)};
        } else if (b.act == Act::Cross) { // starts at the back heel
            q.hips = -.35f + .95f * x;
            q.shoulders = -.45f + 1.25f * x;
            q.hand[1] = {mix(.17f, .0f, go), mix(1.36f, 1.50f, go), mix(q.chest.z - .18f, -.84f, go)};
            q.toe[1] = .5f + .6f * go;
            q.out[1] = .1f - .7f * go;
        } else if (b.act == Act::Hook) { // round the side, with the whole back behind it
            const float a = mix(1.50f, -.25f, clamp01((x + .3f) / 1.3f));
            q.hips = .55f - 1.15f * x;
            q.shoulders = .75f - 1.65f * x;
            q.hand[0] = {-std::sin(a) * .56f, 1.44f + .05f * go, -std::cos(a) * .56f - .12f * go};
            q.pelvis.y -= .03f;
        } else if (b.act == Act::Kick) {
            const float knee = smooth(0, k.hits * .7f, at) * smooth(k.ends, k.hits + .12f, at),
                        out = smooth(k.hits * .55f, k.hits, at) * smooth(k.hits + .24f, k.hits + .06f, at);
            q.pelvis = {-.05f, .91f, .02f - .10f * out};
            q.chest = q.pelvis + V3{0, .49f, .05f + .17f * out};
            q.head = q.chest + V3{0, .19f, -.05f};
            q.foot[0] = {-.09f, kAnkle, .02f};
            q.foot[1] = mix(mix(V3{.17f, kAnkle, .26f}, V3{.10f, .62f, -.16f}, knee), V3{.02f, 1.04f, -.92f}, out);
            q.toe[1] = mix(.5f, -1.15f, std::max(knee * .6f, out));
            q.out[0] = .5f;
            q.hips = .40f * out;
            q.shoulders = -.35f;
            q.hand[0] = {-.32f, 1.30f, -.20f};
            q.hand[1] = {.40f, 1.12f, .16f};
        } else { // shoulder first
            for (int i = 0; i < 2; ++i)
                q.foot[i] = s.foot[i], q.toe[i] = s.toe[i];
            q.pelvis = {0, .84f, 0};
            q.chest = {0, 1.27f, -.24f - .08f * go};
            q.head = {-.06f, 1.44f, -.31f - .08f * go};
            q.shoulders = 1.0f;
            q.hips = .35f;
            q.hand[1] = {.05f, 1.22f, -.42f};
            q.hand[0] = {-.16f, 1.05f, -.18f};
        }
        s = mix(s, q, on);
        break;
    }
    case Act::Dodge: {
        const float k = smooth(0, .08f, t) * smooth(.40f, .24f, t);
        Stance q = s;
        q.elbows = .45f;
        const V3 d = norm(V3{dot(b.vel, b.right()), 0, -dot(b.vel, b.forward())});
        q.pelvis = {0, .70f, 0};
        q.chest = V3{0, 1.13f, -.14f} + d * .16f;
        q.head = q.chest + V3{0, .16f, -.09f} + d * .05f;
        q.foot[0] = V3{-.17f, kAnkle, -.10f} - d * .16f;
        q.foot[1] = V3{.17f, kAnkle, .12f} - d * .16f;
        q.hand[0] = {-.14f, 1.18f, -.42f};
        q.hand[1] = {.16f, 1.14f, -.34f};
        s = mix(s, q, k);
        break;
    }
    case Act::Flinch:
    case Act::Stagger: {
        const bool big = b.act == Act::Stagger;
        const float ends = big ? (b.side == 0 ? .42f : .95f) : .24f,
                    k = smooth(0, .045f, t) * smooth(ends, .10f, t) * (big ? 1.f : .7f);
        const V3 d{dot(b.thrown, b.right()), 0,
                   -dot(b.thrown, b.forward())}; // the head goes with the blow, the hips after it
        const float sway = big ? std::sin(t * 13) * .06f * smooth(ends, 0, t) : 0;
        Stance q = s;
        q.elbows = .45f;
        q.pelvis = V3{sway, .85f, 0} + d * .02f;
        q.chest = V3{sway * .4f, 1.33f, 0} + d * .19f;
        q.head = V3{-sway, 1.48f, 0} + d * .34f;
        q.nod = -.55f * d.z;
        q.roll = .5f * d.x;
        q.gaze = .55f * (d.x > 0 ? -1.f : 1.f) * (big ? 1.f : .4f);
        q.shoulders = s.shoulders + (big ? .55f : .25f);
        q.foot[0] = V3{-.17f, kAnkle, -.06f} + d * .05f;
        q.foot[1] = V3{.16f, kAnkle + .05f * hump(t * 3), .05f} + d * .26f;
        q.hand[0] = {-.36f, 1.20f + sway, -.30f};
        q.hand[1] = {.40f, 1.12f - sway, -.18f};
        q.fist = .1f;
        s = mix(s, q, k);
        break;
    }
    case Act::Fall:
    case Act::Lie:
    case Act::Rise: {
        // Thrown off the feet: arms go wide, the back lands first, then the head
        Stance q = s;
        q.elbows = .45f;
        const V3 d{dot(b.thrown, b.right()), 0, -dot(b.thrown, b.forward())};
        const bool faceUp = d.z > -.2f;
        const float slack = b.act == Act::Fall ? 1 - smooth(0, .5f, t) * .6f : .4f;
        q.pelvis = {0, .92f, 0};
        q.chest = {0, 1.42f, .02f};
        q.head = {.02f, 1.61f, faceUp ? .02f : -.02f};
        q.gaze = .5f;
        q.nod = b.act == Act::Fall ? .5f : 0;
        q.hips = .15f;
        q.shoulders = -.1f;
        q.foot[0] = {-.20f, .13f + .22f * slack, faceUp ? -.20f - .1f * slack : .06f};
        q.foot[1] = {.15f, .06f + .10f * slack, faceUp ? -.03f - .2f * slack : .10f};
        q.hand[0] = {-.52f - .1f * slack, 1.28f + .3f * slack, faceUp ? -.02f - .3f * slack : -.05f};
        q.hand[1] = {.44f, .98f + .5f * slack, faceUp ? -.04f - .3f * slack : -.05f};
        q.toe[0] = q.toe[1] = .5f;
        q.fist = .15f;
        q.over = len(V3{b.thrown.x, 0, b.thrown.z}) > .1f ? norm(V3{b.thrown.x, 0, b.thrown.z}) : -b.forward();
        const float down = b.act == Act::Fall ? smooth(0, .46f, t) : 1;
        q.tip = 1.52f * down;
        q.drop = .80f * down * down;
        if (b.act == Act::Fall)
            s = mix(s, q, smooth(0, .12f, t)), s.tip = q.tip, s.drop = q.drop, s.over = q.over;
        else if (b.act == Act::Lie)
            s = q;
        else { // over a hand and a knee, not like a plank
            const float all = b.side == 0 ? .55f : .8f, k = t / all;
            Stance low = s;
            low.pelvis = {0, .52f, .04f};
            low.chest = {.05f, .92f, -.24f};
            low.head = {.05f, 1.06f, -.38f};
            low.nod = .3f;
            low.foot[0] = {-.13f, kAnkle, -.22f};
            low.foot[1] = {.15f, kAnkle, .32f};
            low.toe[1] = 1.1f;
            low.hand[1] = {.30f, .30f, -.36f};
            low.hand[0] = {-.18f, .66f, -.34f};
            low.over = q.over;
            s = k < .5f ? mix(q, low, smooth(0, .5f, k)) : mix(low, s, smooth(.5f, 1, k));
            s.over = q.over;
        }
        break;
    }
    case Act::Lift: {
        const float k = smooth(0, .24f, t) * smooth(.62f, .32f, t);
        Stance q = s;
        q.elbows = .45f;
        q.pelvis = {0, .56f, .16f};
        q.chest = {0, .94f, -.18f};
        q.head = {0, 1.08f, -.32f};
        q.nod = .5f;
        q.foot[0] = {-.18f, kAnkle, -.10f};
        q.foot[1] = {.18f, kAnkle, .10f};
        q.toe[1] = .5f;
        q.hand[0] = {-.235f, .30f, -.46f};
        q.hand[1] = {.235f, .30f, -.46f};
        s = mix(s, q, k);
        break;
    }
    case Act::Reload: {
        const float all = info(b.arm).reload, k = clamp01(t / std::max(.1f, all)),
                    on = smooth(0, .12f, k) * smooth(1, .88f, k);
        const V3 held = b.arm == Arm::Pistol ? V3{.10f, 1.24f, -.40f} : V3{.17f, 1.08f, -.22f},
                 belt{-.17f, .96f, -.06f},
                 load = held + (b.arm == Arm::Pistol ? V3{-.02f, -.09f, .02f} : V3{-.10f, .04f, -.16f});
        float to = b.arm == Arm::Pistol ? smooth(.30f, .52f, k) - smooth(.78f, .9f, k)
                                        : .5f - .5f * std::cos(k * 6.2831853f * 4); // one shell at a time
        s.hand[1] = mix(s.hand[1], held, on);
        s.hand[0] = mix(s.hand[0], mix(belt, load, clamp01(to)), on);
        s.nod += .28f * on;
        break;
    }
    case Act::Free:
        break;
    }
    return s;
}
Heed heed(float face, V3 to, bool walking) {
    const float gap = len(to), off = std::remainder(std::atan2(-to.x, -to.z) - face, 6.2831853f),
                aside = std::fabs(off);
    if (walking) { // a look on the way past
        const float seen = smooth(24, 13, gap) * smooth(2.1f, 1.2f, aside);
        return {face, std::clamp(off, -1.f, 1.f) * seen};
    }
    const float seen = smooth(3.05f, 2.2f, aside), head = off * smooth(34, 24, gap) * seen,
                body = off * smooth(26, 13, gap) * seen;
    return {face + body, std::clamp(head - body, -.95f, .95f)};
}
Stance idly(float seed, Idle how, float T, const Body& b, float joy, float fear, float wave) {
    Stance s = stanceOf(b, T, 0, 0);
    const int habit = int(seed * 5) % kHabits;
    if (how == Idle::Sits) {
        s.pelvis = {0, .50f, .02f};
        s.chest = {0, 1.00f, .02f + .02f * std::sin(T * .6f)};
        s.head = s.chest + V3{0, .19f, -.03f};
        for (int i = 0; i < 2; ++i) {
            const float e = i ? 1.f : -1.f;
            s.foot[i] = {e * .13f, kAnkle, -.44f - .05f * float(i)};
            s.toe[i] = 0;
            s.hand[i] = {e * .14f, .62f, -.30f};
        }
    } else if (how == Idle::Stands) {
        if (habit == 0) { // on the phone
            s.hand[1] = {.125f, 1.49f, -.100f};
            s.elbows = .45f, s.fore = 1.0f; // the elbow in front, not out to the side
            s.roll = -.14f;
        } else if (habit == 1) { // telling a story
            s.hand[0] = {-.22f + .08f * std::sin(T * 2.1f), 1.14f + .09f * std::sin(T * 2.9f), -.30f};
            s.hand[1] = {.24f + .06f * std::sin(T * 1.7f + 1), 1.10f + .10f * std::sin(T * 2.3f + 2), -.28f};
        } else if (habit == 2) { // arms folded
            s.hand[0] = {.055f, 1.13f, -.185f};
            s.hand[1] = {-.045f, 1.19f, -.215f};
        } else if (habit == 3) { // reading something on it, thumb going, and looking up now and then
            const float up = smooth(.86f, .92f, std::sin(T * .31f));
            s.hand[1] = {.07f, 1.13f + .006f * std::sin(T * 7) * (1 - up), -.30f};
            s.nod = mix(.42f, s.nod, up);
        } else if (habit == 4) { // waiting for somebody: hands on the hips, from one leg to the other
            const float w = .045f * std::tanh(2.5f * std::sin(T * .23f));
            s.pelvis.x += w, s.chest.x += w * .55f, s.head.x += w * .5f;
            for (int i = 0; i < 2; ++i)
                s.hand[i] = {(i ? 1.f : -1.f) * .185f + w, 1.02f, .02f};
            s.elbows = .95f;
        }
    }
    if (wave > 0) { // up over the head and from side to side, all from the elbow
        s.hand[1] = mix(s.hand[1], V3{.30f + .13f * std::sin(T * 8.5f), 1.80f, -.10f}, wave);
        s.fist *= 1 - wave;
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
