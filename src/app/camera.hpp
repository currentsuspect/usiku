#pragma once
#include "render/effects.hpp"
/// The eye behind the car. It follows where the car goes more than where it points, so a slide shows its angle.
class Camera {
public:
    enum Seat { Near, Bonnet, Far, Seats };
    int seat = Near;
    void cut(const Pose& car) { // jump there, after the car has been moved
        aim = car.f;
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
        shake +=
            ((fast * fast * .012f + (car.w[2].road ? 0 : .02f) * clamp01(v / 10)) - shake) * (1 - std::exp(-dt * 8));
        const float much = shake + jolt * .05f, jx = std::sin(time * 41) * std::sin(time * 17.3f) * much,
                    jy = std::sin(time * 47 + 1) * std::sin(time * 23.1f) * much;
        V3 eye, dir, up{0, 1, 0};
        if (seat == Bonnet) {
            eye = me.p + me.u * .50f - me.f * .02f;
            dir = me.f + me.u * -.03f;
            up = norm(mix(up, me.u, .7f));
        } else {
            const float back = seat == Far ? 7.6f : 5.4f, high = seat == Far ? 2.35f : 1.55f;
            eye = me.p - aim * (back - fast * .5f) + V3{0, high, 0};
            eye.y = std::max(eye.y, world.height(eye.x, eye.z) + .5f);
            dir = me.p + V3{0, .72f, 0} + aim * 2.2f - eye;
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
    V3 aim{0, 0, -1};

private:
    float fov = 60, shake = 0, jolt = 0, lastCrash = 0;
};
