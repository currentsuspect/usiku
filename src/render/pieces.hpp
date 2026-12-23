#pragma once
#include "render/shapes.hpp"

#include <array>
/// A square of land cut in four, so that what stands behind other buildings need not be drawn. Each piece knows the
/// room it takes up, and a few plain boxes that together cover all of it: cheap to ask the graphics card about.
struct Piece {
    int first = 0, count = 0, boxFirst = 0, boxCount = 0; // into the indices
    V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    V3 mid() const { return (lo + hi) * .5f; }
    float r() const { return len(hi - lo) * .5f; }
    float gap(V3 p) const { // metres from a point to it, 0 inside
        const V3 d{std::max({lo.x - p.x, 0.f, p.x - hi.x}), std::max({lo.y - p.y, 0.f, p.y - hi.y}),
                   std::max({lo.z - p.z, 0.f, p.z - hi.z})};
        return len(d);
    }
};
using Pieces = std::array<Piece, 4>;
/// Sorts `i` by piece and adds the boxes behind everything else, in both `v` and `i`. V is any corner with a place `p`.
template <class V> Pieces cut(std::vector<V>& v, std::vector<unsigned>& i) {
    constexpr int kSide = 6;      // cells across the square; a piece is three by three of them
    constexpr float kSpare = .6f; // leaves and flags move
    Pieces out;
    V3 lo{1e9f, 1e9f, 1e9f}, hi = lo * -1;
    auto grow = [](V3& a, V3& b, V3 p) {
        a = {std::min(a.x, p.x), std::min(a.y, p.y), std::min(a.z, p.z)};
        b = {std::max(b.x, p.x), std::max(b.y, p.y), std::max(b.z, p.z)};
    };
    for (unsigned k : i)
        grow(lo, hi, v[k].p);
    struct Cell {
        V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        std::vector<unsigned> i;
    };
    std::array<Cell, size_t(kSide * kSide)> cells;
    const float wide = std::max(1.f, hi.x - lo.x) / kSide, deep = std::max(1.f, hi.z - lo.z) / kSide;
    for (size_t k = 0; k + 2 < i.size(); k += 3) {
        const V3 a = v[i[k]].p, b = v[i[k + 1]].p, c = v[i[k + 2]].p, m = (a + b + c) * (1 / 3.f);
        const int x = std::clamp(int((m.x - lo.x) / wide), 0, kSide - 1),
                  z = std::clamp(int((m.z - lo.z) / deep), 0, kSide - 1);
        Cell& q = cells[size_t(z * kSide + x)];
        for (V3 p : {a, b, c})
            grow(q.lo, q.hi, p);
        q.i.insert(q.i.end(), {i[k], i[k + 1], i[k + 2]});
    }
    i.clear();
    auto each = [&](size_t n, auto&& f) {
        for (int z = 0; z < kSide / 2; ++z)
            for (int x = 0; x < kSide / 2; ++x)
                if (Cell& q = cells[size_t((z + int(n / 2) * kSide / 2) * kSide + x + int(n % 2) * kSide / 2)];
                    !q.i.empty())
                    f(q);
    };
    for (size_t n = 0; n < 4; ++n) {
        out[n].first = int(i.size());
        each(n, [&](Cell& q) { i.insert(i.end(), q.i.begin(), q.i.end()); });
        out[n].count = int(i.size()) - out[n].first;
    }
    for (size_t n = 0; n < 4; ++n) {
        out[n].boxFirst = int(i.size());
        each(n, [&](Cell& q) {
            const V3 s{kSpare, kSpare, kSpare};
            grow(out[n].lo, out[n].hi, q.lo - s);
            grow(out[n].lo, out[n].hi, q.hi + s);
            const unsigned at = unsigned(v.size());
            for (int k = 0; k < 8; ++k) {
                V corner{};
                corner.p = {k & 1 ? q.hi.x + s.x : q.lo.x - s.x, k & 2 ? q.hi.y + s.y : q.lo.y - s.y,
                            k & 4 ? q.hi.z + s.z : q.lo.z - s.z};
                v.push_back(corner);
            }
            for (unsigned k : {0, 1, 3, 0, 3, 2, 4, 6, 7, 4, 7, 5, 0, 4, 5, 0, 5, 1,
                               2, 3, 7, 2, 7, 6, 0, 2, 6, 0, 6, 4, 1, 5, 7, 1, 7, 3})
                i.push_back(at + k);
        });
        out[n].boxCount = int(i.size()) - out[n].boxFirst;
    }
    return out;
}
