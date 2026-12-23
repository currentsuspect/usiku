#include "app/hud.hpp"

#include "app/icons.hpp"
#include "render/logo.hpp"
#include "render/shaders.hpp"
Hud::Hud(int width, int height, const std::string& assets)
    : X(float(width)), Y(float(height)), k(float(height) / 768), flat{program(kHudV, kHudF)} {
    t.load(k);
    const int size = int(150 * k);
    mark = t.picture(paintMark(assets + "/aestra-mark.svg", size), size);
}
void Hud::begin() {
    t.s.v.clear();
}
void Hud::end() {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(flat.id);
    glUniform2f(flat["uSize"], X, Y);
    glUniform1i(flat["uFont"], 0);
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
void Hud::slab(float x, float y, float w, float h, const Ink& i) {
    const float lean = h * .22f;
    quad({x + lean, y, 0}, {x + w + lean, y, 0}, {x + w - lean * 0, y + h, 0}, {x, y + h, 0}, i);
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
void Hud::driving(const Game& g, V3 heading, V3 at, V3 facing, float dt) {
    // By day the picture is as bright as the words: give each corner a little evening of its own
    if (const float day = g.sky.day(); day > .02f) {
        fall(0, 150 * k, .56f * day);
        shade(X - 170 * k, Y - 96 * k, 300 * k, 105 * k, .46f * day);
        shade(150 * k, Y - 150 * k, 230 * k, 165 * k, .44f * day);
    }
    // Before any words: what is drawn after them would dim them too
    if (message > 0 && g.mode == Game::Mode::Drive && !g.guide.on() && !g.foot.out() && !g.nearby() && !g.tapes.near &&
        !g.rivalry.them)
        fall(0, 300 * k, .62f * std::min(1.f, message));
    if (!g.foot.out())
        dial(g);
    minimap(g, at, heading, facing);
    if (g.race)
        racing(g);
    if (g.slideShown > 40 && g.slideAge < 1.6f) {
        t.text(t.mid, X / 2, 96 * k, "Slide " + std::to_string(int(g.slideShown)),
               ink::Hot.fade(g.slideAge < .7f ? 1.f : 1 - (g.slideAge - .7f) / .9f), .5f, true);
        if (g.slideAge < .1f)
            t.text(t.small, X / 2, 120 * k, std::to_string(int(std::fabs(g.car.drift()) * 57.3f + .5f)) + " degrees",
                   ink::Dim, .5f);
    }
    if (g.mode == Game::Mode::Drive)
        law(g, dt), tapes(g, dt), rival(g), finished(g);
    if (g.mode == Game::Mode::Drive && g.guide.on())
        turning(g);
    if (g.mode == Game::Mode::Drive) {
        t.text(t.small, 44 * k, 54 * k, "KES " + Hud::money(g.me.money), ink::Paper);
        const float day = g.sky.day();
        const Ink soft = ink::Paper.fade(mix(.58f, .86f, day));
        t.text(t.small, 44 * k, 78 * k, "Level " + std::to_string(g.me.level()), soft);
        t.text(t.small, X - 48 * k, 54 * k, g.world.placeName(at.x, at.z), soft, 1);
        const int minutes = int(g.sky.hour() * 60) / 10 * 10; // tens are enough: nobody here is in that much of a hurry
        char hour[8];
        snprintf(hour, sizeof hour, "%02d:%02d", minutes / 60 % 24, minutes % 60);
        t.text(t.small, X - 48 * k, 78 * k, hour, ink::Paper.fade(mix(.48f, .80f, day)), 1);
        if (const Event* e = g.nearby()) {
            t.text(t.mid, X / 2, Y - 130 * k, e->name, ink::Paper, .5f);
            if (g.open(*e))
                keys(X / 2, Y - 96 * k, {{"Enter", kindName(e->kind)}}, .5f);
            else
                t.text(t.small, X / 2, Y - 102 * k, "Opens at level " + std::to_string(e->level) + ".", ink::Hot, .5f);
        } else if (g.again() && g.car.speed() < 45) {
            keys(X / 2, Y - 96 * k, {{"Enter", "race it again"}}, .5f, smooth(12, 11, g.finish.since));
        } else if (message > 0 && !g.guide.on() && !g.foot.out() && !g.tapes.near && !g.rivalry.them) {
            message -= g.gas > 0 ? dt : 0;
            const float a = std::min(1.f, message);
            // Lit windows can be right behind the words: a strip of night that fades out to both sides
            keys(X / 2, Y * .17f,
                 {{"WASD", "drive"}, {"Space", "handbrake"}, {"R", "back on the road"}, {"F", "get out"}}, .5f, a);
            keys(X / 2, Y * .17f + 36 * k, {{"M", "map"}, {"C", "camera"}, {"B", "look back"}, {"Esc", "menu"}}, .5f,
                 a);
        }
    }
}
/// The next turn: which way, how far, onto what.
void Hud::turning(const Game& g) {
    const Guide::Turn& n = g.guide.next;
    const float x = X / 2, y = 62 * k, soon = n.way && n.way != 2 ? smooth(160, 60, n.metres) : 0;
    const Icon sign = n.way == 2 ? Icon::Back : n.way < 0 ? Icon::Left : n.way > 0 ? Icon::Right : Icon::Ahead;
    auto far = [](float m) {
        char b[24];
        if (m < 950)
            snprintf(b, sizeof b, "%d m", int(m / 10 + .5f) * 10);
        else
            snprintf(b, sizeof b, "%.1f km", double(m / 1000));
        return std::string(b);
    };
    const std::string what = n.way == 2 ? "Turn round" : far(n.metres),
                      onto = n.way && n.way != 2 ? n.onto : g.guide.name;
    const float w = std::max(t.width(t.mid, what), t.width(t.small, onto)) + 62 * k, left = x - w / 2;
    if (const float day = g.sky.day(); day > .5f)
        fall(0, 170 * k, .50f * day);
    else
        shade(x, y + 2 * k, w * .5f + 130 * k, 52 * k, .72f);
    const Ink c{{mix(ink::Paper.c[0], ink::Hot.c[0], soon), mix(ink::Paper.c[1], ink::Hot.c[1], soon),
                 mix(ink::Paper.c[2], ink::Hot.c[2], soon), 1}};
    icon(*this, sign, left + 20 * k, y, (32 + 5 * soon) * k, c);
    t.text(t.mid, left + 54 * k, y + 2 * k, what, c, 0, true);
    t.text(t.small, left + 54 * k, y + 24 * k, onto, ink::Dim);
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
void Hud::dial(const Game& g) {
    const float rx = X - 48 * k, by = Y - 46 * k, w = 252 * k, x0 = rx - w, y0 = by + 14 * k,
                top = g.car.s.redline + 300;
    t.text(t.big, rx - 64 * k, by, std::to_string(int(g.car.speed() * 3.6f + .5f)), ink::Paper, 1, true);
    t.text(t.small, rx - 54 * k, by, "km/h", ink::Dim);
    const bool high = g.car.rpm > g.car.s.redline - 400;
    t.text(t.mid, rx - 54 * k, by - 34 * k, g.car.gear < 0 ? "R" : std::to_string(g.car.gear),
           high ? ink::Red : ink::Hot);
    if (!g.hands.automatic)
        t.text(t.small, rx - 26 * k, by - 34 * k, "M", ink::Dim);
    constexpr int N = 40;
    for (int i = 0; i < N; ++i) {
        const float at = float(i + 1) / N * top, step = w / N;
        t.rect(std::floor(x0 + float(i) * step), y0, std::floor(step - 2 * k), 7 * k,
               g.car.rpm < at               ? ink::Faint
               : at > g.car.s.redline - 500 ? ink::Red
                                            : ink::Paper);
    }
}
void Hud::racing(const Game& g) {
    const Race& r = *g.race;
    const Kind kind = r.event.kind;
    const float left = 44 * k;
    if (kind != Kind::Clock && kind != Kind::Drift) {
        const std::string p = std::to_string(r.place());
        t.text(t.title, left, 92 * k, p, ink::Paper);
        t.text(t.small, left + t.width(t.title, p) + 8 * k, 92 * k, "of " + std::to_string(r.all.size()), ink::Dim);
        t.text(t.small, left, 120 * k, clock(r.time), ink::Dim, 0, true);
    } else {
        t.text(t.title, left, 92 * k,
               kind == Kind::Clock ? clock(std::max(0.f, r.target - r.time)) : std::to_string(int(r.score + r.slide)),
               kind == Kind::Clock && r.target - r.time < 10 ? ink::Red : ink::Paper, 0, true);
        t.text(t.small, left, 120 * k, kind == Kind::Clock ? "left" : "of " + std::to_string(int(r.target)) + " points",
               ink::Dim);
    }
    if (r.route.loop && r.event.laps > 1)
        t.text(t.mid, X - 48 * k, 66 * k, "Lap " + std::to_string(r.lap()) + " of " + std::to_string(r.event.laps),
               ink::Paper, 1);
    else
        t.text(t.mid, X - 48 * k, 66 * k, std::to_string(int(r.share() * 100)) + "%", ink::Paper, 1, true);
    if (r.stage == Race::Stage::Grid && r.countdown < 3) {
        const float f = r.countdown - std::floor(r.countdown);
        t.text(t.big, X / 2, Y * .36f, std::to_string(int(r.countdown) + 1), ink::Paper.fade(smooth(0, .25f, f)), .5f);
    } else if (r.stage == Race::Stage::Running && r.time < 1)
        t.text(t.title, X / 2, Y * .36f, "Go", ink::Hot.fade(1 - r.time), .5f);
    if (r.all[0].lost > 1.5f || r.all[0].still > 7)
        t.text(t.small, X / 2, Y - 90 * k, "R puts you back on the road.", ink::Hot, .5f);
    // Who is just ahead and just behind
    if (r.stage == Race::Stage::Running && !r.rivals.empty() && g.mode == Game::Mode::Race) {
        const Rival *front = nullptr, *back = nullptr;
        float f = 1e9f, b = 1e9f;
        for (size_t n = 0; n < r.rivals.size(); ++n) {
            const float gap = (r.all[n + 1].done - r.all[0].done) * World::kStep;
            if (gap > 0 && gap < f)
                f = gap, front = r.rivals[n].get();
            if (gap <= 0 && -gap < b)
                b = -gap, back = r.rivals[n].get();
        }
        if (front)
            t.text(t.small, left, 152 * k, front->name + "  +" + std::to_string(int(f)) + " m", ink::Paper);
        if (back)
            t.text(t.small, left, (front ? 174 : 152) * k, back->name + "  -" + std::to_string(int(b)) + " m",
                   ink::Dim);
    }
}
/// The map: only the roads, turning with you, clear just ahead and almost gone at the rim. No frame.
void Hud::minimap(const Game& g, V3 at, V3 heading, V3 facing) {
    const float rad = 118 * k, cx = 150 * k, cy = Y - 150 * k,
                zoom = k * (g.foot.out() ? .85f : mix(.42f, .25f, clamp01(g.car.speed() / 65)));
    const V3 f = norm(V3{heading.x, 0, heading.z}), r{-f.z, 0, f.x}, mid = at + f * (rad * .30f / zoom);
    auto on = [&](V3 p) {
        const V3 d = p - mid;
        return V3{cx + dot(d, r) * zoom, cy - dot(d, f) * zoom, 0};
    };
    auto rim = [&](V3 q) { return smooth(rad, rad * .55f, std::hypot(q.x - cx, q.y - cy)); };
    auto ribbon = [&](V3 a, V3 b, float w, const Ink& c) { this->ribbon(a, b, w * k, c, rim(a), rim(b)); };
    const World& w = g.world;
    const float reach = rad / zoom;
    for (int pass = 0; pass < 2; ++pass)
        for (int tz = w.tileOf(mid.z - reach); tz <= w.tileOf(mid.z + reach); ++tz)
            for (int tx = w.tileOf(mid.x - reach); tx <= w.tileOf(mid.x + reach); ++tx)
                for (auto& [n, from] : w.roadsIn(tx, tz)) {
                    const Road& road = w.roads[size_t(n)];
                    const bool big = road.kind == RoadKind::Highway || road.kind == RoadKind::Avenue,
                               mine = !g.race && n == g.car.here.road;
                    const Ink c = pass ? ink::Paper.fade(mine ? .75f : big ? .46f : .28f) : Ink{{0, 0, .02f, .26f}};
                    for (int i = from; i < from + 24; i += 4)
                        ribbon(on(road.at(i).p), on(road.at(i + 4).p), (big ? 2.f : 1.4f) + (pass ? 0 : 2), c);
                }
    if (g.race || g.guide.on()) {
        const Route& way = g.race ? g.race->route : g.guide.route;
        const int here = g.race ? g.race->all[0].at : g.guide.at, n = int(way.p.size());
        for (int i = -20; i < 320; i += 4) {
            if (!way.loop && (here + i < 0 || here + i + 4 >= n))
                continue;
            const RoadPoint& a = way.at(here + i);
            const float tight = smooth(1 / 80.f, 1 / 22.f, std::fabs(a.curve)),
                        dim = i < 0 ? .3f : mix(1, .5f, float(i) / 320);
            ribbon(on(a.p), on(way.at(here + i + 4).p), 2.6f,
                   {{1, mix(.86f, .42f, tight), mix(.62f, .14f, tight), dim}});
        }
    }
    auto spot = [&](V3 p, float size, const Ink& c) {
        const V3 q = on(p);
        if (const float a = rim(q); a > 0)
            disc(q, size * k, c.fade(a));
    };
    for (const Mover& m : g.traffic.all)
        spot(m.pos, m.ride == Ride::Boda ? 1.8f : 2.6f, ink::Paper.fade(.5f));
    if (g.police.state == Police::State::Search) { // where they will be looking
        const V3 q = on(g.police.last);
        for (int i = 0; i < 28; i += 2) {
            const float a = .2243995f * float(i), b = a + .2243995f, r = 90 * zoom;
            ribbon(q + V3{std::cos(a) * r, std::sin(a) * r, 0}, q + V3{std::cos(b) * r, std::sin(b) * r, 0}, 1.8f,
                   ink::Red.fade(.8f));
        }
    }
    for (auto& c : g.police.cops)
        if (!c->wreck)
            spot(c->car.pos, 4.2f,
                 g.police.state == Police::State::Quiet ? ink::Dim
                 : std::fmod(throb, .5f) < .25f         ? ink::Red
                                                        : Ink{{.35f, .52f, 1, 1}});
    if (g.race)
        for (auto& v : g.race->rivals)
            spot(v->car.pos, 4, ink::Hot);
    else
        for (const Event& e : events()) { // race starts show at the rim too, so there is always somewhere to go
            if (g.work.now || g.rivalry.on())
                break;
            const V3 d = g.startOf(e) - mid;
            const float l = std::max(1.f, len(d)), edge = reach * .62f;
            const V3 q = on(l > edge ? mid + d * (edge / l) : g.startOf(e));
            if (l < 2600)
                disc(q, (l > edge ? 2.6f : 4.5f) * k,
                     g.open(e) ? ink::Violet.fade(l > edge ? .55f : 1) : ink::Dim.fade(.35f));
        }
    if (g.rivalry.them) { // whoever is out tonight: easy to tell from the rest, and easy to find
        const V3 p = g.rivalry.them->car.pos, d = p - mid;
        const float l = std::max(1.f, len(d)), edge = reach * .62f;
        const V3 q = on(l > edge ? mid + d * (edge / l) : p);
        disc(q, 8 * k, ink::Night.fade(.75f));
        icon(*this, Icon::Duel, q.x, q.y, 11 * k, ink::Hot);
    }
    if (g.foot.out()) { // the car, waiting where you left it
        const V3 d = g.car.pos - mid;
        const float l = std::max(1.f, len(d)), edge = reach * .62f;
        const V3 q = on(l > edge ? mid + d * (edge / l) : g.car.pos);
        disc(q, 7 * k, ink::Night.fade(.75f));
        icon(*this, Icon::Race, q.x, q.y, 9 * k, ink::Paper);
    }
    for (size_t i = 1; i < g.foot.folk.all.size(); ++i)
        if (const Body& o = g.foot.folk.all[i]; !o.out)
            spot(o.pos, 3.2f, ink::Red);
    if (!g.race && !g.work.now)
        for (const Job& j : jobs())
            if (g.work.open(j, g.me) && !g.me.jobs.contains(j.id)) { // someone with work
                const V3 p = g.work.stands(j), d = p - mid;
                const float l = std::max(1.f, len(d)), edge = reach * .62f;
                if (l < 1800) {
                    const V3 q = on(l > edge ? mid + d * (edge / l) : p);
                    icon(*this, Icon::Job, q.x, q.y, (l > edge ? 9 : 13) * k, ink::Teal);
                }
            }
    const V3 q = on(at), h{dot(facing, r), -dot(facing, f), 0}, s{-h.y, h.x, 0};
    for (int pass = 0; pass < 2; ++pass) {
        const float z = 7.5f * k * (pass ? 1.f : 1.55f);
        quad(q + h * (z * 1.25f), q - h * (z * .8f) - s * (z * .8f), q - h * (z * .35f),
             q - h * (z * .8f) + s * (z * .8f), pass ? ink::Hot : Ink{{.02f, .02f, .03f, .55f}});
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
