#pragma once
#include "core/vec.hpp"
/// Where the picture is seen from, and what fits in it.
struct View {
    V3 eye, dir, right, up, sides[4];
    M4 vp;
    float tanX = 1, tanY = 1;
    View() = default;
    View(V3 from, V3 towards, V3 upward, float fovY, float aspect, float nearest, float furthest)
        : eye(from), dir(norm(towards)) {
        right = norm(cross(dir, upward));
        up = cross(right, dir);
        tanY = std::tan(fovY / 2);
        tanX = tanY * aspect;
        vp = persp(fovY, aspect, nearest, furthest) * look(eye, dir, upward);
        const float hx = std::atan(tanX), hy = fovY / 2;
        sides[0] = norm(right * std::cos(hx) + dir * std::sin(hx));
        sides[1] = norm(right * -std::cos(hx) + dir * std::sin(hx));
        sides[2] = norm(up * std::cos(hy) + dir * std::sin(hy));
        sides[3] = norm(up * -std::cos(hy) + dir * std::sin(hy));
    }
    bool sees(V3 middle, float r) const {
        const V3 d = middle - eye;
        if (dot(d, dir) < -r)
            return false;
        for (const V3& s : sides)
            if (dot(d, s) < -r)
                return false;
        return true;
    }
};
