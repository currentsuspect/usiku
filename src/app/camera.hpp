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
        aim = car.f;
        sway.cut(car.car ? car.car->vel : V3{});
        fov = 56;
    }
    View chase(const World& world, const Pose& me, float dt, float time, float aspect) {
        const Car& car = *me.car;
        const float v = car.speed(), fast = clamp01(v / 65), moving = smooth(2, 10, v) * (car.ahead() > -1 ? 1 : 0);
        V3 want = norm(mix(me.f, v > 2 ? norm(car.vel) : me.f, .62f * moving));
        want.y *= .6f;
        aim = norm(mix(aim, norm(want), 1 - std::exp(-dt * (4.2f + v * .05f))));
        if (dot(aim, me.f) < -.2f)
            aim = norm(mix(aim, me.f, .2f));
        fov += (mix(56, 78, fast * fast * .55f + fast * .45f) - fov) * (1 - std::exp(-dt * 3));
        jolt = std::max(car.crash > lastCrash + .1f ? car.crash : 0, jolt * std::exp(-dt * 6));
        lastCrash = car.crash;
        shake += ((fast * fast * .012f + .009f * car.rough * clamp01(v / 10)) - shake) * (1 - std::exp(-dt * 8));
        sway.step(car.vel, dt);
        const float much = shake + jolt * .05f, jx = std::sin(time * 41) * std::sin(time * 17.3f) * much,
                    jy = std::sin(time * 47 + 1) * std::sin(time * 23.1f) * much;
        V3 eye, dir, up{0, 1, 0};
        if (seat == Bonnet) {
            eye = me.p + me.u * .50f - me.f * .02f;
            dir = me.f + me.u * -.03f;
            if (behind)
                eye = me.p + me.u * .95f - me.f * .9f, dir = me.f * -1.f;
            up = norm(mix(up, me.u, .7f));
            eye = eye + sway.off * .10f;
        } else {
            const float back = seat == Far ? 7.6f : 5.4f, high = seat == Far ? 2.35f : 1.55f;
            const V3 to = behind ? aim * -1.f : aim; // behind: from in front of the car, looking back past it
            eye = me.p - to * (back - fast * .5f) + V3{0, high, 0} + sway.off;
            eye.y = std::max(eye.y, world.height(eye.x, eye.z) + .5f);
            // It looks where it did, not at the car, or none of this would show; and leans a little into the turn
            const V3 across = norm(cross(to, {0, 1, 0}));
            const float side = dot(sway.off, across);
            dir = me.p + V3{0, .72f, 0} + to * 2.2f + sway.off * .8f - eye;
            up = norm(up - across * (side * .055f));
        }
        return View(eye, norm(dir) + V3{jx, jy, 0}, up, (seat == Bonnet ? fov + 8 : fov) * .0174533f * .86f, aspect,
                    seat == Bonnet ? .12f : .35f, 5200);
    }
    /// Walks slowly round the car: behind the menu, on the grid and after a race.
    static View round(const World& world, const Pose& me, float angle, float far, float high, float aside,
                      float aspect) {
        const V3 f = norm(V3{me.f.x, 0, me.f.z}), r{-f.z, 0, f.x}, out = f * std::cos(angle) + r * std::sin(angle);
        V3 eye = me.p + out * far + V3{0, high, 0};
        eye.y = std::max(eye.y, world.height(eye.x, eye.z) + .4f);
        const V3 to = me.p + V3{0, .25f, 0} - eye, across = norm(cross(to, {0, 1, 0}));
        return View(eye, to - across * aside, {0, 1, 0}, .72f, aspect, .3f, 5200); // aside: leaves room for words
    }
    /// Over the shoulder of somebody on foot. `jolt` shakes, `kick` lifts, both 0..1.
    View walk(const Game& g, float dt, float time, float aspect, float knock, float climb) {
        const Foot& f = g.foot;
        const Body& b = f.folk.me();
        const bool gun = b.arm != Arm::Fists, talk = g.work.offer != nullptr;
        const float guard = b.wish.guard && !talk ? 1.f : 0.f;
        const float back = talk            ? 1.9f
                           : guard > 0     ? (gun ? 1.75f : 3.0f)
                           : b.pace > 4.8f ? 3.7f
                                           : 3.1f,
                    beside = talk        ? .62f
                             : guard > 0 ? (gun ? .52f : .60f)
                                         : .34f,
                    wide = talk               ? 42.f
                           : guard > 0 && gun ? 46.f
                           : b.pace > 4.8f    ? 63.f
                                              : 57.f;
        const float q = 1 - std::exp(-dt * 7);
        reach += (back - reach) * q;
        shoulder += (beside - shoulder) * q;
        lens += (wide - lens) * q;
        const V3 at = b.pos + (b.held > 0 ? V3{} : b.vel * g.leftoverAfoot());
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
        const float k = knock * knock * .035f, stride = std::sin(b.stride * 12.566f) * .006f * smooth(3, 6, b.pace);
        const V3 jolt{std::sin(time * 71) * k, std::sin(time * 57 + 1) * k + stride, std::sin(time * 63 + 2) * k};
        return View(eye, dir + jolt, {0, 1, 0}, lens * .0174533f, aspect, .12f, 5200);
    }
    /// From one eye to the other while the door opens.
    static View between(const View& a, const View& b, float k, float aspect) {
        k = smooth(0, 1, k);
        return View(mix(a.eye, b.eye, k), norm(mix(a.dir, b.dir, k)), {0, 1, 0}, 2 * std::atan(mix(a.tanY, b.tanY, k)),
                    aspect, .15f, 5200);
    }
    V3 aim{0, 0, -1};
    Sway sway;

private:
    float reach = 3.1f, shoulder = .34f, lens = 57, high = 0, room = 1; // on foot
    float fov = 60, shake = 0, jolt = 0, lastCrash = 0;
};
