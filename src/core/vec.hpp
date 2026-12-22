#pragma once
#include <algorithm>
#include <cmath>
// Right-handed, y up. A car looks along its own -z, its right is +x.
struct V3 {
    float x = 0, y = 0, z = 0;
};
inline V3 operator+(V3 a, V3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline V3 operator-(V3 a, V3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
inline V3 operator-(V3 a) {
    return {-a.x, -a.y, -a.z};
}
inline V3 operator*(V3 a, float s) {
    return {a.x * s, a.y * s, a.z * s};
}
inline V3& operator+=(V3& a, V3 b) {
    return a = a + b;
}
inline float dot(V3 a, V3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline V3 cross(V3 a, V3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float len(V3 a) {
    return std::sqrt(dot(a, a));
}
inline V3 norm(V3 a) {
    const float l = len(a);
    return l > 1e-9f ? a * (1 / l) : V3{0, 1, 0};
}
inline V3 mix(V3 a, V3 b, float t) {
    return a + (b - a) * t;
}
inline float mix(float a, float b, float t) {
    return a + (b - a) * t;
}
inline float clamp01(float x) {
    return std::clamp(x, 0.f, 1.f);
}
inline float smooth(float a, float b, float x) {
    x = clamp01((x - a) / (b - a));
    return x * x * (3 - 2 * x);
}
/// Move towards a target by at most `step`.
inline float toward(float v, float target, float step) {
    return v < target ? std::min(target, v + step) : std::max(target, v - step);
}

struct Quat {
    float w = 1, x = 0, y = 0, z = 0;
    V3 rot(V3 v) const {
        const V3 q{x, y, z};
        const V3 t = cross(q, v) * 2;
        return v + t * w + cross(q, t);
    }
    V3 inv(V3 v) const { return Quat{w, -x, -y, -z}.rot(v); }
    void spin(V3 om, float dt) { // om in world axes
        const Quat q = *this;
        const V3 h = om * (0.5f * dt);
        w += -h.x * q.x - h.y * q.y - h.z * q.z;
        x += h.x * q.w + h.y * q.z - h.z * q.y;
        y += h.y * q.w + h.z * q.x - h.x * q.z;
        z += h.z * q.w + h.x * q.y - h.y * q.x;
        const float n = 1 / std::sqrt(w * w + x * x + y * y + z * z);
        w *= n;
        x *= n;
        y *= n;
        z *= n;
    }
    static Quat yaw(float a) { return {std::cos(a / 2), 0, std::sin(a / 2), 0}; }
};
struct M4 {
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
};
inline M4 operator*(const M4& a, const M4& b) {
    M4 r;
    for (int c = 0; c < 4; ++c)
        for (int i = 0; i < 4; ++i) {
            float s = 0;
            for (int k = 0; k < 4; ++k)
                s += a.m[k * 4 + i] * b.m[c * 4 + k];
            r.m[c * 4 + i] = s;
        }
    return r;
}
inline M4 basis(V3 x, V3 y, V3 z, V3 o) {
    return {{x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, z.x, z.y, z.z, 0, o.x, o.y, o.z, 1}};
}
inline M4 persp(float fovY, float aspect, float n, float f) {
    const float t = 1 / std::tan(fovY / 2);
    return {{t / aspect, 0, 0, 0, 0, t, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0}};
}
inline M4 look(V3 eye, V3 fwd, V3 up) {
    const V3 f = norm(fwd), r = norm(cross(f, up)), u = cross(r, f);
    return {{r.x, u.x, -f.x, 0, r.y, u.y, -f.y, 0, r.z, u.z, -f.z, 0, -dot(r, eye), -dot(u, eye), dot(f, eye), 1}};
}
