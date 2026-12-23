#include "app/hud.hpp"

#include "render/logo.hpp"
#include "render/shaders.hpp"
/// 256 by 256, and it meets itself on every side.
static GLuint bristles() {
    constexpr int N = 256;
    auto cell = [](int x, int y, int nx, int ny, int s) {
        return hash2(((x % nx) + nx) % nx + s * 131, ((y % ny) + ny) % ny + s * 57);
    };
    auto cloud = [&](float x, float y, int nx, int ny, int s) { // x, y: 0..1
        const float a = x * float(nx), b = y * float(ny), u = smooth(0, 1, a - std::floor(a)),
                    v = smooth(0, 1, b - std::floor(b));
        const int i = int(a), j = int(b);
        return mix(mix(cell(i, j, nx, ny, s), cell(i + 1, j, nx, ny, s), u),
                   mix(cell(i, j + 1, nx, ny, s), cell(i + 1, j + 1, nx, ny, s), u), v);
    };
    std::vector<unsigned char> px(size_t(N * N * 4));
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            const float a = float(x) / N, b = float(y) / N,
                        r = .5f * cloud(a, b, 5, 5, 1) + .3f * cloud(a, b, 13, 13, 2) + .2f * cloud(a, b, 37, 37, 3),
                        g = .45f * cloud(a, b, 3, 61, 4) + .35f * cloud(a, b, 5, 128, 5) + .20f * cloud(a, b, 9, 23, 6),
                        w = .5f * cloud(a, b, 64, 64, 7) + .5f * cloud(a, b, 128, 128, 8);
            const float out[3] = {(r - .5f) * 1.7f + .5f, (g - .5f) * 1.9f + .5f, (w - .5f) * 1.4f + .5f};
            for (size_t c = 0; c < 3; ++c)
                px[size_t(y * N + x) * 4 + c] = static_cast<unsigned char>(255 * clamp01(out[c]));
        }
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return t;
}
Hud::Hud(int width, int height, const std::string& assets, bool screen)
    : X(float(width)), Y(float(height)), k(std::min(float(height) / 768, float(width) / 1366)),
      flat{screen ? program(kHudV, kHudF) : 0} {
    t.load(k, screen);
    if (!screen)
        return;
    inks = bristles();
    const int size = int(150 * k);
    mark = t.picture(paintMark(assets + "/aestra-mark.svg", size), size);
}
void Hud::begin(float dt) {
    t.s.v.clear();
    used.clear();
    step = dt;
    ++frame;
    taken = {26 * k, 26 * k, 0, Y - 20 * k, Y - 30 * k}; // left, right, top, foot, low right
}
void Hud::end() {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(flat.id);
    glUniform2f(flat["uSize"], X, Y);
    glUniform1i(flat["uFont"], 0);
    glUniform1i(flat["uInk"], 1);
    glUniform1f(flat["uPx"], k);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, inks);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, t.tex);
    t.s.draw();
}
/// Flat shapes bring their own soft edge, one pixel wide, so the screen itself never needs smoothing.
void Hud::quad(V3 a, V3 b, V3 c, V3 d, const Ink& i) {
    const V3 p[4] = {a, b, c, d};
    V3 in[4], out[4];
    float turn = 0;
    for (int n = 0; n < 4; ++n)
        turn += cross(p[(n + 1) % 4] - p[n], p[(n + 2) % 4] - p[(n + 1) % 4]).z;
    for (int n = 0; n < 4; ++n) { // push each corner out along both its edges
        V3 e = p[n] - p[(n + 3) % 4], f = p[(n + 1) % 4] - p[n];
        const float le = std::hypot(e.x, e.y), lf = std::hypot(f.x, f.y), s = turn > 0 ? .5f : -.5f;
        e = le > .01f ? e * (s / le) : f * (s / std::max(.01f, lf));
        f = lf > .01f ? f * (s / lf) : e;
        const V3 push{e.y + f.y, -e.x - f.x, 0};
        in[n] = p[n] - push * .5f;
        out[n] = p[n] + push;
    }
    auto put = [&](V3 q, float k) { t.s.v.push_back({q.x, q.y, -1, -1, {i.c[0], i.c[1], i.c[2], i.c[3] * k}}); };
    for (int n : {0, 1, 2, 0, 2, 3})
        put(in[n], 1);
    for (int n = 0; n < 4; ++n) {
        const int m = (n + 1) % 4;
        put(in[n], 1);
        put(in[m], 1);
        put(out[m], 0);
        put(in[n], 1);
        put(out[m], 0);
        put(out[n], 0);
    }
}
void Hud::line(V3 a, V3 b, float width, const Ink& i) {
    const V3 d = b - a;
    const float l = std::hypot(d.x, d.y);
    if (l < 1e-3f)
        return;
    const V3 s{-d.y / l * width, d.x / l * width, 0}, e = d * (.5f / l);
    quad(a - s - e, b - s + e, b + s + e, a + s - e, i);
}
/// A strip from a to b with soft sides, `w` to either side of the middle, that may fade along its length.
void Hud::ribbon(V3 a, V3 b, float w, const Ink& c, float ka, float kb) {
    const float dx = b.x - a.x, dy = b.y - a.y, l = std::hypot(dx, dy);
    if (ka + kb <= 0 || l < 1e-3f)
        return;
    const float nx = -dy / l, ny = dx / l, core = std::max(.2f, w - .5f), rim = w + .7f;
    auto put = [&](V3 p, float side, float alpha) {
        t.s.v.push_back({p.x + nx * side, p.y + ny * side, -1, -1, {c.c[0], c.c[1], c.c[2], alpha}});
    };
    const float pa = c.c[3] * ka, pb = c.c[3] * kb;
    const float edges[3][4] = {{-rim, 0, -core, 1}, {-core, 1, core, 1}, {core, 1, rim, 0}};
    for (auto& e : edges) {
        put(a, e[0], pa * e[1]);
        put(b, e[0], pb * e[1]);
        put(b, e[2], pb * e[3]);
        put(a, e[0], pa * e[1]);
        put(b, e[2], pb * e[3]);
        put(a, e[2], pa * e[3]);
    }
}
void Hud::disc(V3 at, float r, const Ink& i) {
    auto put = [&](float a, float far, float k) {
        t.s.v.push_back(
            {at.x + std::cos(a) * far, at.y + std::sin(a) * far, -1, -1, {i.c[0], i.c[1], i.c[2], i.c[3] * k}});
    };
    constexpr int N = 12;
    for (int n = 0; n < N; ++n) {
        const float a = 6.2831853f * float(n) / N, b = 6.2831853f * float(n + 1) / N, in = std::max(0.f, r - .5f),
                    out = r + .7f;
        put(0, 0, 1);
        put(a, in, 1);
        put(b, in, 1);
        put(a, in, 1);
        put(b, in, 1);
        put(b, out, 0);
        put(a, in, 1);
        put(b, out, 0);
        put(a, out, 0);
    }
}
/// A round ground for the map, dark in the middle and soft at the edge.
void Hud::dish(V3 at, float r, const Ink& i) {
    const float e = r + 3 * k;
    for (int n : {0, 1, 2, 0, 2, 3}) {
        const float x = n == 1 || n == 2 ? e : -e, y = n > 1 ? e : -e;
        t.s.v.push_back({at.x + x,
                         at.y + y,
                         -1,
                         -1,
                         {i.c[0], i.c[1], i.c[2], i.c[3]},
                         {x / k, y / k, r / k, 0},
                         {float(Stuff::Round), 3}});
    }
}
void Hud::stroke(V3 a, V3 b, V3 c, V3 d, const Ink& i, Stuff s, int which) {
    const float w = (std::hypot(b.x - a.x, b.y - a.y) + std::hypot(c.x - d.x, c.y - d.y)) / 2,
                h = (std::hypot(d.x - a.x, d.y - a.y) + std::hypot(c.x - b.x, c.y - b.y)) / 2;
    // The corners stray, never out of the room the shape was given by more than a hair
    const float stray = std::min(2.6f * k, .07f * std::min(w, h));
    V3 p[4] = {a, b, c, d};
    for (int n = 0; n < 4; ++n) {
        p[n].x += (hash2(which * 4 + n, 11) - .5f) * stray;
        p[n].y += (hash2(which * 4 + n, 29) - .5f) * stray;
    }
    const float q[4][2] = {{0, 0}, {w / k, 0}, {w / k, h / k}, {0, h / k}};
    for (int n : {0, 1, 2, 0, 2, 3})
        t.s.v.push_back({p[n].x,
                         p[n].y,
                         -1,
                         -1,
                         {i.c[0], i.c[1], i.c[2], i.c[3]},
                         {q[n][0], q[n][1], w / k, h / k},
                         {float(s), float(which % 97)}});
}
void Hud::slab(float x, float y, float w, float h, const Ink& i, int which) {
    const float lean = h * kLean;
    const bool night = i.c[0] < .1f && i.c[1] < .1f,
               paper = i.c[0] == ink::Paper.c[0] && i.c[1] == ink::Paper.c[1] && i.c[3] > .4f;
    stroke({x + lean, y, 0}, {x + w + lean, y, 0}, {x + w, y + h, 0}, {x, y + h, 0}, i,
           night                 ? Stuff::Wash
           : paper && h > 20 * k ? Stuff::Paper
                                 : Stuff::Paint,
           which);
}
std::string Hud::clock(float s) const {
    char b[32];
    snprintf(b, sizeof b, "%d:%05.2f", int(s) / 60, double(s - float(int(s) / 60 * 60)));
    return b;
}
void Hud::loading(float done, float time, const char* what) {
    const float in = smooth(0, .7f, time), size = mark.w, cx = X / 2, cy = Y * .44f;
    t.rect(0, 0, X, Y, ink::Night);
    // The mark arrives as a sweep of light from its foot to its tip, then breathes while the world is made
    const float x = std::floor(cx - size / 2), y = std::floor(cy - size / 2);
    constexpr int kBands = 24;
    for (int b = 0; b < kBands; ++b) {
        const float a = float(b) / kBands, c = float(b + 1) / kBands,
                    lit = smooth(1 - a - .15f, 1 - a + .25f, in * 1.4f);
        const float shine = std::exp(-std::pow((a - 1.3f + std::fmod(time * .45f, 1.8f)) * 5, 2.f)) * .5f;
        const Ink v{
            {mix(ink::Violet.c[0], 1, shine), mix(ink::Violet.c[1], 1, shine), mix(ink::Violet.c[2], 1, shine), lit}};
        const float q[4][2] = {
            {x, y + size * a}, {x + size, y + size * a}, {x + size, y + size * c}, {x, y + size * c}};
        const float u[4][2] = {{mark.u0, mix(mark.v0, mark.v1, a)},
                               {mark.u1, mix(mark.v0, mark.v1, a)},
                               {mark.u1, mix(mark.v0, mark.v1, c)},
                               {mark.u0, mix(mark.v0, mark.v1, c)}};
        t.poly(q, u, v);
    }
    const float w = 220 * k, by = cy + size * .5f + 56 * k, on = smooth(.6f, 1.2f, time);
    t.rect(cx - w / 2, by, w, 2 * k, ink::Faint.fade(on));
    t.rect(cx - w / 2, by, w * clamp01(done), 2 * k, ink::Paper.fade(on));
    t.text(t.small, cx, by + 30 * k, what, ink::Dim.fade(on), .5f);
}
/// Night coming down from the top edge, all the way across, so it reads as sky and not as a smudge.
void Hud::fall(float from, float to, float dark) {
    constexpr int N = 6;
    auto put = [&](float x, float s) {
        const float a = 1 - s;
        t.s.v.push_back(
            {x, mix(from, to, s), -1, -1, {ink::Night.c[0], ink::Night.c[1], ink::Night.c[2], dark * a * a}});
    };
    for (int i = 0; i < N; ++i) {
        const float a = float(i) / N, b = float(i + 1) / N;
        put(0, a), put(X, a), put(X, b), put(0, a), put(X, b), put(0, b);
    }
}
/// A pool of night behind words, thinning out to nothing on all sides.
void Hud::shade(float x, float y, float w, float h, float dark) {
    auto put = [&](float a, float b, float d) {
        t.s.v.push_back({x + a * w, y + b * h, -1, -1, {ink::Night.c[0], ink::Night.c[1], ink::Night.c[2], d}});
    };
    // An oval that thins out in rings, so it has no edge and no corners even on a bright sky
    constexpr float ring[] = {0, .30f, .55f, .78f, 1}, thin[] = {1, .82f, .45f, .14f, 0};
    constexpr int N = 24;
    for (int n = 0; n < N; ++n) {
        const float a = 6.2831853f * float(n) / N, b = 6.2831853f * float(n + 1) / N, ax = std::cos(a),
                    ay = std::sin(a), bx = std::cos(b), by = std::sin(b);
        for (int r = 0; r < 4; ++r) {
            const float in = ring[r], out = ring[r + 1], di = dark * thin[r], d = dark * thin[r + 1];
            put(ax * in, ay * in, di), put(ax * out, ay * out, d), put(bx * out, by * out, d);
            if (r)
                put(ax * in, ay * in, di), put(bx * out, by * out, d), put(bx * in, by * in, di);
        }
    }
}
void Hud::chart(const World& w, const Route& route, float x, float y, float width, float height) {
    V3 lo{1e9f, 0, 1e9f}, hi{-1e9f, 0, -1e9f};
    for (const RoadPoint& p : route.p) {
        lo = {std::min(lo.x, p.p.x), 0, std::min(lo.z, p.p.z)};
        hi = {std::max(hi.x, p.p.x), 0, std::max(hi.z, p.p.z)};
    }
    const V3 mid = (lo + hi) * .5f;
    const float zoom = .84f * std::min(width / std::max(300.f, hi.x - lo.x), height / std::max(300.f, hi.z - lo.z));
    auto on = [&](V3 p) { return V3{x + width / 2 + (p.x - mid.x) * zoom, y + height / 2 + (p.z - mid.z) * zoom, 0}; };
    auto inside = [&](V3 q) {
        return smooth(0, 40 * k, std::min({q.x - x, x + width - q.x, q.y - y, y + height - q.y}));
    };
    const int stride = std::max(4, int(3 / (zoom * World::kStep)));
    for (const Road& r : w.roads)
        for (int i = 0; i + (r.loop ? 0 : 1) < int(r.p.size()); i += stride) {
            const V3 a = on(r.at(i).p), b = on(r.at(i + stride).p);
            if (const float in = std::min(inside(a), inside(b)); in > 0)
                line(a, b, (r.isStreet() ? .6f : 1.f) * k, ink::Paper.fade(.22f * in));
        }
    const int n = int(route.p.size());
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < (route.loop ? n : n - 1); i += stride)
            line(on(route.at(i).p), on(route.at(i + stride).p), (pass ? 2.2f : 4.4f) * k,
                 pass ? ink::Hot : ink::Night.fade(.7f));
    disc(on(route.at(kStartLine).p), 6 * k, ink::Night);
    disc(on(route.at(kStartLine).p), 4 * k, ink::Paper);
}
