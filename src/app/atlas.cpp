#include "app/atlas.hpp"

#include "render/shaders.hpp"
#include "render/tilemesh.hpp"
namespace {
const char* kSheetF = R"(#version 330 core
in vec2 u; in vec4 c; out vec4 o; uniform sampler2D uFont; void main() { o = vec4(texture(uFont, u).rgb, 1.0) * c; })";
constexpr float kFar = .052f, kClose = 1.1f;
} // namespace
std::vector<unsigned char> Atlas::paint(const World& w) {
    std::vector<unsigned char> px(size_t(kSize * kSize * 3));
    const float step = 2 * World::kReach / kSize;
    std::vector<float> hi(size_t(kSize * kSize));
    for (int j = 0; j < kSize; ++j)
        for (int i = 0; i < kSize; ++i)
            hi[size_t(j * kSize + i)] =
                w.height((float(i) + .5f) * step - World::kReach, (float(j) + .5f) * step - World::kReach);
    for (int j = 0; j < kSize; ++j)
        for (int i = 0; i < kSize; ++i) {
            const float x = (float(i) + .5f) * step - World::kReach, z = (float(j) + .5f) * step - World::kReach;
            auto H = [&](int a, int b) {
                return hi[size_t(std::clamp(b, 0, kSize - 1) * kSize + std::clamp(a, 0, kSize - 1))];
            };
            const float h = H(i, j);
            // Night ink for the ground, lit from the north-west, with a trace of what grows there and a fine line every
            // 40 m
            const V3 n = norm(V3{H(i - 1, j) - H(i + 1, j), 2 * step * .42f, H(i, j - 1) - H(i, j + 1)});
            const float lit = clamp01(dot(n, norm(V3{-.6f, .62f, -.5f})));
            const V3 b = w.biome(x, z);
            V3 c = mix(V3{.115f, .105f, .165f}, V3{.235f, .160f, .150f}, b.y);
            c = mix(c, V3{.080f, .155f, .140f}, b.z);
            c = mix(c, V3{.150f, .125f, .200f}, b.x);
            c = c * (.62f + 1.75f * lit * lit);
            const float line = std::fabs(h / 40 - std::round(h / 40)) * 40 /
                               std::max(.6f, std::hypot(H(i + 1, j) - H(i - 1, j), H(i, j + 1) - H(i, j - 1)) * .5f);
            c = c + V3{.085f, .075f, .100f} * (h > 4 ? smooth(.9f, .2f, line) : 0.f);
            float level = 0;
            const float wet = std::max(smooth(1.2f, -1.2f, h), smooth(16, 5, w.river(x, z, level)));
            c = mix(c, mix(V3{.075f, .190f, .270f}, V3{.030f, .082f, .140f}, smooth(0, -13, h)), wet);
            c = c + V3{.10f, .15f, .17f} * (smooth(2.4f, .3f, std::fabs(h)) * smooth(3000, 3600, x)); // the shoreline
            const float rim = smooth(0, 500, World::kReach - std::max(std::fabs(x), std::fabs(z)));
            c = mix(V3{.03f, .025f, .04f}, c, rim);
            unsigned char* o = &px[size_t((j * kSize + i) * 3)];
            o[0] = (unsigned char)(clamp01(c.x) * 255 + .5f);
            o[1] = (unsigned char)(clamp01(c.y) * 255 + .5f);
            o[2] = (unsigned char)(clamp01(c.z) * 255 + .5f);
        }
    return px;
}
Atlas::Atlas(const World& world, const std::vector<unsigned char>& picture) : w(world), flat{program(kHudV, kSheetF)} {
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, kSize, kSize, 0, GL_RGB, GL_UNSIGNED_BYTE, picture.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    for (GLenum a : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T})
        glTexParameteri(GL_TEXTURE_2D, a, GL_CLAMP_TO_EDGE);
    sheet.make(6, {2, 2, 4});
}
void Atlas::open(const Game& g) {
    on = true;
    age = 0;
    mid = g.at();
    speed = {};
    wanted = .20f;
    zoom = .15f; // arrives by leaning in
    gather(g);
}
void Atlas::gather(const Game& g) {
    pins.clear();
    if (g.busy()) { // where you are going, and nothing else
        if (const Place* p = g.work.goal())
            pins.push_back({p->door, Icon::Job, ink::Hot, p->name, p->about, ""});
        else if (g.guide.on())
            pins.push_back({g.guide.goal, Icon::Goal, ink::Hot, "Behind the shops", "The radio breaks up here.", ""});
        return;
    }
    for (const Place& p : g.spots)
        pins.push_back({p.door, !strcmp(p.id, "garage") ? Icon::Garage : Icon::Spot, ink::Paper, p.name, p.about, ""});
    for (const Job& j : jobs()) { // work that is there to be had
        const Place* p = g.work.place(j.from);
        if (!p || !g.work.open(j, g.me) || g.me.jobs.contains(j.id) || g.work.now)
            continue;
        for (Pin& q : pins)
            if (q.name == p->name) {
                q.icon = Icon::Job;
                q.ink = ink::Teal;
                q.about = std::string(j.who) + " has work for you. " + p->about;
                q.note = std::string(j.title) + "    KES " + Hud::money(j.pay);
            }
    }
    for (const Dare& d : g.dares.all) {
        const int have = g.dares.stars(d, g.me);
        if (d.kind == Dare::Sight) { // not told what it is until you have been
            bool there = false;
            for (const Place& p : g.spots)
                there |= std::hypot(p.door.x - d.at.x, p.door.z - d.at.z) < 90;
            if (!there || !have)
                pins.push_back({d.at, Icon::Find, have ? ink::Dim : ink::Teal, have ? d.name : "Something worth seeing",
                                have ? d.about : "You will know it when you are there.", have ? "Seen" : "One star",
                                true});
            continue;
        }
        const auto had = g.me.dares.find(d.id);
        const char* unit = d.kind == Dare::Fast ? " km/h" : " points";
        pins.push_back({d.at, d.kind == Dare::Fast ? Icon::Clock : Icon::Slide, have == 3 ? ink::Dim : ink::Teal,
                        d.name, d.about,
                        std::to_string(have) + " of 3 stars" +
                            (had == g.me.dares.end() ? "" : "    Best " + std::to_string(had->second)) +
                            (have < 3 ? "    Next at " + std::to_string(d.need[size_t(have)]) + unit : ""),
                        true});
    }
    for (const Tape& t : g.tapes.all) { // circles round those heard of, the cassette itself once it is yours
        const auto k = g.me.tapes.find(t.id);
        if (k == g.me.tapes.end())
            continue;
        const bool mine = k->second == 2;
        const std::string set = std::string(t.region) + "    " + std::to_string(g.tapes.found(g.me, t.region)) +
                                " of " + std::to_string(g.tapes.count(t.region));
        pins.push_back({mine ? t.at : g.tapes.circle(t), Icon::Tape, mine ? ink::Dim : ink::Rose,
                        mine ? t.title : "A tape, somewhere in here", mine ? "Found" : t.clue, set, true,
                        mine ? 0.f : Tapes::kCircle});
    }
    for (const Driver& d : drivers()) { // whose ground is whose, once they would bother with you
        if (g.me.level() < d.level)
            continue;
        const auto had = g.me.rivals.find(d.id);
        const int n = had == g.me.rivals.end() ? 0 : had->second;
        pins.push_back({{d.x, 0, d.z + 60},
                        Icon::Duel,
                        n >= Rivalry::kEnough ? ink::Dim : ink::Hot,
                        d.name,
                        d.about,
                        n >= Rivalry::kEnough ? "Nothing left to prove"
                                              : "Beaten " + std::to_string(n) + " of " +
                                                    std::to_string(Rivalry::kEnough) + "    Cruises round here"});
    }
    for (const Event& e : events()) {
        const auto had = g.me.results.find(e.id);
        const bool free = g.open(e), won = had != g.me.results.end() && had->second.place == 1;
        pins.push_back({g.startOf(e), free ? iconOf(e.kind) : Icon::Lock, free ? ink::Violet : ink::Dim, e.name, e.tale,
                        !free
                            ? "Opens at level " + std::to_string(e.level)
                            : std::string(kindName(e.kind)) + "    KES " + Hud::money(e.prize) + (won ? "    Won" : ""),
                        free});
    }
}
void Atlas::choose(Game& g) {
    if (g.busy())
        return;
    const V3 to = over >= 0 ? pins[size_t(over)].at : mid;
    g.guide.to(g.at(), g.facing(), to, over >= 0 ? pins[size_t(over)].name : w.placeName(to.x, to.z));
}
void Atlas::draw(Hud& h, const Game& g, const Push& push, float dt) {
    if (!on)
        return;
    const float k = h.k, in = smooth(0, .22f, age += dt);
    Text& t = h.t;
    // Sliding has a little weight, and lets go near something worth pointing at
    wanted = std::clamp(wanted * std::exp(push.zoom * dt * 2.2f), kFar, kClose);
    zoom += (wanted - zoom) * (1 - std::exp(-dt * 9));
    const V3 ask = V3{push.x, 0, push.y} * (760 / zoom);
    speed += (ask - speed) * (1 - std::exp(-dt * 9));
    mid += speed * dt;
    mid.x = std::clamp(mid.x, -World::kReach, World::kReach);
    mid.z = std::clamp(mid.z, -World::kReach, World::kReach);
    const float z = zoom * k, cx = h.X * .5f, cy = h.Y * .5f;
    auto put = [&](V3 p) { return V3{cx + (p.x - mid.x) * z, cy + (p.z - mid.z) * z, 0}; };
    over = -1;
    float near = 34 * k;
    for (size_t i = 0; i < pins.size(); ++i) {
        const V3 q = put(pins[i].at);
        if (const float d = std::hypot(q.x - cx, q.y - cy); d < near)
            near = d, over = int(i);
    }
    still = push.x || push.y ? 0 : still + dt;
    if (over >= 0 && still > .05f)
        mid +=
            (V3{pins[size_t(over)].at.x, 0, pins[size_t(over)].at.z} - V3{mid.x, 0, mid.z}) * (1 - std::exp(-dt * 10));
    { // the painted land, straight to the screen; everything else goes on top with the rest of the flat drawing
        const float half = World::kReach, x0 = cx + (-half - mid.x) * z, x1 = cx + (half - mid.x) * z,
                    y0 = cy + (-half - mid.z) * z, y1 = cy + (half - mid.z) * z;
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        if (in >= 1) {
            glClearColor(ink::Night.c[0], ink::Night.c[1], ink::Night.c[2], 1);
            glClear(GL_COLOR_BUFFER_BIT);
        }
        glUseProgram(flat.id);
        glUniform2f(flat["uSize"], h.X, h.Y);
        glUniform1i(flat["uFont"], 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        sheet.v.clear();
        const float a = in;
        for (int c : {0, 1, 2, 0, 2, 3})
            sheet.v.push_back({c == 0 || c == 3 ? x0 : x1,
                               c < 2 ? y0 : y1,
                               c == 0 || c == 3 ? 0.f : 1.f,
                               c < 2 ? 0.f : 1.f,
                               {1, 1, 1, a}});
        sheet.draw();
    }
    auto seen = [&](V3 q, float pad) { return q.x > -pad && q.y > -pad && q.x < h.X + pad && q.y < h.Y + pad; };
    // Roads: fewer points and no back streets from far away
    const int stride = std::clamp(int(9 * k / (z * World::kStep)), 3, 60);
    const float streets = smooth(.085f, .20f, zoom);
    for (int pass = 0; pass < 2; ++pass)
        for (const Road& r : w.roads) {
            const bool big = r.kind == RoadKind::Highway || r.kind == RoadKind::Avenue,
                       track = r.kind == RoadKind::Track;
            const float show = r.kind == RoadKind::Street ? streets : 1;
            const float wide = std::max((big ? 1.5f : track ? .7f : 1.f) * k, r.half * z * .8f);
            if (show <= 0 || (!pass && zoom < .1f))
                continue;
            const Ink c = pass ? (big ? Ink{{.93f, .80f, .66f, .80f}} : Ink{{.80f, .74f, .78f, track ? .34f : .50f}})
                               : ink::Night.fade(.55f);
            for (int i = 0; i < int(r.p.size()) - (r.loop ? 0 : 1); i += stride) {
                const V3 a = put(r.at(i).p), b = put(r.at(i + stride).p);
                if (seen(a, 60 * k) || seen(b, 60 * k))
                    h.ribbon(a, b, wide + (pass ? 0 : 1.6f * k), c.fade(show * in));
            }
        }
    if (g.guide.on()) {
        const Route& way = g.guide.route;
        for (int pass = 0; pass < 2; ++pass)
            for (int i = g.guide.at; i + 1 < int(way.p.size()); i += stride) {
                const V3 a = put(way.at(i).p), b = put(way.at(i + stride).p);
                if (seen(a, 60 * k) || seen(b, 60 * k))
                    h.ribbon(a, b, (pass ? 2.4f : 4.6f) * k, (pass ? ink::Hot : ink::Night.fade(.7f)).fade(in));
            }
        const V3 q = put(g.guide.goal);
        icon(h, Icon::Goal, q.x, q.y, (26 + 2.5f * std::sin(age * 4)) * k, ink::Hot.fade(in));
    }
    if (zoom < .26f) { // names of the regions, while the view is wide enough to need them
        const struct {
            const char* name;
            float x, z;
        } names[] = {{"Jiji", 0, 60},
                     {"Majani Highlands", 760, -3900},
                     {"Mji Mkongwe", 3700, 1330},
                     {"The Escarpment", -1800, -700},
                     {"Jangwa", -3650, 1900},
                     {"Chumvi", -5150, 1250},
                     {"Mlima Moto", -3900, -5150},
                     {"Nyanda Plains", 900, 2700}};
        const float a = smooth(.26f, .18f, zoom) * in;
        for (auto& n : names) {
            const V3 q = put({n.x, 0, n.z});
            if (seen(q, 0))
                t.text(t.small, q.x, q.y, n.name, ink::Paper.fade(.62f * a), .5f);
        }
    }
    for (size_t i = 0; i < pins.size(); ++i) {
        const Pin& p = pins[i];
        const V3 q = put(p.at);
        if (!seen(q, 20 * k))
            continue;
        const bool me = int(i) == over;
        if (const float r = p.round * z; r > 14 * k) {
            constexpr int N = 40;
            for (int j = 0; j < N; ++j) {
                const float a0 = 6.2832f * float(j) / N + age * .1f, a1 = a0 + 6.2832f * .6f / N;
                h.line(q + V3{std::cos(a0), std::sin(a0), 0} * r, q + V3{std::cos(a1), std::sin(a1), 0} * r, 1.6f * k,
                       ink::Rose.fade((me ? 1.f : .7f) * in));
            }
            h.disc(q, r, ink::Rose.fade(.12f * in));
        }
        const float size = (me ? 24 : zoom < .1f ? 13 : 17) * k;
        h.disc(q, size * .92f, ink::Night.fade((me ? .92f : .72f) * in));
        icon(h, p.icon, q.x, q.y, size, (me ? ink::Hot : p.ink).fade((p.open ? 1 : .6f) * in));
    }
    { // you
        const V3 look = g.facing(), q = put(g.at()), f = norm(V3{look.x, look.z, 0}), s{-f.y, f.x, 0};
        if (const V3 c = put(g.car.pos); g.foot.out()) { // and the car, waiting
            h.disc(c, 9 * k, ink::Night.fade(.8f * in));
            icon(h, Icon::Race, c.x, c.y, 12 * k, ink::Hot.fade(in));
        }
        for (int pass = 0; pass < 2; ++pass) {
            const float r = 10 * k * (pass ? 1.f : 1.5f);
            h.quad(q + f * (r * 1.25f), q - f * (r * .8f) - s * (r * .8f), q - f * (r * .35f),
                   q - f * (r * .8f) + s * (r * .8f), (pass ? ink::Hot : ink::Night.fade(.8f)).fade(in));
        }
    }
    if (over < 0) { // a quiet cross while pointing at open ground
        for (float d : {-1.f, 1.f}) {
            h.line({cx + d * 7 * k, cy, 0}, {cx + d * 15 * k, cy, 0}, .8f * k, ink::Paper.fade(.8f * in));
            h.line({cx, cy + d * 7 * k, 0}, {cx, cy + d * 15 * k, 0}, .8f * k, ink::Paper.fade(.8f * in));
        }
    }
    // What is under the cross, bottom left; the keys, bottom right. Night rises from below so both can be read.
    auto shade = [&](float y0, float y1, float a0, float a1) {
        auto v = [&](float x, float y, float a) {
            t.s.v.push_back({x, y, -1, -1, {ink::Night.c[0], ink::Night.c[1], ink::Night.c[2], a * in}});
        };
        v(0, y0, a0), v(h.X, y0, a0), v(h.X, y1, a1), v(0, y0, a0), v(h.X, y1, a1), v(0, y1, a1);
    };
    shade(h.Y - 230 * k, h.Y - 90 * k, 0, .82f);
    shade(h.Y - 90 * k, h.Y, .82f, .94f);
    shade(0, 100 * k, .6f, 0);
    const float x = 72 * k;
    const V3 to = over >= 0 ? pins[size_t(over)].at : mid;
    char far[48];
    const float metres = std::hypot(to.x - g.at().x, to.z - g.at().z);
    snprintf(far, sizeof far, metres < 950 ? "%.0f m away" : "%.1f km away",
             double(metres < 950 ? std::round(metres / 10) * 10 : metres / 1000));
    t.text(t.mid, x, h.Y - 104 * k, over >= 0 ? pins[size_t(over)].name : w.placeName(to.x, to.z), ink::Paper.fade(in));
    t.text(t.small, x, h.Y - 78 * k, over >= 0 ? pins[size_t(over)].about : "Open ground", ink::Dim.fade(in));
    t.text(t.small, x, h.Y - 46 * k,
           over >= 0 && !pins[size_t(over)].note.empty() ? pins[size_t(over)].note + "    " + far : far,
           ink::Hot.fade(in));
    h.keys(h.X - 48 * k, h.Y - 78 * k, {{"Arrows", "move"}, {"Q", ""}, {"E", "closer or further"}}, 1, in);
    if (g.guide.on())
        h.keys(h.X - 48 * k, h.Y - 42 * k, {{"Enter", "show the way"}, {"X", "forget it"}, {"M", "close"}}, 1, in);
    else
        h.keys(h.X - 48 * k, h.Y - 42 * k, {{"Enter", "show the way"}, {"M", "close"}}, 1, in);
    h.sign(x, 96 * k, "Map", ink::Hot, age);
}
