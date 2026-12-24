#pragma once
#include "render/view.hpp"
/// One shot running into the next, round the car they both look at: off the starting grid, out of the garage page, from
/// one seat to another. When the car itself has been taken elsewhere there is nothing to join, and it is a plain cut.
class Join {
public:
    enum Shot { Menu, Yard, Grid, Play }; // Play + n: the seats
    /// Call it every frame with the shot that would be seen and the middle of the car.
    View step(int which, const View& v, V3 car, float dt, float aspect) {
        const bool other = shot >= 0 && which != shot && which != Menu && shot != Menu,
                   near = len(car - was) < 12 && len(last.at + was - v.eye) < 22;
        if (other && near)
            from = last, gone = 0, takes = shot == Grid ? 1.3f : shot == Yard || which == Yard ? .9f : .45f;
        else if (!near)
            gone = 1;
        shot = which, was = car;
        gone = std::min(1.f, gone + dt / takes);
        const Held to{v.eye - car, std::atan2(v.dir.x, v.dir.z), std::asin(std::clamp(v.dir.y, -1.f, 1.f)), v.tanY};
        last = to;
        if (gone >= 1)
            return v;
        const float k = gone * gone * gone * (gone * (gone * 6 - 15) + 10);
        auto turned = [&](float a, float b) { return a + std::remainder(b - a, 6.2831853f) * k; };
        const float ra = std::hypot(from.at.x, from.at.z), rb = std::hypot(to.at.x, to.at.z),
                    a = ra < .5f ? to.round() : from.round(), b = rb < .5f ? a : to.round(), way = turned(a, b),
                    r = mix(ra, rb, k);
        last.at = {std::sin(way) * r, mix(from.at.y, to.at.y, k), std::cos(way) * r};
        last.yaw = turned(from.yaw, to.yaw), last.pitch = mix(from.pitch, to.pitch, k);
        last.tall = mix(from.tall, to.tall, k);
        const float c = std::cos(last.pitch);
        return View(car + last.at, {std::sin(last.yaw) * c, std::sin(last.pitch), std::cos(last.yaw) * c},
                    norm(mix(V3{0, 1, 0}, v.up, k)), 2 * std::atan(last.tall), aspect, .15f, 5200);
    }
    float done() const { return gone; }

private:
    struct Held { // where an eye was, as seen from the car
        V3 at;
        float yaw = 0, pitch = 0, tall = 1;
        float round() const { return std::atan2(at.x, at.z); }
    } from, last;
    V3 was;
    int shot = -1;
    float gone = 1, takes = 1;
};
