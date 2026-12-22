#pragma once
#include "core/vec.hpp"

#include <vector>
/// What a surface is, carried in the fourth colour number of every corner.
namespace kind {
constexpr float Paintwork = 0, Glass = .25f, Plain = .4f, Gloss = .5f, Sign = .6f, Matt = .75f, Water = .8f, Lit = .9f,
                Metal = 1;
constexpr float Land = 0, Tarmac = 1; // in the world, where nothing has car paint
constexpr float Wall = 160 / 255.f;   // plus a layer of the painted fronts, see facades.hpp
inline float wall(int layer) {
    return Wall + float(layer) / 255.f;
}
} // namespace kind
struct Vtx {
    V3 p, n;
    float c[4];
    float u, v;
};
struct Shape {
    std::vector<Vtx> v;
    std::vector<unsigned> i;
};
/// A light the picture glows around.
struct Lamp {
    V3 p;
    float c[3];
    float size, ground;
};
struct Frame { // a place with its own directions: x right, y up, z towards the viewer
    V3 o, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    V3 operator()(float a, float b, float c) const { return o + x * a + y * b + z * c; }
};
/// Adds simple solid pieces to a shape.
struct Builder {
    Shape& s;
    unsigned corner(V3 p, V3 n, V3 c, float k, float u = 0, float v = 0) {
        s.v.push_back({p, n, {c.x, c.y, c.z, k}, u, v});
        return unsigned(s.v.size()) - 1;
    }
    void quad(unsigned a, unsigned b, unsigned c, unsigned d) {
        for (unsigned k : {a, b, c, a, c, d})
            s.i.push_back(k);
    }
    /// Four corners, anticlockwise from the lower left. u0,v0 is the picture's upper left.
    void face(V3 a, V3 b, V3 c, V3 d, V3 col, float k = kind::Plain, float u0 = 0, float v0 = 0, float u1 = 0,
              float v1 = 0);
    void block(const Frame& f, V3 lo, V3 hi, V3 col, float k = kind::Plain);
    void tube(V3 a, V3 b, float ra, float rb, V3 col, int sides, float k = kind::Plain);
    void ball(V3 m, V3 r, V3 col, int around = 7, int down = 5, float k = kind::Plain);
    /// A clump of leaves: lit from above in painted steps, darker where it folds in.
    void crown(V3 c, float rx, float ry, V3 col, int around = 14, int down = 6);
    void triangle(V3 a, V3 b, V3 c, V3 col, float sway = 0); // seen from both sides
    void soften(size_t from, size_t firstIndex);             // smooth normals for what was added since
};
