#pragma once
#include "game/game.hpp"
#include "render/effects.hpp"
#include "sim/sway.hpp"
/// The eye behind the car. It follows where the car goes more than where it points, so a slide shows its angle.
class Camera {
public:
    enum Seat { Near, Bonnet, Far, Seats };
    int seat = Near;
    bool behind = false;        // looking back, for as long as the key is held
    void cut(const Pose& car) { // jump there, after the car has been moved
        aim = ahead = car.f;
        about = tip = idle = swing = 0;
        sway.cut(car.car ? car.car->vel : V3{});
        fov = 60;
    }
    View chase(const World& world, const Pose& me, float dt, float time, float aspect) {
        const Car& car = *me.car;
        const float v = car.speed(), moving = smooth(2, 10, v) * (car.ahead() > -1 ? 1 : 0);
        V3 want = norm(mix(me.f, v > 2 ? norm(car.vel) : me.f, .62f * moving));
        want.y *= .6f;
        want = norm(want);
        // The eye is not bolted on. It is slow to come round, so in a bend the flank and the front wheel show, while
        // the head turns early and looks where the road goes
        aim = norm(mix(aim, want, 1 - std::exp(-dt * (2.3f + v * .022f))));
        ahead = norm(mix(ahead, want, 1 - std::exp(-dt * 6)));
        if (dot(aim, me.f) < -.2f)
            aim = norm(mix(aim, me.f, .2f));
        // and it swings out wide, more so the faster it goes, for a bend at 130 turns the car no more than a lazy one
        // in town
        const float out = std::clamp(-dot(car.om, car.up()) * (.40f + .016f * v), -.42f, .42f) * moving;
        swing += (out - swing) * (1 - std::exp(-dt * 2.4f));
        // Speed is what goes by at the edges of the picture: the faster, the wider it opens, while the eye drops
        // towards the road and closes up on the car, which so stays about as large as it was
        const float open = 1 - std::exp(-v / 21); // most of it between walking pace and 60: slow is a speed too
        fov += (mix(60, 92, open) - fov) * (1 - std::exp(-dt * 3.2f));
        jolt = std::max(car.crash > lastCrash + .1f ? car.crash * (.6f + .9f * smooth(8, 42, car.blow.speed)) : 0,
                        jolt * std::exp(-dt * 6));
        lastCrash = car.crash;
        // Still in town, a tremble at 120, alive at 180: it grows like the wind does, and rough ground adds its own
        const float gale = clamp01(v / 58);
        shake += ((.0042f * gale * gale * gale + .0050f * car.rough * std::pow(clamp01(v / 40), 1.5f)) - shake) *
                 (1 - std::exp(-dt * 5));
        sway.step(car.vel, dt);
        const V3 hang{sway.off.x, sway.off.y * mix(.35f, .85f, gale), sway.off.z};
        const float much = shake + jolt * .035f, jx = std::sin(time * 41) * std::sin(time * 17.3f) * much,
                    jy = std::sin(time * 47 + 1) * std::sin(time * 23.1f) * much;
        V3 eye, dir, up{0, 1, 0};
        if (seat == Bonnet) {
            eye = me.p + me.u * .50f - me.f * .02f;
            dir = me.f + me.u * -.03f;
            if (behind)
                eye = me.p + me.u * .95f - me.f * .9f, dir = me.f * -1.f;
            up = norm(mix(up, me.u, .7f));
            eye = eye + hang * .10f;
        } else {
            const float back = seat == Far ? 8.2f : 6.0f, high = (seat == Far ? 2.45f : 1.62f) + tip * 4;
            const float cr = std::cos(about - swing), sr = std::sin(about - swing);
            const V3 turned{aim.x * cr - aim.z * sr, aim.y, aim.x * sr + aim.z * cr};
            const V3 to = behind ? aim * -1.f : turned; // behind: from in front of the car, looking back past it
            eye = me.p - to * (back - 1.35f * open) + V3{0, high - .34f * open, 0} + hang;
            eye.y = std::max(eye.y, world.height(eye.x, eye.z) + .5f);
            // It looks where it did, not at the car, or none of this would show; and leans a little into the turn
            const V3 across = norm(cross(to, {0, 1, 0}));
            const float side = dot(hang, across);
            dir = me.p + V3{0, .72f, 0} + mix(to, ahead, behind ? 0 : std::max(0.f, std::cos(about)) * .8f) * 3.0f +
                  hang * .7f - eye;
            up = norm(up - across * (side * .055f));
        }
        return View(eye, norm(dir) + V3{jx, jy, 0}, up, (seat == Bonnet ? fov + 8 : fov) * .0174533f * .86f, aspect,
                    seat == Bonnet ? .12f : .35f, 5200);
    }
    /// Look about from the wheel. Left alone for a moment on the move, the eye drifts back behind the car.
    void look(float dx, float dy, float speed, float dt) {
        idle = dx != 0 || dy != 0 ? 0 : idle + dt;
        about = std::remainder(about + dx, 6.2831853f);
        tip = std::clamp(tip + dy, -.25f, .55f);
        if (idle > 1.1f && speed > 3) {
            const float home = std::exp(-dt * 2.2f);
            about *= home, tip *= home;
        }
    }
    /// 0 in town traffic, more than half of the way at 100 km/h, all of it at 160.
    static float rush(float speed) { return smooth(5, 45, speed); }
    /// Walks slowly round the car: behind the menu, on the grid and after a race.
    static View round(const World& world, const Pose& me, float angle, float far, float high, float aside,
                      float aspect) {
        const V3 f = norm(V3{me.f.x, 0, me.f.z}), r{-f.z, 0, f.x}, out = f * std::cos(angle) + r * std::sin(angle);
        V3 eye = me.p + out * far + V3{0, high, 0};
        eye.y = std::max(eye.y, world.height(eye.x, eye.z) + .4f);
        const V3 to = me.p + V3{0, .25f, 0} - eye, across = norm(cross(to, {0, 1, 0}));
        return View(eye, to - across * aside, {0, 1, 0}, .72f, aspect, .3f, 5200); // aside: leaves room for words
    }
    /// The same between the walls of the garage: from the mouth of it, a little to one side and then the other.
    static View indoors(const World& world, const Pose& me, float time, float aspect) {
        const Bay& b = world.bay;
        const V3 eye = b.at(b.right(me.p) - 1.4f + 2.2f * std::sin(time * .23f), b.ahead(me.p) + 6.9f) +
                       V3{0, me.p.y - b.o.y + 1.05f, 0},
                 to = me.p + V3{0, .15f, 0} - eye, across = norm(cross(to, {0, 1, 0}));
        return View(eye, to - across * 1.0f, {0, 1, 0}, .82f, aspect, .3f, 5200);
    }
    /// Over the shoulder of somebody on foot. `jolt` shakes, `kick` lifts, both 0..1.
    View walk(const Game& g, float dt, float time, float aspect, float knock, float climb) {
        const Foot& f = g.foot;
        const Body& b = f.folk.me();
        const bool gun = b.arm != Arm::Fists, talk = g.work.offer != nullptr;
        const float guard = b.wish.guard && !talk ? 1.f : 0.f;
        const float back = talk            ? 1.9f
                           : guard > 0     ? (gun ? 1.75f : 3.0f)
                           : b.pace > 4.8f ? 4.1f
                                           : 3.5f,
                    beside = talk        ? .62f
                             : guard > 0 ? (gun ? .52f : .60f)
                                         : .46f,
                    wide = talk               ? 42.f
                           : guard > 0 && gun ? 46.f
                           : b.pace > 4.8f    ? 63.f
                                              : 57.f;
        const float q = 1 - std::exp(-dt * 7);
        reach += (back - reach) * q;
        shoulder += (beside - shoulder) * q;
        lens += (wide - lens) * q;
        const V3 body = b.pos + (b.held > 0 ? V3{} : b.vel * g.leftoverAfoot());
        // They walk off and the eye comes after them, so there is room to move in the picture
        const V3 left = guard > 0 || talk ? V3{} : V3{b.vel.x, 0, b.vel.z} * -.20f;
        drag = drag + (left - drag) * (1 - std::exp(-dt * 3.2f));
        const V3 chest = body + V3{0, 1.2f, 0};
        const V3 at = body + drag * f.folk.sight(chest, chest + drag, .16f);
        const float want = at.y + (b.out ? .6f : 1.50f);
        high = std::fabs(want - high) > 3 ? want : high + (want - high) * (1 - std::exp(-dt * 11));
        const float pitch = f.pitch + climb * climb * .045f, cp = std::cos(pitch);
        const V3 dir{-std::sin(f.yaw) * cp, std::sin(pitch), -std::cos(f.yaw) * cp},
            right{std::cos(f.yaw), 0, -std::sin(f.yaw)};
        const V3 from{at.x, high, at.z};
        // The eye never goes through a wall: first out to the shoulder, then back
        const V3 side = from + right * (shoulder * f.folk.sight(from, from + right * shoulder, .12f));
        const V3 to = side - dir * reach + V3{0, .10f, 0};
        const float clear = std::max(.12f, f.folk.sight(side, to, .16f));
        room = clear < room ? clear : room + (clear - room) * (1 - std::exp(-dt * 5));
        V3 eye = mix(side, to, room);
        eye.y = std::max(eye.y, g.world.height(eye.x, eye.z) + .25f);
        const float k = knock * knock * .022f, stride = std::sin(b.stride * 12.566f) * .006f * smooth(3, 6, b.pace);
        const V3 jolt{std::sin(time * 71) * k, std::sin(time * 57 + 1) * k + stride, std::sin(time * 63 + 2) * k};
        return View(eye, dir + jolt, {0, 1, 0}, lens * .0174533f, aspect, .12f, 5200);
    }
    /// From one eye to the other while the door opens.
    static View between(const View& a, const View& b, float k, float aspect) {
        k = smooth(0, 1, k);
        return View(mix(a.eye, b.eye, k), norm(mix(a.dir, b.dir, k)), {0, 1, 0}, 2 * std::atan(mix(a.tanY, b.tanY, k)),
                    aspect, .15f, 5200);
    }
    V3 aim{0, 0, -1}, ahead{0, 0, -1};
    Sway sway;

private:
    float reach = 3.1f, shoulder = .34f, lens = 57, high = 0, room = 1; // on foot
    V3 drag{}; // how far the eye is left behind by somebody walking off
    float about = 0, swing = 0, tip = 0, idle = 0;
    float fov = 60, shake = 0, jolt = 0, lastCrash = 0;
};
