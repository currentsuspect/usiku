#pragma once
#include "sim/folk.hpp"
/// Where every joint of a body is, in its own space: x right, y up, z behind, metres, feet at 0.
/// Hands and feet are chosen; elbows and knees follow from them.
struct Stance {
    V3 pelvis{0, .92f, 0}, chest{0, 1.43f, 0}, head{0, 1.62f, 0}; // chest: the pit of the neck
    float hips = 0, shoulders = 0, gaze = 0, nod = 0, roll = 0;   // turned left by, radians; roll: head to the side
    V3 hand[2], foot[2];                                          // 0 left, 1 right. foot: the ankle
    float toe[2] = {}, out[2] = {.12f, .12f};                     // toe: heel up; out: feet turned outward
    float elbows = .45f;                                          // how far out they point
    float fist = 0;                                               // 0 open .. 1 closed
    float tip = 0;                                                // how far the whole body has gone over
    V3 over{0, 0, 1};                                             // and which way, in the world
    float drop = 0;                                               // how much lower it is, once it has
    float fore = 0, palm = 0;           // elbows brought in front of the body; the right palm turned up
    float jaw = 0, lids = 0, brows = 0; // the mouth open, the eyes shut, the brows up: 0..1
};
constexpr float kAnkle = .085f, kThigh = .45f, kShin = .43f, kUpper = .285f, kFore = .265f;
Stance mix(const Stance& a, const Stance& b, float k);
/// How this body stands right now. `tense`: there is trouble about; `bent`: getting in or out of a car.
Stance stanceOf(const Body& b, float time, float tense, float bent);
/// Standing still, a foot stays on its own bit of street. Turn, and the feet come round after you one at a time.
struct Steps {
    V3 at[2], from[2]; // in the world, the ankles
    float toes[2] = {}, was[2] = {}, t[2] = {1, 1};
    bool known = false;
    void hold(const Body& b, V3 where, float face, Stance& s, float dt);
};
/// Turned left by `a`, seen from above.
/// Something small going from one hand to another: where the giver's hand is and the taker's, so many seconds in. It is
/// let go at kDrops and caught at kCaught.
constexpr float kDrops = 2.85f, kCaught = kDrops + .15f, kGrips = kDrops + .40f;
V3 giving(float age);
V3 taking(float age);
inline V3 swung(V3 v, float a) {
    const float c = std::cos(a), s = std::sin(a);
    return {v.x * c + v.z * s, v.y, v.z * c - v.x * s};
}
/// The middle joint of a limb: from `a` to `b` with bones `la` and `lb`, bending towards `pole`. Moves `b` into reach.
V3 bend(V3 a, V3& b, float la, float lb, V3 pole);
/// Somebody with nothing to do but be here: standing about, going home, sitting outside a shop. What they do with
/// themselves follows from `seed`. `joy`, `fear`, `wave`: 0..1, arms in the air, down on the ground, and a hand up.
enum class Idle : uint8_t { Stands, Goes, Sits };
constexpr int kHabits = 6;
Stance idly(float seed, Idle how, float time, const Body& b, float joy, float fear, float wave);
/// How somebody standing at `face` takes notice of what is `to` from them: the head goes first, the body comes after it
/// if it is worth it, and whoever has their back to it has not seen it.
struct Heed {
    float face, gaze; // gaze: on top of the face, + to their left
};
Heed heed(float face, V3 to, bool walking);
