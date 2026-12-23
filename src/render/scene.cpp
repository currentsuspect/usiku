#include "render/scene.hpp"

#include "render/art.hpp"
#include "render/carshape.hpp"
#include "render/crowd.hpp"
#include "render/facades.hpp"
#include "render/shaders.hpp"

#include <future>
namespace {
/// Police lights: two quick flashes on one side, then two on the other.
float blink(float t, float side) {
    const float a = std::fmod(t * 1.9f + (side < 0 ? 0 : .5f), 1.f);
    return a < .10f || (a > .18f && a < .28f) ? 1.f : a > .28f && a < .42f ? (.42f - a) / .14f * .6f : 0.f;
}
constexpr float kFire = 2.2f; // the size that marks a lamp as a flickering fire
float flicker(const Lamp& l, float t) {
    return l.size == kFire ? .72f + .28f * std::sin(t * 13 + l.p.x) * std::sin(t * 7.1f) : 1;
}
const float kQuad[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
std::vector<unsigned char> noisePicture() { // a soft one, a fine one, and the strokes of a pen; all tile
    std::vector<unsigned char> px(256 * 256 * 3);
    auto h = [](int x, int y, int s) {
        unsigned v = unsigned(x) * 374761393u + unsigned(y) * 668265263u + unsigned(s) * 974711u;
        v = (v ^ (v >> 13)) * 1274126177u;
        return float((v ^ (v >> 16)) & 0xffff) / 65535;
    };
    auto octave = [&](float x, float y, int cells, int s) {
        x *= float(cells);
        y *= float(cells);
        const int i = int(x), j = int(y);
        float a = x - float(i), b = y - float(j);
        a = a * a * (3 - 2 * a);
        b = b * b * (3 - 2 * b);
        return mix(mix(h(i % cells, j % cells, s), h((i + 1) % cells, j % cells, s), a),
                   mix(h(i % cells, (j + 1) % cells, s), h((i + 1) % cells, (j + 1) % cells, s), a), b);
    };
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x) {
            const float u = float(x) / 256, v = float(y) / 256;
            const float a = octave(u, v, 8, 1) * .5f + octave(u, v, 16, 2) * .25f + octave(u, v, 32, 3) * .15f +
                            octave(u, v, 64, 4) * .10f;
            const size_t at = size_t(y * 256 + x) * 3;
            px[at] = (unsigned char)(clamp01((a - .5f) * 1.7f + .5f) * 255);
            px[at + 1] = (unsigned char)(h(x, y, 9) * 255);
            // Slanting strokes that waver, press harder and lift again
            const float wave = octave(u, v, 4, 5) * .55f + octave(u, v, 12, 6) * .20f,
                        line = (u + v) * 18 + wave * 1.5f, across = std::fabs(line - std::floor(line) - .5f) * 2,
                        press = octave(u, v, 10, 7) - .5f;
            px[at + 2] = (unsigned char)(clamp01(across + press * .55f) * 255);
        }
    return px;
}
/// The sky of the shader (`sky` in shaders.hpp, without its clouds), worked out here so no pixel has to.
V3 skyAt(float h, float s, float night, float day, float rain, float city) {
    auto pw = [&](float n) { return std::pow(s, n); };
    V3 c = mix(V3{.52f, .235f, .165f}, V3{.135f, .115f, .235f}, smooth(0, .20f, h));
    c = mix(c, V3{.035f, .05f, .13f}, smooth(.12f, .75f, h));
    c += V3{.95f, .36f, .10f} * (pw(7) * std::exp(-h * 6) * .8f) + V3{1, .6f, .3f} * (pw(60) * std::exp(-h * 9) * .6f);
    const V3 n = mix(V3{.050f, .046f, .105f}, V3{.009f, .013f, .040f}, smooth(0, .45f, h)) +
                 mix(V3{.030f, .014f, .030f}, V3{.30f, .125f, .10f}, city) * std::exp(-h * 7);
    V3 b = mix(V3{.50f, .40f, .29f}, V3{.19f, .33f, .45f}, smooth(0, .20f, h));
    b = mix(b, V3{.045f, .145f, .32f}, smooth(.12f, .85f, h));
    c = mix(mix(c, b + V3{1, .74f, .44f} * (pw(9) * .22f), day), n, night);
    const V3 wet = mix(mix(V3{.165f, .125f, .170f},
                           V3{.028f, .031f, .054f} + V3{.085f, .045f, .045f} * (city * std::exp(-h * 4)), night),
                       V3{.30f, .33f, .365f}, day);
    return mix(c, wet * (1 - .4f * h), rain * .88f);
}
} // namespace
Quality quality(int level) {
    Quality q;
    if (level == 0)
        q = {{150, 500, 2600, 60}};
    else if (level == 1)
        q = {{190, 700, 3600, 90}};
    return q;
}
Pictures paintPictures(const char* fontFile) {
    auto cars = std::async(std::launch::async, paintArt, fontFile);
    Pictures p;
    p.fronts = paintFacades(fontFile);
    p.noise = noisePicture();
    p.livery = cars.get();
    return p;
}
Scene::Scene(const World& world, const Pictures& pictures, const Quality& q)
    : tiles(world), w(world), sky{program(kSkyV, std::string(kCommon) + kSkyF)},
      land{program(std::string(kCommon) + kWind + kWorldV, std::string(kCommon) + kWorldF)},
      depth{program(std::string(kDepthV) + kWind + kDepthMain, "#version 330 core\nvoid main() {}")},
      car{program(kCarV, std::string(kCommon) + kCarF)},
      plain{program(kCarV, std::string(kCommon) + "#define PLAIN\n" + kCarF)},
      finch{program(kCarV, std::string(kCommon) + "#define FINCH\n" + kCarF)}, carDepth{program(kCarV, kCarDepthF)},
      fx{program(std::string(kCommon) + kFxV, kFxF)} {
    tiles.reach = q.reach;
    textures(pictures);
    const CarSpec s;
    body[0] = upload(carBody());
    wheels[0][0] = upload(carWheel(s, false));
    wheels[0][1] = upload(carWheel(s, true));
    body[1] = upload(nyukiBody());
    wheels[1][0] = wheels[1][1] = upload(nyukiWheel(factory(Model::Nyuki)));
    body[2] = upload(chirikuBody());
    wheels[2][0] = wheels[2][1] = upload(chirikuWheel(factory(Model::Chiriku)));
    for (int k = 0; k < kRides; ++k)
        for (int l = 0; l < kLooks; ++l)
            ride[k][l] = upload(vehicle(Ride(k), l));
    alive = upload(Shape{{Vtx{}}, {0, 0, 0}});
    stream.make(90000, {3, 4, 2});
    glGenVertexArrays(1, &nothing);
}
/// Every lamp about, painted from above on a small sheet that moves with the player. One look at it tells a pixel what
/// all of them together do there.
void Scene::lampMap(const Moment& now, const std::vector<Lamp>& more, float much, float t) {
    constexpr int N = 96;
    constexpr float kEach = 2.5f;
    const V3 mid = now.middle + now.view.dir * 30;
    lampsAt = {std::round(mid.x / kEach) * kEach, now.middle.y, std::round(mid.z / kEach) * kEach};
    lampSheet.assign(size_t(N) * N, V3{});
    auto paint = [&](const Lamp& l) {
        const float reach = 6 * l.size, x = (l.p.x - lampsAt.x) / kEach + N / 2.f - .5f,
                    z = (l.p.z - lampsAt.z) / kEach + N / 2.f - .5f, cells = reach / kEach, w = l.size * l.size,
                    up = std::max(.3f, l.p.y - l.ground) * .7f;
        const V3 c = V3{l.c[0], l.c[1], l.c[2]} * (much * flicker(l, t));
        for (int j = std::max(1, int(z - cells)); j <= std::min(N - 2, int(z + cells) + 1); ++j)
            for (int i = std::max(1, int(x - cells)); i <= std::min(N - 2, int(x + cells) + 1); ++i) {
                const float dx = (float(i) - x) * kEach, dz = (float(j) - z) * kEach, e = dx * dx + dz * dz + up * up,
                            k = 1 - e / (reach * reach);
                if (k > 0)
                    lampSheet[size_t(j) * N + size_t(i)] +=
                        c * (k * k * w * (.45f + .55f * up / std::sqrt(e)) / (e + w * .45f));
            }
    };
    for (const Lamp* l : tiles.lamps)
        if (std::fabs(l->p.x - lampsAt.x) < 135 && std::fabs(l->p.z - lampsAt.z) < 135)
            paint(*l);
    for (const Lamp& l : more)
        paint(l);
    glActiveTexture(GL_TEXTURE5);
    if (!lampTex) {
        glGenTextures(1, &lampTex);
        glBindTexture(GL_TEXTURE_2D, lampTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R11F_G11F_B10F, N, N, 0, GL_RGB, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); // its rim is left dark
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    glBindTexture(GL_TEXTURE_2D, lampTex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, N, N, GL_RGB, GL_FLOAT, lampSheet.data());
    glActiveTexture(GL_TEXTURE0);
}
void Scene::textures(const Pictures& p) {
    GLuint made[3];
    glGenTextures(3, made);
    noise = made[0];
    art = made[1];
    walls = made[2];
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, noise);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 256, 256, 0, GL_RGB, GL_UNSIGNED_BYTE, p.noise.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, art);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, kArt, kArt, 0, GL_RGBA, GL_UNSIGNED_BYTE, p.livery.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D_ARRAY, walls);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_SRGB8_ALPHA8, face::kSize, face::kSize, face::Count, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, p.fronts.data());
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glActiveTexture(GL_TEXTURE0);
}
void Scene::draw(const Moment& now, int width, int height) {
    const View& v = now.view;
    const Pose& me = now.cars[0];
    const float t = now.time, dt = std::clamp(t - last, 0.f, .1f);
    last = t;
    tiles.triangles = 0;
    const Weather& sky_ = *now.sky;
    const float night = sky_.night(), day = sky_.day(), rain = sky_.rain;
    const V3 sun = sky_.sun();
    const Weather::Bolt& b = sky_.bolt; // two or three beats, brighter the nearer it is
    const float flash = b.age < .5f ? std::max(0.f, std::sin(b.age * 31)) * std::exp(-b.age * 6) * b.size *
                                          (.55f + 1.1f * std::exp(-b.far / 1500)) * (1 - .6f * day)
                                    : 0;
    const V3 place = w.biome(me.p.x, me.p.z);
    wet = sky_.wet * (1 - place.y);
    lampsOn = 1 - .94f * day;

    const float middleOfTown = smooth(2600, 500, std::hypot(v.eye.x, v.eye.z)),
                oldTown = smooth(1600, 300, std::hypot(v.eye.x - 3850, v.eye.z - 920));
    city += (std::max(middleOfTown, oldTown * .7f) - city) * (t < .5f ? 1 : 1 - std::exp(-dt * .7f));
    flames.clear();
    for (V3 f : tiles.fires)
        flames.push_back({f + V3{0, .45f, 0}, {1, .38f, .08f}, kFire, f.y});
    for (const Lamp& l : now.flashes)
        flames.push_back(l);
    float pool[3][4] = {}, poolC[3][3] = {}; // the nearest few, for what they do on anything shiny
    {
        std::pair<float, const Lamp*> best[3];
        for (auto& b : best)
            b = {1e9f, nullptr};
        const V3 mid = now.middle + v.dir * 12;
        auto offer = [&](const Lamp& l) {
            const float d = len(l.p - mid);
            if (d > 130 || d >= best[2].first)
                return;
            int k = 2;
            for (; k > 0 && best[k - 1].first > d; --k)
                best[k] = best[k - 1];
            best[k] = {d, &l};
        };
        for (const Lamp* l : tiles.lamps)
            offer(*l);
        for (const Lamp& l : flames)
            offer(l);
        for (int i = 0; i < 3; ++i) {
            pool[i][3] = .0001f;
            pool[i][1] = -9999;
            if (const Lamp* l = best[i].second) {
                const float fade = smooth(130, 95, best[i].first) * flicker(*l, t);
                pool[i][0] = l->p.x;
                pool[i][1] = l->p.y;
                pool[i][2] = l->p.z;
                pool[i][3] = l->size * l->size;
                for (int k = 0; k < 3; ++k)
                    poolC[i][k] = l->c[k] * fade * (1.05f + .55f * night) * lampsOn;
            }
        }
    }
    lampMap(now, flames, (1.05f + .55f * night) * lampsOn, t);
    const M4 mine = basis(me.r, me.u, -me.f, me.p);
    const V3 beam = norm(me.f - me.u * .045f), nose = me.p + me.f * 2.05f + me.u * .11f, left = nose - me.r * .58f,
             right = nose + me.r * .58f;
    auto common = [&](Prog& p) {
        glUseProgram(p.id);
        glUniform3f(p["uEye"], v.eye.x, v.eye.y, v.eye.z);
        glUniform3f(p["uSun"], sun.x, sun.y, sun.z);
        glUniform1f(p["uTime"], t);
        glUniform1i(p["uNoise"], 0);
        glUniform1i(p["uArt"], 1);
        glUniform1i(p["uWalls"], 2);
        glUniformMatrix4fv(p["uVP"], 1, GL_FALSE, v.vp.m);
        glUniformMatrix4fv(p["uCar"], 1, GL_FALSE, mine.m);
        glUniform3f(p["uLampL"], left.x, left.y, left.z);
        glUniform3f(p["uLampR"], right.x, right.y, right.z);
        glUniform3f(p["uLampDir"], beam.x, beam.y, beam.z);
        glUniform1f(p["uBrake"], now.brakes[0]);
        glUniform1f(p["uWet"], wet);
        glUniform1f(p["uNight"], night);
        glUniform1f(p["uDay"], day);
        glUniform1f(p["uRain"], rain);
        glUniform1f(p["uCloud"], sky_.cloud);
        auto give = [&](const char* name, V3 c) { glUniform3f(p[name], c.x, c.y, c.z); };
        const V3 hzn = skyAt(.02f, 0, night, day, rain, city), dusk = norm({sun.x, .25f, sun.z}),
                 bolt{flash * .55f, flash * .5f, flash * .75f};
        give("uHzn", hzn);
        give("uZen", skyAt(.6f, 0, night, day, rain, city));
        give("uGlow", skyAt(.02f, 1, night, day, rain, city) - hzn);
        V3 lo{.050f, .036f, .058f}, hi{.175f, .160f, .290f},
            key = V3{.86f, .38f, .15f} * ((1 - .85f * night) * (1 - .75f * rain));
        const V3 dim{.30f, .34f, .50f}, town = V3{.020f, .010f, .016f} * city;
        lo = mix(lo, V3{lo.x * dim.x, lo.y * dim.y, lo.z * dim.z} + town, night),
        hi = mix(hi, V3{hi.x * dim.x, hi.y * dim.y, hi.z * dim.z} + town, night),
        key = mix(key, V3{key.x * dim.x, key.y * dim.y, key.z * dim.z}, night);
        give("uLo", mix(lo, V3{.095f, .072f, .075f}, day) + bolt * mix(.5f, .3f, day));
        give("uHi", mix(hi, V3{.155f, .200f, .320f}, day) + bolt * mix(.5f, .3f, day));
        give("uKey", mix(key, V3{1, .68f, .36f} * (1.25f * (1 - .9f * rain)), day));
        give("uKeyDir", norm(mix(dusk, sun, day)));
        glUniform1f(p["uPen"], &p == &car || &p == &plain || &p == &finch ? .95f : .55f);
        glUniform1f(p["uCity"], city);
        glUniform3f(p["uFlash"], flash * .55f, flash * .5f, flash * .75f);
        glUniform3f(p["uGust"], now.middle.x, now.middle.y, now.middle.z);
        glUniform1i(p["uLamps"], 5);
        glUniform3f(p["uLampsAt"], lampsAt.x, lampsAt.y, lampsAt.z);
        glUniform4fv(p["uPool"], 3, pool[0]);
        glUniform3fv(p["uPoolC"], 3, poolC[0]);
    };
    canvas.open(width, height);
    glDepthMask(GL_TRUE);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_BLEND);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, noise);
    // Cars, then the land, then the sky behind them: near things first saves the most work.
    watch.mark("cars");
    glDisable(GL_CULL_FACE);
    common(plain);
    common(finch);
    common(car);
    drawCars(now);
    watch.mark("traffic");
    if (now.traffic)
        drawTraffic(now.traffic->all, now);
    if (now.loose)
        drawTraffic(now.loose->parked, now);
    watch.mark("living");
    glEnable(GL_CULL_FACE);
    living.v.clear();
    living.i.clear();
    std::vector<Dodge::Threat> coming;
    for (const Pose& c : now.cars)
        coming.push_back({c.p, c.f, c.car->vel});
    drawPeople(w, tiles.people, v, now.middle, me.car->speed() > 6 ? std::fabs(me.car->drift()) : 0, t, now.alarm, rain,
               dodge, coming, now.dt, living);
    if (now.folk)
        figures.draw(living, *now.folk, v.eye, t, now.dt, now.ahead, now.swing);
    for (const Moment::Waiting& p : now.waiting) {
        const float far = len(p.at - v.eye);
        if (far > 140 || !v.sees(p.at + V3{0, 1, 0}, 1.3f))
            continue;
        Body b = p.host ? *p.host : Body{};
        b.pos = p.at;
        b.look = p.look;
        const Stance s = stanceOf(b, t + float(p.look), 0, 0);
        if (const Body* you = now.folk ? &now.folk->me() : nullptr; you && p.host && b.say == Say::Give) {
            // From her fingers into your palm, and gone once your hand has closed and gone home
            const float a = b.sayAge, tall = lookOf(p.look).tall;
            const V3 hers = p.at + swung(giving(std::min(a, kDrops)) * tall + V3{-.006f, -.030f, -.070f}, p.face),
                     yours = you->pos + swung(taking(a) + V3{.004f, .022f, -.070f}, you->face);
            const float fall = clamp01((a - kDrops) / (kCaught - kDrops));
            V3 at = mix(hers, yours, fall);
            at.y = mix(hers.y, yours.y, fall * fall);
            const float moved = std::exp(-std::max(0.f, a - 1.8f) * 2.2f);
            if (a > 1.1f && a < kDrops + 1.15f)
                drawKeys(living, at, (.08f + .55f * moved) * std::sin(a * 9.5f) * (1 - fall),
                         smooth(.5f, 1, fall) * .85f);
        }
        drawFigure(living, p.at, p.face, s, lookOf(p.look), far < 14 ? Close::Near : Close::Mid);
    }
    drawProps(now.props, t, living);
    if (now.loose)
        drawLoose(now.loose->items, v, living);
    lightBars(now);
    strings(now);
    drawBirds(v.eye, t, living);
    glUniformMatrix4fv(car["uM"], 1, GL_FALSE, M4{}.m);
    glUniform1f(car["uPen"], 1.2f); // people bend: their strokes follow which way a surface looks
    glBindVertexArray(alive.vao);
    glBindBuffer(GL_ARRAY_BUFFER, alive.vb);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(living.v.size() * sizeof(Vtx)), living.v.data(), GL_STREAM_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(living.i.size() * 4), living.i.data(), GL_STREAM_DRAW);
    glDrawElements(GL_TRIANGLES, GLsizei(living.i.size()), GL_UNSIGNED_INT, nullptr);
    tiles.triangles += int(living.i.size() / 3);
    watch.mark("close");
    common(land);
    tiles.drawClose(v);
    watch.mark("land");
    tiles.draw(v, land.id, [&] { common(depth); });
    watch.mark("sky");
    common(sky);
    glUniform3f(sky["uF"], v.dir.x, v.dir.y, v.dir.z);
    glUniform3f(sky["uR"], v.right.x, v.right.y, v.right.z);
    glUniform3f(sky["uU"], v.up.x, v.up.y, v.up.z);
    glUniform2f(sky["uTan"], v.tanX, v.tanY);
    glBindVertexArray(nothing);
    glDisable(GL_CULL_FACE);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    // See-through things, furthest from solid first: marks on the ground, smoke, light in the air, drawn strokes
    watch.mark("see-through");
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    common(fx);
    glUniform1f(fx["uSoft"], 0);
    stream.v.clear();
    effects.marks(v, stream.v);
    for (const Moment::Paint& p : now.paint)
        for (int k : {0, 1, 2, 0, 2, 3})
            stream.v.push_back({p.at[k], {p.c[0], p.c[1], p.c[2], p.c[3]}, 0, 0});
    auto shadow = [&](V3 o, V3 r, V3 f, float a) {
        const V3 c[4] = {o - r - f, o + r - f, o + r + f, o - r + f};
        for (int k : {0, 1, 2, 0, 2, 3})
            stream.v.push_back({c[k], {0, 0, 0, a}, kQuad[k][0], 0});
    };
    if (now.traffic)
        for (const Mover& m : now.traffic->all)
            if (len(m.pos - v.eye) < 200)
                shadow(m.pos + m.up * .05f, norm(cross(m.fwd, m.up)) * (m.half * 1.25f), m.fwd * (m.longHalf * 1.02f),
                       m.ride == Ride::Boda ? .45f : .80f);
    if (now.loose) {
        for (const Mover& m : now.loose->parked)
            if (len(m.pos - v.eye) < 140)
                shadow(m.pos + m.up * .05f, norm(cross(m.fwd, m.up)) * (m.half * 1.25f), m.fwd * (m.longHalf * 1.02f),
                       .8f);
        for (const Loose::Item& i : now.loose->items)
            if (len(i.pos - v.eye) < 40 && v.sees(i.pos, 1)) {
                const V3 h = Loose::half(i.kind);
                const float y = w.height(i.pos.x, i.pos.z), up = i.pos.y - y, a = .75f * smooth(1.6f, .2f, up);
                shadow({i.pos.x, y + .035f, i.pos.z}, {h.x * 1.3f, 0, 0}, {0, 0, h.z * 1.3f}, a);
            }
    }
    for (size_t k = 0; k < now.cars.size(); ++k)
        if (len(now.cars[k].p - v.eye) < 200)
            shadow(now.cars[k].p - now.cars[k].u * .42f, now.cars[k].r * (now.cars[k].car->s.wide * 1.25f),
                   now.cars[k].f * (now.cars[k].car->s.longHalf * 1.06f), .8f);
    auto under = [&](V3 p, float r, float a) { // everyone on their feet stands on something
        if (len(p - v.eye) < 60 && v.sees(p, 2))
            for (int i = 0; i < 10; ++i) {
                const float b = .62831853f * float(i), c = b + .62831853f, y = w.height(p.x, p.z) + .04f;
                stream.v.push_back({{p.x, y, p.z}, {0, 0, 0, a}, 0, 0});
                stream.v.push_back({{p.x + std::cos(b) * r, y, p.z + std::sin(b) * r}, {0, 0, 0, a * .3f}, 1, 0});
                stream.v.push_back({{p.x + std::cos(c) * r, y, p.z + std::sin(c) * r}, {0, 0, 0, a * .3f}, 1, 0});
            }
    };
    if (now.folk)
        for (const Body& b : now.folk->all)
            if (!b.away)
                under(b.pos, b.standing() ? .46f : .85f, b.grounded ? .85f : .45f);
    for (const Moment::Waiting& p : now.waiting)
        under(p.at, .46f, .85f);
    for (const Person* p : tiles.people)
        under(placeOf(*p, t, dodge), .44f * p->scale, .8f);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-2, -8);
    stream.draw();
    glDisable(GL_POLYGON_OFFSET_FILL);
    glUniform1f(fx["uSoft"], 1);
    stream.v.clear();
    effects.smoke(v, stream.v);
    stream.draw();
    glBlendFunc(GL_ONE, GL_ONE);
    glUniform1f(fx["uSoft"], 2);
    stream.v.clear();
    lightsInTheAir(now);
    stream.draw();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUniform1f(fx["uSoft"], 3);
    stream.v.clear();
    if (rain > .02f) {
        const V3 moved = dt > 0 && t > .5f ? (v.eye - lastEye) * (1 / dt) : V3{};
        effects.rain(v, w, rain, sky_.wind, len(moved) < 120 ? moved : V3{}, mix(1.f, .55f, night), stream.v);
    }
    lastEye = v.eye;
    if (now.rush > .15f)
        effects.air(v, me, now.rush, mix(1.f, .5f, night), stream.v);
    if (!now.hideOwnCar)
        effects.strokes(v, me, stream.v);
    stream.draw();
    glDepthMask(GL_TRUE);
    watch.mark("smoothing");
    canvas.rush = now.rush;
    canvas.close();
    watch.mark("end");
    watch.next();
    triangles = tiles.triangles;
}
void Scene::drawCars(const Moment& now) {
    for (size_t n = 0; n < now.cars.size(); ++n)
        if (const V3 p = now.cars[n].p;
            !(n == 0 && now.hideOwnCar) && now.view.sees(p, 3) && len(p - now.view.eye) < 700)
            drawCar(now, n);
    glUseProgram(car.id);
    glUniform1f(car["uHue"], 0); // everything alive is drawn with the same program
}
void Scene::drawCar(const Moment& now, size_t n) {
    const Pose& at = now.cars[n];
    const Car& c = *at.car;
    const Moment::Look look = now.look(n);
    const size_t m = size_t(look.model);
    Prog& with = look.model == Model::Kifaru ? car : look.model == Model::Nyuki ? plain : finch;
    const M4 place = basis(at.r, at.u, -at.f, at.p);
    float dents[Wear::kDents * 4] = {}, hurt = 0;
    for (int i = 0; look.wear && i < Wear::kDents; ++i) {
        const V3 p = Wear::place(i, c.s);
        const float deep = look.wear->dent[size_t(i)];
        dents[i * 4] = p.x, dents[i * 4 + 1] = p.y, dents[i * 4 + 2] = p.z, dents[i * 4 + 3] = deep;
        hurt = std::max(hurt, deep);
    }
    const float open = n == 0 ? now.leaf : 0;
    auto shape = [&](Prog& p) {
        glUseProgram(p.id);
        glUniform4f(p["uAxle"], -c.s.front, c.s.rear, -.48f + c.s.radius + .01f, c.s.radius + (m ? .045f : .055f));
        glUniformMatrix4fv(p["uM"], 1, GL_FALSE, place.m);
        glUniform1f(p["uHurt"], hurt);
        glUniform4f(p["uDoor"], open > 0 ? now.leafSide : 0.f, c.s.door.x, c.s.door.y, c.s.door.z - .48f);
        glUniform3f(p["uLeaf"], now.leafSide, 0, c.s.wide);
        if (hurt > 0)
            glUniform4fv(p["uDent[0]"], Wear::kDents, dents);
    };
    shape(with);
    glUniform1f(with["uHue"], now.hues[n]);
    glUniform1f(with["uBrake"], now.brakes[n]);
    glUniform1f(with["uLit"], now.brakes[n]);
    glUniform1f(with["uFast"], 0);
    glUniform1f(with["uWorn"], look.wear ? look.wear->rust : 0);
    static const V3 from[] = {{}, {.05f, .13f, .30f}, {.55f, .53f, .48f}, {.40f, .045f, .03f}, {.06f, .20f, .10f}};
    const int l = look.wear ? look.wear->door[0] : 0, r = look.wear ? look.wear->door[1] : 0;
    const V3 other = from[size_t(l ? l : r)];
    glUniform4f(with["uSwap"], other.x, other.y, other.z, l && r ? 0.f : l ? -1.f : r ? 1.f : 9.f);
    glBindVertexArray(body[m].vao);
    if (len(at.p - now.view.eye) < 25) { // big on the screen: find its front-most surface first, then colour only that
        shape(carDepth);
        glUniformMatrix4fv(carDepth["uVP"], 1, GL_FALSE, now.view.vp.m);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDrawElements(GL_TRIANGLES, body[m].n, GL_UNSIGNED_INT, nullptr);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glUseProgram(with.id);
    }
    glDrawElements(GL_TRIANGLES, body[m].n, GL_UNSIGNED_INT, nullptr);
    tiles.triangles += body[m].n / 3;
    if (open > 0) { // the door is the same body again, turned about its hinge, and nothing but the door
        glUniform3f(with["uLeaf"], now.leafSide, std::max(.001f, open), c.s.wide);
        glUniform4f(with["uDoor"], 2 * now.leafSide, c.s.door.x, c.s.door.y, c.s.door.z - .48f);
        glDrawElements(GL_TRIANGLES, body[m].n, GL_UNSIGNED_INT, nullptr);
        glUniform3f(with["uLeaf"], 0, 0, 0);
        glUniform4f(with["uDoor"], 0, 0, 0, 0);
    }
    glUniform1f(with["uHurt"], 0);
    for (int i = 0; i < 4; ++i) {
        const Wheel& wh = c.w[i];
        const bool front = i < 2, right = i & 1;
        const float st = front ? c.steer : 0;
        const V3 o = at.p + at.r * ((right ? 1.f : -1.f) * (c.s.track + (m ? 0.f : .03f))) +
                     at.u * (c.s.hub - (c.s.rest - wh.comp)) + at.f * (front ? c.s.front : -c.s.rear);
        const V3 f = at.f * std::cos(st) + at.r * std::sin(st), side = at.r * std::cos(st) - at.f * std::sin(st),
                 x = right ? side : -side;
        const V3 y = at.u * std::cos(wh.turn) + f * std::sin(wh.turn);
        const bool fast = std::fabs(wh.spin) > 24;
        glUniformMatrix4fv(with["uM"], 1, GL_FALSE, basis(x, y, cross(x, y), o).m);
        glUniform1f(with["uFast"], fast);
        const V3 rim = n ? V3{} : now.rim;
        glUniform3f(with["uRim"], rim.x, rim.y, rim.z);
        glBindVertexArray(wheels[m][fast].vao);
        glDrawElements(GL_TRIANGLES, wheels[m][fast].n, GL_UNSIGNED_INT, nullptr);
    }
    glUniform1f(with["uFast"], 0);
    glUniform1f(with["uLit"], 0);
    glUniform3f(with["uRim"], 0, 0, 0);
}
/// The bar of lights on each police roof, solid here; what it throws into the air is in `lightsInTheAir`.
void Scene::lightBars(const Moment& now) {
    Builder put{living};
    for (size_t n = now.cars.size() - now.police; n < now.cars.size(); ++n) {
        const Pose& c = now.cars[n];
        if (len(c.p - now.view.eye) > 300 || !now.view.sees(c.p, 3))
            continue;
        const Frame f{c.p + c.u * .78f - c.f * .22f, c.r, c.u, c.f * -1.f};
        put.block(f, {-.50f, -.03f, -.10f}, {.50f, .02f, .10f}, {.02f, .02f, .025f}, kind::Gloss);
        for (float s : {-1.f, 1.f}) {
            const float on = now.alight ? blink(now.time + float(n) * .13f, s) : .10f;
            const V3 col = (s < 0 ? V3{.10f, .22f, 1} : V3{1, .10f, .16f}) * (.25f + 1.9f * on);
            const float a = s < 0 ? -.47f : .09f;
            put.block(f, {a, .02f, -.085f}, {a + .38f, .12f, .085f}, col, kind::Lit);
        }
    }
}
void Scene::strings(const Moment& now) {
    Builder put{living};
    for (const Moment::Arch& a : now.arches) {
        if (!now.view.sees((a.a + a.b) * .5f, 12))
            continue;
        const V3 up{0, 1, 0}, wood{.10f, .065f, .045f};
        V3 top[2] = {a.a, a.b};
        for (V3& p : top) {
            p.y = w.height(p.x, p.z);
            put.tube(p - up * .3f, p + up * 6.4f, .075f, .05f, wood, 6);
            p.y += 6.3f;
        }
        constexpr int N = 14;
        V3 was = top[0];
        for (int i = 1; i <= N; ++i) {
            const float t = float(i) / N, sag = 1.1f * 4 * t * (1 - t);
            const V3 p = top[0] + (top[1] - top[0]) * t - up * (sag + .05f * std::sin(now.time * 1.3f + t * 9) * sag);
            put.tube(was, p, .012f, .012f, {.02f, .02f, .025f}, 3);
            if (i < N) {
                const float beat = .65f + .35f * std::sin(now.time * 3 - float(i) * .9f);
                put.block({p, {1, 0, 0}, up, {0, 0, 1}}, {-.15f, -.38f, -.15f}, {.15f, -.04f, .15f},
                          a.colour * (.5f + beat), kind::Lit);
            }
            was = p;
        }
    }
}
void Scene::drawTraffic(const std::vector<Mover>& some, const Moment& now) {
    for (const Mover& m : some) {
        if (len(m.pos - now.view.eye) > 520 || !now.view.sees(m.pos, 5))
            continue;
        const V3 r = norm(cross(m.fwd, m.up));
        const float roll =
            m.ride == Ride::Boda ? 0 : .015f * std::sin(now.time * 6 + m.cruise * 3) * std::min(1.f, m.v / 3);
        const float bob = .012f * std::sin(m.turn * .7f) * std::min(1.f, m.v / 8);
        glUniformMatrix4fv(car["uM"], 1, GL_FALSE,
                           basis(norm(r + m.up * roll), norm(m.up - r * roll), -m.fwd, m.pos + m.up * bob).m);
        glUniform1f(car["uLit"], m.brake);
        const Mesh& q = ride[int(m.ride)][m.look & 3];
        glBindVertexArray(q.vao);
        glDrawElements(GL_TRIANGLES, q.n, GL_UNSIGNED_INT, nullptr);
        tiles.triangles += q.n / 3;
    }
    glUniform1f(car["uLit"], 0);
}
void Scene::glow(const View& v, V3 p, float size, V3 c, float heart) {
    const V3 d = p - v.eye;
    const float l = len(d);
    if (l > 900 || !v.sees(p, size))
        return;
    // A glow that reaches the eye would cover the whole picture and light nothing: it is gone before it gets there
    const float close = smooth(size * .75f, size * 1.7f, dot(d, v.dir));
    if (close <= 0)
        return;
    const float f = std::exp(-l * .0018f) * close * lampsOn;
    p = p - d * (std::min(.6f, l * .1f) / l);
    for (int j : {0, 1, 2, 0, 2, 3})
        stream.v.push_back({p + v.right * (kQuad[j][0] * size) + v.up * (kQuad[j][1] * size),
                            {c.x * f, c.y * f, c.z * f, heart},
                            kQuad[j][0],
                            kQuad[j][1]});
}
/// The long reflection a light leaves on a wet road.
void Scene::streak(const View& v, V3 p, float ground, float width, V3 c) {
    const V3 d{p.x - v.eye.x, 0, p.z - v.eye.z};
    const float l = len(d);
    if (l > 160 || l < 3 || dot(d, v.dir) < 0)
        return;
    const float he = std::max(.3f, v.eye.y - ground), hp = std::max(.1f, p.y - ground), k = l * he / (he + hp);
    const V3 dn = d * (1 / l), side = {-dn.z, 0, dn.x}, m{v.eye.x + dn.x * k, 0, v.eye.z + dn.z * k};
    if (!v.sees({m.x, ground, m.z}, 4 + k * .2f))
        return;
    const Ground g = w.ground(m.x, m.z);
    if (!g.road || g.surface == Surface::Murram)
        return;
    const float longWay = 1.2f + k * .22f, s = (.35f + .85f * wet) * lampsOn;
    for (int j : {0, 1, 2, 0, 2, 3}) {
        const V3 o = side * (kQuad[j][0] * width) + dn * (kQuad[j][1] * longWay);
        const float y = g.height + .06f - (g.normal.x * o.x + g.normal.z * o.z) / g.normal.y;
        stream.v.push_back({{m.x + o.x, y, m.z + o.z}, {c.x * s, c.y * s, c.z * s, 0}, kQuad[j][0], kQuad[j][1]});
    }
}
struct Fittings { // where its lights and its exhaust are: across, up from its middle, and out towards that end
    V3 head, tail, pipe;
    int pipes;
};
static const Fittings& fittings(Model m) {
    static const Fittings all[kModels] = {{{.60f, .10f, 2.05f}, {.56f, .24f, 2.24f}, {.50f, -.19f, 2.32f}, 2},
                                          {{.47f, .135f, 1.69f}, {.65f, .24f, 1.72f}, {.40f, -.23f, 1.80f}, 1},
                                          {{.57f, .02f, 2.07f}, {.52f, .25f, 1.99f}, {.13f, -.20f, 2.08f}, 2}};
    return all[size_t(m)];
}
void Scene::lightsInTheAir(const Moment& now) {
    const View& v = now.view;
    const float t = now.time;
    auto lamp = [&](const Lamp& l) {
        const float d = len(l.p - v.eye), k = flicker(l, t);
        if (d > 800)
            return;
        glow(v, l.p, l.size * .62f, V3{l.c[0] * .34f, l.c[1] * .30f, l.c[2] * .34f} * k, l.size > 4 ? 1.f : .15f);
        streak(v, l.p, l.ground, .42f, {l.c[0] * .42f, l.c[1] * .36f, l.c[2] * .36f});
    };
    for (const Lamp* l : tiles.lamps)
        lamp(*l);
    for (const Lamp& l : flames)
        lamp(l);
    if (now.traffic) {
        for (const Signal& s : tiles.signals)
            if (len(s.p - v.eye) < 320 && dot(s.p - v.eye, s.facing) < 0) {
                const bool go = now.traffic->green(s.junction, s.northSouth);
                glow(v, s.p + V3{0, go ? -.3f : .3f, 0}, .75f, go ? V3{.05f, .9f, .45f} : V3{1, .10f, .04f}, 1);
                streak(v, s.p, w.height(s.p.x, s.p.z), .4f, go ? V3{.02f, .38f, .18f} : V3{.42f, .03f, .015f});
            }
        for (const Mover& m : now.traffic->all) {
            if (!v.sees(m.pos, 6))
                continue;
            const V3 rr = norm(cross(m.fwd, m.up));
            const bool boda = m.ride == Ride::Boda || m.ride == Ride::TukTuk;
            const float ahead = dot(norm(v.eye - m.pos), m.fwd), y = boda ? .80f : m.ride == Ride::Lorry ? .93f : .68f;
            for (float e : {-1.f, 1.f}) {
                if (boda && e > 0)
                    continue;
                const V3 x = rr * (boda ? 0 : e * (m.half - .3f)), up = m.up * y, on = m.fwd * (m.longHalf + .05f);
                if (ahead > 0) {
                    glow(v, m.pos + on + x + up, .5f + 1.5f * ahead * ahead, V3{.62f, .52f, .34f} * ahead, 1);
                    streak(v, m.pos + on + x + up, m.pos.y, .30f, V3{.5f, .42f, .28f} * ahead);
                } else {
                    const float k = .25f + .55f * m.brake;
                    glow(v, m.pos - on + x * 1.2f + up, .42f, {k, .02f, .015f}, .5f);
                    streak(v, m.pos - on + x * 1.2f + up, m.pos.y, .22f, {k * .6f, .012f, .01f});
                }
            }
        }
    }
    for (size_t n = now.hideOwnCar ? 1 : 0; n < now.cars.size(); ++n) {
        const Pose& c = now.cars[n];
        const Fittings& on = fittings(now.look(n).model);
        const float ahead = dot(norm(v.eye - c.p), c.f), k = .16f + .5f * now.brakes[n], much = n ? 1.8f : .8f;
        for (float e : {-1.f, 1.f})
            if (ahead < .2f) {
                const V3 b = c.p + c.r * (e * on.tail.x) + c.u * on.tail.y - c.f * on.tail.z;
                glow(v, b, .42f, {k, .012f, .008f}, 0);
                streak(v, b, c.p.y - .48f, .26f, {k * .5f, .01f, .006f});
            } else {
                const V3 b = c.p + c.r * (e * on.head.x) + c.u * on.head.y + c.f * on.head.z;
                glow(v, b, much * ahead, {.5f, .42f, .3f}, .6f);
                if (n)
                    streak(v, b, c.p.y - .48f, .30f, V3{.5f, .42f, .28f} * ahead);
            }
    }
    const Pose& me = now.cars[0];
    if (const float f = effects.flame; f > 0 && !now.hideOwnCar)
        for (float e : {-1.f, 1.f}) {
            const Fittings& on = fittings(now.look(0).model);
            if (on.pipes == 1 && e < 0)
                continue;
            const V3 o = me.p + me.r * (e * on.pipe.x) + me.u * on.pipe.y - me.f * on.pipe.z;
            for (int i = 0; i < 4; ++i) {
                const float k = float(i);
                glow(v, o - me.f * (.10f + .13f * k * f), (.17f - .028f * k) * (1 + f),
                     (now.blue ? V3{.16f, .38f - .06f * k, 1.1f} : V3{.9f, .50f - .10f * k, .30f - .09f * k}) * f,
                     i ? 0.f : 1.f);
            }
            glow(v, o, .9f, (now.blue ? V3{.05f, .14f, .42f} : V3{.32f, .15f, .05f}) * f, 0);
        }
    for (const Effects::Spark& q : effects.sparks)
        if (q.age < .6f)
            glow(v, q.p, .07f, {1 - q.age, .55f - q.age * .8f, .15f}, 1);
    for (V3 f : tiles.fires)
        if (len(f - v.eye) < 120)
            for (int i = 0; i < 4; ++i) {
                const float k = float(i), a = std::fmod(t * 1.7f + k * .25f, 1.f);
                glow(v, f + V3{.10f * std::sin(t * 9 + k * 2), .15f + .7f * a, .08f * std::cos(t * 8 + k)},
                     .30f * (1 - a * .7f), V3{.9f, .38f, .06f} * (1 - a), 0);
            }
    if (now.alight)
        for (size_t n = now.cars.size() - now.police; n < now.cars.size(); ++n)
            for (float s : {-1.f, 1.f}) {
                const Pose& c = now.cars[n];
                const V3 p = c.p + c.u * .88f - c.f * .22f + c.r * (s * .28f),
                         col = (s < 0 ? V3{.10f, .26f, 1.1f} : V3{1.1f, .10f, .16f}) *
                               (blink(t + float(n) * .13f, s) * (.8f + .6f * (1 - lampsOn) / std::max(.06f, lampsOn)));
                glow(v, p, 1.5f, col, .5f);
                streak(v, p, c.p.y - .48f, .6f, col * .8f);
            }
    for (const Moment::Arch& a : now.arches)
        for (int i = 1; i < 14; i += 2) {
            const float s = float(i) / 14;
            const V3 p = a.a + (a.b - a.a) * s;
            glow(v, {p.x, w.height(p.x, p.z) + 6.15f - 4.4f * s * (1 - s), p.z}, 1.1f, a.colour * .45f, .6f);
        }
    // These show the way, and have to be seen at noon as well as at midnight: they do not go out with the street lamps
    const float day = std::min(9.f, mix(.75f, 1.f, lampsOn) / std::max(.02f, lampsOn));
    for (const Beacon& b : now.beacons) {
        const V3 c = b.colour * day;
        glow(v, b.p, b.size, c, 1);
        streak(v, b.p, b.p.y - 1, .5f, c * .8f);
        if (b.tall <= 0)
            continue;
        const float low = b.p.y - 2.35f;
        for (int i = 0; i < 9; ++i) // up over the roofs of the stalls, thinner as it goes
            glow(v, {b.p.x, low + .5f + 1.25f * float(i), b.p.z}, 1.9f, c * (b.tall * 1.1f * (1 - float(i) / 10)), 0);
        for (int i = 0; i < 12; ++i) {
            const float a = .5235988f * float(i) + t * .5f;
            const V3 p{b.p.x + std::cos(a) * 1.15f, low, b.p.z + std::sin(a) * 1.15f};
            glow(v, {p.x, w.height(p.x, p.z) + .10f, p.z}, .42f, c * (b.tall * 2.2f), 0);
        }
    }
    const V3 place = w.biome(v.eye.x, v.eye.z);
    if (place.x > .4f || place.y > .5f || lampsOn < .5f || now.sky->rain > .2f)
        return;
    for (int i = 0; i < 70; ++i) { // fireflies: each belongs to a place, wanders there and blinks in its own time
        auto h = [&](int k) { return hash2(i, k); };
        const float cell = 90, blink = std::pow(std::max(0.f, std::sin(t * (1.1f + h(5)) + h(6) * 9)), 6.f);
        if (blink < .03f)
            continue;
        float x = h(1) * cell, z = h(2) * cell;
        x += cell * std::round((v.eye.x + v.dir.x * 35 - x) / cell) + 1.6f * std::sin(t * .5f + h(3) * 9);
        z += cell * std::round((v.eye.z + v.dir.z * 35 - z) / cell) + 1.6f * std::cos(t * .43f + h(4) * 9);
        if (w.clear(x, z) < 3)
            continue;
        glow(v, {x, w.height(x, z) + .5f + 1.3f * h(7), z}, .16f, V3{.45f, .62f, .12f} * blink, 1);
    }
}
