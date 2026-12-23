#pragma once
#include "core/vec.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
/// A small software painter: filled shapes and lettering with soft edges, used once at the start to make every picture
/// in the game. Colours are linear light.
struct Col {
    float r, g, b;
};
constexpr Col kInk{.030f, .026f, .040f}, kCream{.93f, .83f, .62f}, kWheels{.93f, .60f, .14f}, kFlame{.90f, .25f, .055f},
    kRed{.66f, .060f, .050f}, kPlum{.24f, .045f, .16f}, kTeal{.030f, .34f, .34f}, kDeep{.018f, .125f, .155f};
using P = std::vector<V3>; // x right, y down, in pixels
struct Paint {
    int across;
    std::vector<unsigned char> px;
    int x0 = 0, y0 = 0, w, h;
    FT_Library ft{};
    FT_Face face{};
    Col last{-1, 0, 0};
    float ink[3] = {};
    Paint(int width, int height, const char* font)
        : across(width), px(size_t(width) * size_t(height) * 4, 255), w(width), h(height) {
        FT_Init_FreeType(&ft);
        if (FT_New_Face(ft, font, 0, &face)) {
            fprintf(stderr, "missing font %s\n", font);
            std::exit(2);
        }
    }
    ~Paint() {
        FT_Done_Face(face);
        FT_Done_FreeType(ft);
    }
    Paint(const Paint&) = delete;
    Paint& operator=(const Paint&) = delete;
    /// Alpha is not transparency here: it says how much a place shines, or how glossy it is.
    void shine(float x, float y, float ww, float hh, float amount) {
        for (int j = std::max(0, int(y)); j < std::min(h, int(y + hh)); ++j)
            for (int i = std::max(0, int(x)); i < std::min(w, int(x + ww)); ++i)
                px[(size_t(j + y0) * size_t(across) + size_t(i + x0)) * 4 + 3] = (unsigned char)(amount * 255);
    }
    void window(int x, int y, int ww, int hh) {
        x0 = x;
        y0 = y;
        w = ww;
        h = hh;
    }
    void put(int x, int y, Col c, float a) {
        if (a <= 0 || x < 0 || y < 0 || x >= w || y >= h)
            return;
        unsigned char* p = &px[(size_t(y + y0) * size_t(across) + size_t(x + x0)) * 4];
        const float v[3] = {c.r, c.g, c.b};
        if (c.r != last.r || c.g != last.g || c.b != last.b) {
            last = c;
            for (int k = 0; k < 3; ++k)
                ink[k] = std::pow(v[k], 1 / 2.2f) * 255;
        }
        a = std::min(1.f, a);
        for (int k = 0; k < 3; ++k)
            p[k] = (unsigned char)(mix(float(p[k]), ink[k], a) + .5f);
    }
    void poly(const P& q, Col c, float a = 1) {
        float lo = 1e9f, hi = -1e9f;
        for (auto& p : q) {
            lo = std::min(lo, p.y);
            hi = std::max(hi, p.y);
        }
        std::vector<float> cov;
        cov.resize(size_t(w));
        std::vector<float> xs; // even-odd fill, four lines per pixel, exact across
        for (int y = std::max(0, int(lo)); y <= std::min(h - 1, int(hi)); ++y) {
            std::fill(cov.begin(), cov.end(), 0.f);
            int l = w, r = -1;
            for (int s = 0; s < 4; ++s) {
                const float yy = float(y) + (float(s) + .5f) / 4;
                xs.clear();
                for (size_t i = 0; i < q.size(); ++i) {
                    const V3 &m = q[i], &n = q[(i + 1) % q.size()];
                    if ((m.y <= yy) != (n.y <= yy))
                        xs.push_back(m.x + (yy - m.y) / (n.y - m.y) * (n.x - m.x));
                }
                std::sort(xs.begin(), xs.end());
                for (size_t k = 0; k + 1 < xs.size(); k += 2) {
                    const float a0 = std::clamp(xs[k], 0.f, float(w)), a1 = std::clamp(xs[k + 1], 0.f, float(w));
                    for (int x = int(a0); x < std::min(w, int(std::ceil(a1))); ++x)
                        cov[size_t(x)] += .25f * (std::min(a1, float(x + 1)) - std::max(a0, float(x)));
                    l = std::min(l, int(a0));
                    r = std::max(r, std::min(w - 1, int(a1)));
                }
            }
            for (int x = l; x <= r; ++x)
                put(x, y, c, cov[size_t(x)] * a);
        }
    }
    void disc(float x, float y, float r, Col c, float a = 1) {
        P q;
        const int n = 12 + int(r * .5f);
        for (int i = 0; i < n; ++i)
            q.push_back({x + r * std::cos(6.2831853f * float(i) / float(n)),
                         y + r * std::sin(6.2831853f * float(i) / float(n)), 0});
        poly(q, c, a);
    }
    void box(float x, float y, float ww, float hh, Col c, float a = 1) {
        poly({{x, y, 0}, {x + ww, y, 0}, {x + ww, y + hh, 0}, {x, y + hh, 0}}, c, a);
    }
    float text(const std::string& t, float x, float y, float size, Col c, float lean, float track = 0,
               bool draw = true) {
        FT_Set_Pixel_Sizes(face, 0, FT_UInt(size));
        for (char ch : t) {
            FT_Load_Char(face, FT_ULong((unsigned char)ch), FT_LOAD_RENDER);
            const FT_GlyphSlot g = face->glyph;
            if (draw)
                for (int j = 0; j < int(g->bitmap.rows); ++j) {
                    const float up = float(g->bitmap_top - j), off = x + float(g->bitmap_left) + up * lean;
                    const int bx = int(std::floor(off));
                    const float f = off - float(bx);
                    const int n = int(g->bitmap.width);
                    auto at = [&](int i) {
                        return i < 0 || i >= n ? 0.f : float(g->bitmap.buffer[j * g->bitmap.pitch + i]) / 255;
                    };
                    for (int i = 0; i <= n; ++i)
                        put(bx + i, int(y - up), c, at(i) * (1 - f) + at(i - 1) * f);
                }
            x += float(g->advance.x) / 64 + track;
        }
        return x;
    }
};
