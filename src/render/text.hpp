#pragma once
#include "render/gpu.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H
#include <cstring>
/// Everything flat: letters, bars, shapes. Positions are in pixels from the top left.
constexpr int kAtlas = 2048;
struct Glyph {
    float u0, v0, u1, v1, w, h, x, y, adv;
};
struct Font {
    std::map<int, Glyph> g;
    float px = 0;
};
struct Text {
    Stream<HudV> s;
    GLuint tex = 0;
    Font big, title, mid, small;
    void load(float k, bool screen = true) { // without a screen: only how wide everything is
        FT_Library ft;
        FT_Init_FreeType(&ft);
        std::vector<unsigned char> px(kAtlas * kAtlas);
        int x = 1, y = 1, row = 0;
        auto add = [&](Font& f, const char* file, float size, const char* chars) {
            FT_Face fc;
            const std::string p = std::string(USIKU_ROOT) + "/assets/" + file;
            if (FT_New_Face(ft, p.c_str(), 0, &fc)) {
                fprintf(stderr, "missing font %s\n", p.c_str());
                std::exit(2);
            }
            f.px = size;
            FT_Set_Pixel_Sizes(fc, 0, FT_UInt(size + .5f));
            for (const char* c = chars; *c; ++c) {
                FT_Load_Char(fc, FT_ULong(*c), FT_LOAD_RENDER);
                const FT_Bitmap& b = fc->glyph->bitmap;
                const int w = int(b.width), h = int(b.rows);
                if (x + w + 2 > kAtlas) {
                    x = 1;
                    y += row + 2;
                    row = 0;
                }
                if (y + h + 2 > kAtlas)
                    break;
                for (int j = 0; j < h; ++j)
                    memcpy(&px[size_t((y + j) * kAtlas + x)], b.buffer + j * b.pitch, size_t(w));
                f.g[*c] = {float(x) / kAtlas,
                           float(y) / kAtlas,
                           float(x + w) / kAtlas,
                           float(y + h) / kAtlas,
                           float(w),
                           float(h),
                           float(fc->glyph->bitmap_left),
                           float(fc->glyph->bitmap_top),
                           float(fc->glyph->advance.x) / 64};
                x += w + 2;
                row = std::max(row, h);
            }
            FT_Done_Face(fc);
        };
        const char* all = " \"&=ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:;!?'+-/%()";
        add(big, "Archivo-Bold.ttf", 92 * k, "0123456789");
        add(mid, "Archivo-Bold.ttf", 30 * k, all);
        add(title, "Archivo-Bold.ttf", 58 * k, all);
        add(small, "Archivo-Medium.ttf", 16 * k, all);
        FT_Done_FreeType(ft);
        if (!screen)
            return;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, kAtlas, kAtlas, 0, GL_RED, GL_UNSIGNED_BYTE, px.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        s.make(180000, {2, 2, 4});
    }
    /// Puts a drawing of `size` pixels into a free corner of the letter sheet and returns where it is.
    Glyph picture(const std::vector<unsigned char>& mask, int size) {
        const int x = kAtlas - size - 2, y = kAtlas - size - 2;
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, size, size, GL_RED, GL_UNSIGNED_BYTE, mask.data());
        const float a = kAtlas, s = float(size);
        return {float(x) / a, float(y) / a, (float(x) + s) / a, (float(y) + s) / a, s, s, 0, 0, s};
    }
    void poly(const float (*q)[2], const float (*u)[2], const float* c) {
        for (int k : {0, 1, 2, 0, 2, 3})
            s.v.push_back({q[k][0], q[k][1], u ? u[k][0] : -1.f, u ? u[k][1] : -1.f, {c[0], c[1], c[2], c[3]}});
    }
    void rect(float x, float y, float w, float h, const float* c) {
        const float q[4][2] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}};
        poly(q, nullptr, c);
    }
    float width(const Font& f, const std::string& t, bool tab = false) const {
        float w = 0;
        for (char c : t) {
            auto it = f.g.find(c);
            if (it != f.g.end())
                w += tab && c >= '0' && c <= '9' ? f.g.at('0').adv : it->second.adv;
        }
        return w;
    }
    void text(const Font& f, float x, float y, const std::string& t, const float* c, float align = 0,
              bool tab = false) {
        x -= width(f, t, tab) * align;
        x = std::floor(x + .5f);
        y = std::floor(y + .5f);
        for (char ch : t) {
            auto it = f.g.find(ch);
            if (it == f.g.end())
                continue;
            const Glyph& g = it->second;
            const float cell = tab && ch >= '0' && ch <= '9' ? f.g.at('0').adv : g.adv,
                        x0 = std::floor(x + (cell - g.adv) / 2 + .5f) + g.x, y0 = y - g.y;
            const float q[4][2] = {{x0, y0}, {x0 + g.w, y0}, {x0 + g.w, y0 + g.h}, {x0, y0 + g.h}},
                        u[4][2] = {{g.u0, g.v0}, {g.u1, g.v0}, {g.u1, g.v1}, {g.u0, g.v1}};
            poly(q, u, c);
            x += cell;
        }
    }
};
