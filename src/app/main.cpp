#include "audio/sound.hpp"
#include "render/art.hpp"
#include "render/gl.hpp"
#include "render/life.hpp"
#include "render/shaders.hpp"
#include "render/shapes.hpp"
#include "sim/autopilot.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
namespace {
constexpr float kDt = 1 / 400.f;
GLuint program(const std::string& vs, const std::string& fs) {
    const GLuint p = glCreateProgram();
    for (int k = 0; k < 2; ++k) {
        const GLuint s = glCreateShader(k ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        const char* t = (k ? fs : vs).c_str();
        glShaderSource(s, 1, &t, nullptr);
        glCompileShader(s);
        GLint ok;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char b[3000];
            glGetShaderInfoLog(s, 3000, nullptr, b);
            fprintf(stderr, "shader:\n%s\n", b);
            std::exit(2);
        }
        glAttachShader(p, s);
    }
    glLinkProgram(p);
    GLint ok;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char b[3000];
        glGetProgramInfoLog(p, 3000, nullptr, b);
        fprintf(stderr, "link:\n%s\n", b);
        std::exit(2);
    }
    return p;
}
struct Prog {
    GLuint id = 0;
    std::map<std::string, GLint> at;
    GLint operator[](const char* n) {
        auto it = at.find(n);
        if (it == at.end())
            it = at.emplace(n, glGetUniformLocation(id, n)).first;
        return it->second;
    }
};
struct Mesh {
    GLuint vao = 0, vb = 0, ib = 0;
    GLsizei n = 0;
};
Mesh upload(const Shape& s) {
    Mesh m;
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1, &m.vb);
    glGenBuffers(1, &m.ib);
    glBindBuffer(GL_ARRAY_BUFFER, m.vb);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(s.v.size() * sizeof(Vtx)), s.v.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ib);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(s.i.size() * 4), s.i.data(), GL_STATIC_DRAW);
    const int size[] = {3, 3, 4, 2};
    size_t off = 0;
    for (GLuint k = 0; k < 4; ++k) {
        glEnableVertexAttribArray(k);
        glVertexAttribPointer(k, size[k], GL_FLOAT, GL_FALSE, sizeof(Vtx), reinterpret_cast<void*>(off));
        off += size_t(size[k]) * 4;
    }
    m.n = GLsizei(s.i.size());
    return m;
}
struct FxV {
    V3 p;
    float c[4];
    float u, v;
};
struct HudV {
    float x, y, u, v, c[4];
};
template <class V> struct Stream {
    GLuint vao = 0, vb = 0;
    std::vector<V> v;
    size_t cap = 0;
    void make(size_t n, std::initializer_list<int> sizes) {
        cap = n;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vb);
        glBindBuffer(GL_ARRAY_BUFFER, vb);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(n * sizeof(V)), nullptr, GL_STREAM_DRAW);
        size_t off = 0;
        GLuint k = 0;
        for (int s : sizes) {
            glEnableVertexAttribArray(k);
            glVertexAttribPointer(k++, s, GL_FLOAT, GL_FALSE, sizeof(V), reinterpret_cast<void*>(off));
            off += size_t(s) * 4;
        }
    }
    void draw() {
        if (v.empty())
            return;
        const size_t n = std::min(cap, v.size());
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vb);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(cap * sizeof(V)), nullptr, GL_STREAM_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0, GLsizeiptr(n * sizeof(V)), v.data());
        glDrawArrays(GL_TRIANGLES, 0, GLsizei(n));
    }
};
struct Glyph {
    float u0, v0, u1, v1, w, h, x, y, adv;
};
struct Font {
    std::map<int, Glyph> g;
    float px = 0;
};
struct Hud {
    Stream<HudV> s;
    GLuint tex = 0;
    Font big, mid, small;
    void load(float k) {
        FT_Library ft;
        FT_Init_FreeType(&ft);
        std::vector<unsigned char> px(1024 * 1024);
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
                if (x + w + 2 > 1024) {
                    x = 1;
                    y += row + 2;
                    row = 0;
                }
                if (y + h + 2 > 1024)
                    break;
                for (int j = 0; j < h; ++j)
                    memcpy(&px[size_t((y + j) * 1024 + x)], b.buffer + j * b.pitch, size_t(w));
                f.g[*c] = {float(x) / 1024,
                           float(y) / 1024,
                           float(x + w) / 1024,
                           float(y + h) / 1024,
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
        const char* all = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:;!?'+-/%()";
        add(big, "Archivo-Bold.ttf", 92 * k, "0123456789");
        add(mid, "Archivo-Bold.ttf", 30 * k, all);
        add(small, "Archivo-Medium.ttf", 16 * k, all);
        FT_Done_FreeType(ft);
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 1024, 1024, 0, GL_RED, GL_UNSIGNED_BYTE, px.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        s.make(30000, {2, 2, 4});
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
std::string clock(float t) {
    char b[32];
    snprintf(b, sizeof b, "%d:%05.2f", int(t) / 60, std::fmod(t, 60.f));
    return b;
}
struct Puff {
    V3 p, v;
    float age = 9, life = 1, size = 1, heavy = 0, seed = 0, tint = 1;
};
struct Skid {
    V3 a, b, c, d;
    float k0 = 0, k1 = 0;
};
} // namespace
int main(int argc, char** argv) {
    int W = 1366, H = 768, skill = 0, samples = 4;
    bool demo = false, bench = false, windowed = false;
    float shotAt = -1, until = 1e9f;
    const char* shot = nullptr;
    int startAt = 10, cam = 0;
    bool empty0 = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto num = [&] { return i + 1 < argc ? float(atof(argv[++i])) : 0.f; };
        if (a == "--demo")
            demo = true;
        else if (a == "--sideways")
            demo = true, skill = 1;
        else if (a == "--bench")
            bench = true, until = num();
        else if (a == "--shot")
            shot = argv[++i], shotAt = num();
        else if (a == "--window")
            windowed = true;
        else if (a == "--at")
            startAt = int(num()) / 2;
        else if (a == "--cam")
            cam = int(num());
        else if (a == "--empty")
            empty0 = true;
        else if (a == "--aa")
            samples = int(num());
    }
    const bool offline = shot || bench;
    SDL_SetHint(SDL_HINT_APP_ID, "studio.usiku.Usiku");
    if (!SDL_Init(SDL_INIT_VIDEO | (offline ? 0 : SDL_INIT_AUDIO))) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    if (samples > 1) {
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
    }
    SDL_Window* win = SDL_CreateWindow(
        "Usiku", W, H, SDL_WINDOW_OPENGL | (windowed || offline ? SDL_WINDOW_RESIZABLE : SDL_WINDOW_FULLSCREEN));
    SDL_GLContext gl = win ? SDL_GL_CreateContext(win) : nullptr;
    if (!gl || !loadGl()) {
        fprintf(stderr, "graphics: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetSwapInterval(offline ? 0 : 1);
    if (!offline)
        SDL_HideCursor();
    SDL_GetWindowSizeInPixels(win, &W, &H);
    const float ui = float(H) / 768;

    Track track;
    Car car;
    Hands hands;
    Autopilot bot{.skill = skill, .push = 0.72f, .lane = skill ? -.8f : -2.2f};
    car.place(track, startAt);
    Shape land, road, props;
    std::vector<Chunk> cl, cr, cp;
    buildLand(track, land, cl);
    buildRoad(track, road, cr);
    std::vector<Lamp> lamps;
    buildProps(track, props, cp, lamps);
    Shape grass;
    std::vector<Chunk> cg;
    buildGrass(track, grass, cg);
    Life life;
    life.fill(track);
    Traffic traffic;
    if (!empty0)
        traffic.fill(track, 16, startAt);
    const Mesh mLand = upload(land), mRoad = upload(road), mProps = upload(props), mBody = upload(carBody()),
               mWheel[2] = {upload(carWheel(car.s, false)), upload(carWheel(car.s, true))}, mGrass = upload(grass);
    Mesh mVan[3][4];
    for (int k = 0; k < 3; ++k)
        for (int l = 0; l < 4; ++l)
            mVan[k][l] = upload(vehicle(k, l));
    land = road = props = grass = {};
    Mesh mLife = upload(Shape{{Vtx{}}, {0, 0, 0}});
    Shape alive;
    for (V3 f : life.fires)
        lamps.push_back({f + V3{0, .45f, 0}, {1, .38f, .08f}, 2.2f, f.y});
    Prog pSky{program(kSkyV, std::string(kCommon) + kSkyF)}, pWorld{program(kWorldV, std::string(kCommon) + kWorldF)},
        pCar{program(kCarV, std::string(kCommon) + kCarF)}, pFx{program(std::string(kCommon) + kFxV, kFxF)},
        pHud{program(kHudV, kHudF)};
    GLuint noise;
    { // two channels: a soft one and a fine one, both tile
        std::vector<unsigned char> px(256 * 256 * 2);
        auto h = [](int x, int y, int s) {
            unsigned v = unsigned(x) * 374761393u + unsigned(y) * 668265263u + unsigned(s) * 974711u;
            v = (v ^ (v >> 13)) * 1274126177u;
            return float((v ^ (v >> 16)) & 0xffff) / 65535;
        };
        auto oct = [&](float x, float y, int cells, int s) {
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
                const float a =
                    oct(u, v, 8, 1) * .5f + oct(u, v, 16, 2) * .25f + oct(u, v, 32, 3) * .15f + oct(u, v, 64, 4) * .10f;
                px[size_t(y * 256 + x) * 2] = (unsigned char)(clamp01((a - .5f) * 1.7f + .5f) * 255);
                px[size_t(y * 256 + x) * 2 + 1] = (unsigned char)(h(x, y, 9) * 255);
            }
        glGenTextures(1, &noise);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, noise);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RG8, 256, 256, 0, GL_RG, GL_UNSIGNED_BYTE, px.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    }
    GLuint art;
    {
        const auto px = paintArt(USIKU_ROOT "/assets/Archivo-Bold.ttf");
        glGenTextures(1, &art);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, art);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kArt, kArt, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glActiveTexture(GL_TEXTURE0);
    }
    Hud hud;
    hud.load(ui);
    Stream<FxV> fx;
    fx.make(60000, {3, 4, 2});
    GLuint empty;
    glGenVertexArrays(1, &empty);

    Hear hear;
    SDL_AudioStream* audio = nullptr;
    CarSound* snd = nullptr;
    if (!offline) {
        const SDL_AudioSpec want{SDL_AUDIO_F32, 2, 48000};
        SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
        snd = new CarSound(48000);
        static std::pair<CarSound*, Hear*> both{snd, &hear};
        audio = SDL_OpenAudioDeviceStream(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &want,
            [](void* u, SDL_AudioStream* s, int need, int) {
                auto& b = *static_cast<std::pair<CarSound*, Hear*>*>(u);
                static float buf[2048];
                while (need > 0) {
                    const int f = std::min(1024, need / 8 + (need % 8 ? 1 : 0));
                    b.first->render(*b.second, buf, f);
                    SDL_PutAudioStreamData(s, buf, f * 8);
                    need -= f * 8;
                }
            },
            &both);
        if (audio)
            SDL_ResumeAudioStreamDevice(audio);
        else
            fprintf(stderr, "no sound: %s\n", SDL_GetError());
    }

    std::vector<Puff> puffs(420);
    size_t nextPuff = 0;
    std::vector<Skid> skids(3000);
    size_t nextSkid = 0;
    V3 skL[4], skR[4];
    float skK[4] = {};
    bool skOn[4] = {};
    float puffWait[4] = {};
    uint32_t rs = 12345;
    auto rnd = [&] {
        rs ^= rs << 13;
        rs ^= rs >> 17;
        rs ^= rs << 5;
        return float(rs & 0xffffff) / 16777216.f;
    };
    V3 camPos = car.pos - car.fwd() * 6 + V3{0, 2, 0}, camDir = car.fwd();
    float camFov = 60, shake = 0, t = 0, acc = 0, lapT = 0, best = 0, lastLap = 0, slideNow = 0, slideShow = 0,
          slideAge = 9, hint = 8, trip = 0;
    int lapFrom = car.hint, lastAt = car.hint;
    bool paused = false, run = true, quitAsk = false;
    Uint64 prev = SDL_GetTicksNS();
    std::vector<float> frames;
    float gas = 0;
    (void)lapFrom;
    unsigned bangs = 0;
    float flame = 0, flashT = 14, flashAge = 9, flashAz = 0;
    struct Spark {
        V3 p, v;
        float age = 9;
    };
    std::vector<Spark> sparks(90);
    size_t nextSpark = 0;
    std::vector<float> fireWait(life.fires.size(), 0.f);
    auto reset = [&] {
        const int at = car.hint;
        car.place(track, at);
        hands.reset();
        acc = 0;
        for (bool& b : skOn)
            b = false;
        camPos = car.pos - car.fwd() * 6 + V3{0, 2, 0};
        camDir = car.fwd();
        slideNow = 0;
    };
    while (run) {
        Keys keys;
        const Uint64 frameStart = SDL_GetTicksNS();
        for (SDL_Event e; SDL_PollEvent(&e);) {
            if (e.type == SDL_EVENT_QUIT)
                run = false;
            if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST && !offline && !demo)
                paused = true;
            if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
                SDL_GetWindowSizeInPixels(win, &W, &H);
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat)
                switch (e.key.scancode) {
                case SDL_SCANCODE_ESCAPE:
                    paused = !paused;
                    break;
                case SDL_SCANCODE_Q:
                    if (paused)
                        run = false;
                    break;
                case SDL_SCANCODE_R:
                    if (!paused)
                        reset();
                    break;
                case SDL_SCANCODE_C:
                    cam = (cam + 1) % 3;
                    break;
                case SDL_SCANCODE_M:
                    hands.automatic = !hands.automatic;
                    hands.gear = std::max(1, car.gear);
                    hint = std::max(hint, 2.5f);
                    break;
                case SDL_SCANCODE_F11:
                    SDL_SetWindowFullscreen(win, !(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN));
                    break;
                default:
                    break;
                }
        }
        const bool* k = SDL_GetKeyboardState(nullptr);
        keys = {k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W],
                k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S],
                k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A],
                k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D],
                k[SDL_SCANCODE_SPACE],
                k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT] || k[SDL_SCANCODE_E],
                k[SDL_SCANCODE_LCTRL] || k[SDL_SCANCODE_RCTRL] || (k[SDL_SCANCODE_Q] && !paused)};
        const Uint64 nowNs = SDL_GetTicksNS();
        float dt = offline ? 1 / 60.f : std::clamp(float(double(nowNs - prev) * 1e-9), 0.0005f, 0.05f);
        prev = nowNs;
        if (paused)
            dt = 0;
        t += dt;
        acc += dt;
        if (t > until)
            run = false;
        if (keys.gas && !demo)
            hint -= dt;
        Controls ctl;
        while (acc >= kDt) {
            acc -= kDt;
            if (demo)
                keys = bot(track, car, kDt);
            ctl = hands(keys, car, kDt);
            gas = hands.gas;
            car.step(track, ctl, kDt);
            if (!empty0)
                traffic.step(track, car, kDt);
            lapT += kDt;
            trip += kDt * car.speed();
            const int n = int(track.pts.size()), at = car.hint;
            if (lastAt > n - 60 && at < 60) {
                if (trip > track.length() * .9f) {
                    lastLap = lapT;
                    if (best <= 0 || lapT < best)
                        best = lapT;
                    hint = std::max(hint, 0.f);
                }
                lapT = trip = 0;
            } else if (lastAt < 60 && at > n - 60) {
                lapT = trip = 0;
            }
            lastAt = at;
            const float b = std::fabs(car.drift());
            if (b > .20f && car.speed() > 7 && car.w[2].road) {
                slideNow += kDt * car.speed() * (b + .3f) * 1.6f;
                slideAge = 0;
                slideShow = slideNow;
            } else {
                slideAge += kDt;
                if (slideAge > .7f)
                    slideNow = 0;
            }
        }
        hear.from(car, gas);
        hear.inside = cam == 1 ? 1.f : 0.f;
        const float vilHere = track.village[size_t(car.hint)];
        {
            const unsigned char rl = track.rail[size_t(car.hint)];
            hear.village = vilHere;
            hear.wallL = std::max(rl & 1 ? 1.f : 0.f, vilHere * .6f);
            hear.wallR = std::max(rl & 2 ? 1.f : 0.f, vilHere * .6f);
            hear.scrape = car.scrape * clamp01(car.speed() / 12);
            hear.thump = traffic.hit;
            const Mover* near = nullptr;
            float bd = 1e9f;
            for (auto& m : traffic.all) {
                const float d = len(m.pos - car.pos) - (m.horn > 0 ? 25 : 0);
                if (d < bd) {
                    bd = d;
                    near = &m;
                }
            }
            if (near) {
                const V3 d = near->pos - car.pos;
                const float l = std::max(.5f, len(d));
                hear.nearGap = l;
                hear.nearPan = std::clamp(dot(d, car.right()) / l, -1.f, 1.f);
                hear.nearRush = -dot(near->vel - car.vel, d) / l;
                hear.nearKind = float(near->kind);
                hear.horn = near->horn > 0 ? 1.f : 0.f;
            }
        }
        hear.volume = paused ? 0.f : 1.f;
        if (!std::isfinite(car.pos.x + car.rpm) || (car.up().y < .2f && car.speed() < 1.5f))
            reset();
        // Where the car is drawn: moved on by the part of a step not yet simulated, so the world glides.
        const V3 cp0 = car.pos + car.vel * acc;
        Quat cq = car.q;
        cq.spin(car.om, acc);
        const V3 F = cq.rot({0, 0, -1}), R = cq.rot({1, 0, 0}), U = cq.rot({0, 1, 0});
        // Tyre marks and smoke
        for (int i = 0; i < 4; ++i) {
            const Wheel& w = car.w[i];
            const float sp = std::hypot(w.slipX, w.slipY),
                        hard = w.touching
                                   ? smooth(1.0f, 2.6f, w.slip) * smooth(1.2f, 5, sp) * std::min(1.f, w.load / 2500)
                                   : 0,
                        kk = w.road ? hard * .85f : hard * .4f;
            int h = w.hint;
            const Ground g = track.ground(w.contact.x, w.contact.z, h);
            const V3 c{w.contact.x, g.height + .012f, w.contact.z},
                side = norm(cross(len(car.vel) > 1 ? norm(car.vel) : F, g.normal)) * .115f, l = c - side, r = c + side;
            if (kk > .04f && dt > 0) {
                if (skOn[i]) {
                    if (len(c - (skL[i] + skR[i]) * .5f) > .22f) {
                        skids[nextSkid] = {skL[i], skR[i], r, l, skK[i], kk};
                        nextSkid = (nextSkid + 1) % skids.size();
                        skL[i] = l;
                        skR[i] = r;
                        skK[i] = kk;
                    }
                } else {
                    skOn[i] = true;
                    skL[i] = l;
                    skR[i] = r;
                    skK[i] = 0;
                }
            } else
                skOn[i] = false;
            const float dust = !w.road && w.touching ? smooth(4, 20, car.speed()) * .8f : 0,
                        make = std::max(hard, dust);
            puffWait[i] -= dt * make * 42;
            if (make > .12f && puffWait[i] < 0) {
                puffWait[i] = 1;
                Puff& p = puffs[nextPuff];
                nextPuff = (nextPuff + 1) % puffs.size();
                const float away = w.road ? 1.f : .7f;
                p = {w.contact + V3{(rnd() - .5f) * .3f, .1f, (rnd() - .5f) * .3f},
                     car.vel * .22f + V3{(rnd() - .5f) * 1.6f, .5f + rnd() * .9f, (rnd() - .5f) * 1.6f},
                     0,
                     (1.0f + 1.3f * rnd()) * away,
                     .35f + .3f * rnd(),
                     make * (w.road ? .34f : .26f),
                     rnd(),
                     w.road ? 1.f : .55f};
            }
        }
        for (auto& p : puffs)
            if (p.age < p.life) {
                p.age += dt;
                p.p += p.v * dt;
                p.v = p.v * std::exp(-1.7f * dt);
                p.v.y += .25f * dt;
            }
        const unsigned bn =
            offline ? (skill && int(t * 7) % 9 == 0 ? bangs + 1 : bangs) : hear.bangs.load(std::memory_order_relaxed);
        if (bn != bangs) {
            bangs = bn;
            flame = 1;
        }
        flame = std::max(0.f, flame - dt * 14);
        if (car.scrape > .3f && dt > 0)
            for (int i = 0; i < 3; ++i) {
                sparks[nextSpark] = {
                    car.scrapeAt + V3{0, .1f, 0},
                    car.vel * (.55f + .3f * rnd()) + V3{(rnd() - .5f) * 4, 1 + 3 * rnd(), (rnd() - .5f) * 4}, 0};
                nextSpark = (nextSpark + 1) % sparks.size();
            }
        for (auto& q : sparks)
            if (q.age < .6f) {
                q.age += dt;
                q.p += q.v * dt;
                q.v.y -= 9 * dt;
            }
        for (size_t i = 0; i < life.fires.size(); ++i) {
            fireWait[i] -= dt;
            if (fireWait[i] < 0 && len(life.fires[i] - car.pos) < 140) {
                fireWait[i] = .32f + .2f * rnd();
                puffs[nextPuff] = {
                    life.fires[i] + V3{0, .8f, 0}, {.5f + .4f * rnd(), 1.5f, .3f}, 0, 4.5f, .30f, .13f, rnd(), .8f};
                nextPuff = (nextPuff + 1) % puffs.size();
            }
        }
        flashT -= dt;
        flashAge += dt;
        if (flashT < 0) {
            flashT = 9 + 16 * rnd();
            flashAge = 0;
            flashAz = rnd();
        }
        const float fl = flashAge < .5f
                             ? std::max(0.f, std::sin(flashAge * 31)) * std::exp(-flashAge * 6) * (.4f + .4f * flashAz)
                             : 0; // sheet lightning, far off
        // Camera: hangs behind where the car is going more than where it points, so a slide shows its angle.
        const float sp = car.speed();
        const V3 go = sp > 2 ? norm(car.vel) : F;
        const float w = smooth(2, 10, sp) * (car.ahead() > -1 ? 1 : 0);
        V3 wantDir = norm(mix(F, go, .62f * w));
        wantDir.y *= .6f;
        wantDir = norm(wantDir);
        camDir = norm(mix(camDir, wantDir, 1 - std::exp(-dt * (4.2f + sp * .05f))));
        if (t < .1f || dot(camDir, F) < -.2f)
            camDir = norm(mix(camDir, F, .2f));
        const float s01 = clamp01(sp / 65);
        camFov += (mix(56, 78, s01 * s01 * .55f + s01 * .45f) - camFov) * (1 - std::exp(-dt * 3));
        shake +=
            ((s01 * s01 * .012f + (car.w[2].road ? 0 : .02f) * clamp01(sp / 10)) - shake) * (1 - std::exp(-dt * 8));
        V3 eye, dir, up{0, 1, 0};
        const float jx = std::sin(t * 41) * std::sin(t * 17.3f) * shake,
                    jy = std::sin(t * 47 + 1) * std::sin(t * 23.1f) * shake;
        if (cam == 1) {
            eye = cp0 + U * .50f - F * .02f;
            dir = norm(F + U * -.03f);
            up = norm(mix(V3{0, 1, 0}, U, .7f));
        } else {
            const float back = cam == 2 ? 7.6f : 5.4f, high = cam == 2 ? 2.35f : 1.55f;
            eye = cp0 - camDir * (back - s01 * .5f) + V3{0, high, 0};
            int h = car.hint;
            eye.y = std::max(eye.y, track.ground(eye.x, eye.z, h).height + .5f);
            dir = norm(cp0 + V3{0, .72f, 0} + camDir * 2.2f - eye);
        }
        camPos = eye;
        dir = norm(dir + V3{jx, jy, 0});
        const float fov = (cam == 1 ? camFov + 8 : camFov) * .0174533f * .86f, asp = float(W) / float(H);
        const M4 vp = persp(fov, asp, cam == 1 ? .12f : .3f, 1600) * look(eye, dir, up);
        const V3 cf = norm(dir), cR = norm(cross(cf, up)), cU = cross(cR, cf);
        const V3 sun = norm({-.55f, .015f, -.83f});
        const M4 mCar = basis(R, U, -F, cp0);
        M4 inv;
        {
            const V3 b = -F;
            const float m[16] = {R.x, U.x, b.x, 0, R.y,          U.y,          b.y,          0,
                                 R.z, U.z, b.z, 0, -dot(R, cp0), -dot(U, cp0), -dot(b, cp0), 1};
            memcpy(inv.m, m, 64);
        }
        const V3 lampDir = norm(F - U * .045f), lL = cp0 + F * 2.05f - R * .58f + U * .11f,
                 lR = cp0 + F * 2.05f + R * .58f + U * .11f;
        const float braking = hands.gear < 0 ? 0 : hands.brk;
        // The eight lamps nearest to the car light things properly; the rest only glow.
        float pool[8][4] = {}, poolC[8][3] = {};
        {
            std::pair<float, const Lamp*> best8[8];
            for (auto& b : best8)
                b = {1e9f, nullptr};
            const V3 mid = cp0 + F * 12;
            for (auto& l : lamps) {
                const float d = len(l.p - mid);
                if (d > 130 || d >= best8[7].first)
                    continue;
                int k = 7;
                while (k > 0 && best8[k - 1].first > d) {
                    best8[k] = best8[k - 1];
                    --k;
                }
                best8[k] = {d, &l};
            }
            for (int i = 0; i < 8; ++i) {
                pool[i][3] = .01f;
                pool[i][1] = -9999;
                if (const Lamp* l = best8[i].second) {
                    const float fade =
                        smooth(130, 95, best8[i].first) *
                        (l->size == 2.2f ? .75f + .25f * std::sin(t * 13 + l->p.x) * std::sin(t * 7.1f) : 1);
                    pool[i][0] = l->p.x;
                    pool[i][1] = l->p.y;
                    pool[i][2] = l->p.z;
                    pool[i][3] = l->size;
                    for (int k = 0; k < 3; ++k)
                        poolC[i][k] = l->c[k] * fade * 1.05f;
                }
            }
        }
        auto common = [&](Prog& p) {
            glUseProgram(p.id);
            glUniform3f(p["uEye"], eye.x, eye.y, eye.z);
            glUniform3f(p["uSun"], sun.x, sun.y, sun.z);
            glUniform1f(p["uTime"], t);
            glUniform1i(p["uNoise"], 0);
            glUniformMatrix4fv(p["uVP"], 1, GL_FALSE, vp.m);
            glUniformMatrix4fv(p["uCar"], 1, GL_FALSE, mCar.m);
            glUniformMatrix4fv(p["uCarInv"], 1, GL_FALSE, inv.m);
            glUniform3f(p["uLampL"], lL.x, lL.y, lL.z);
            glUniform3f(p["uLampR"], lR.x, lR.y, lR.z);
            glUniform3f(p["uLampDir"], lampDir.x, lampDir.y, lampDir.z);
            glUniform1f(p["uBrake"], braking);
            glUniform1i(p["uArt"], 1);
            glUniform3f(p["uFlash"], fl * .55f, fl * .5f, fl * .75f);
            glUniform3f(p["uGust"], cp0.x, cp0.y, cp0.z);
            glUniform4fv(p["uPool"], 8, pool[0]);
            glUniform3fv(p["uPoolC"], 8, poolC[0]);
        };

        glViewport(0, 0, W, H);
        glDepthMask(GL_TRUE);
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, noise);
        // The car, then the road and land, then the sky behind them: near things first saves the most work.
        common(pCar);
        glUniform4f(pCar["uAxle"], -car.s.front, car.s.rear, -.48f + car.s.radius + .01f, 0);
        const V3 nudge{};
        (void)nudge;
        glUniformMatrix4fv(pCar["uM"], 1, GL_FALSE, mCar.m);
        if (cam != 1) {
            glDisable(GL_CULL_FACE);
            glBindVertexArray(mBody.vao);
            glDrawElements(GL_TRIANGLES, mBody.n, GL_UNSIGNED_INT, nullptr);
        }
        for (int i = 0; i < 4 && cam != 1; ++i) {
            const Wheel& wh = car.w[i];
            const bool f = i < 2, rt = i & 1;
            const float out = .80f, st = f ? car.steer : 0;
            const V3 c = cp0 + R * (rt ? out : -out) + U * (car.s.hub - (car.s.rest - wh.comp)) +
                         F * (f ? car.s.front : -car.s.rear);
            const V3 wf = F * std::cos(st) + R * std::sin(st), wr = R * std::cos(st) - F * std::sin(st),
                     ax = rt ? wr : -wr;
            const float a = wh.turn;
            const V3 y = U * std::cos(a) + wf * std::sin(a), z = cross(ax, y);
            const M4 m = basis(ax, y, z, c);
            glUniformMatrix4fv(pCar["uM"], 1, GL_FALSE, m.m);
            const bool fast = std::fabs(wh.spin) > 24;
            glUniform1f(pCar["uFast"], fast);
            const Mesh& mw = mWheel[fast];
            glDisable(GL_CULL_FACE);
            glBindVertexArray(mw.vao);
            glDrawElements(GL_TRIANGLES, mw.n, GL_UNSIGNED_INT, nullptr);
        }
        glUniform1f(pCar["uFast"], 0);
        for (auto& m : traffic.all) {
            const V3 d = m.pos - eye;
            if (len(d) > 520 || dot(d, cf) < -8)
                continue;
            const V3 mr = norm(cross(m.fwd, m.up));
            const float roll = m.kind == 1 ? .0f : .015f * std::sin(t * 6 + m.s),
                        bob = .012f * std::sin(m.turn * .7f) * std::min(1.f, m.v / 8);
            const M4 mm = basis(norm(mr + m.up * roll), norm(m.up - mr * roll), -m.fwd, m.pos + m.up * bob);
            glUniformMatrix4fv(pCar["uM"], 1, GL_FALSE, mm.m);
            glUniform1f(pCar["uLit"], m.brake);
            const Mesh& q = mVan[m.kind][m.look & 3];
            glBindVertexArray(q.vao);
            glDrawElements(GL_TRIANGLES, q.n, GL_UNSIGNED_INT, nullptr);
        }
        glUniform1f(pCar["uLit"], 0);
        glEnable(GL_CULL_FACE);
        common(pWorld);
        const float hx = std::atan(std::tan(fov / 2) * asp), hy = fov / 2;
        const V3 sideL = norm(cR * std::cos(hx) + cf * std::sin(hx)),
                 sideR = norm(cR * -std::cos(hx) + cf * std::sin(hx)),
                 sideD = norm(cU * std::cos(hy) + cf * std::sin(hy)),
                 sideU = norm(cU * -std::cos(hy) + cf * std::sin(hy));
        int tris = 0;
        auto chunks = [&](const Mesh& m, const std::vector<Chunk>& cs, float reach) {
            glBindVertexArray(m.vao);
            for (auto& c : cs) {
                const V3 d = c.mid - eye;
                if (len(d) - c.r > reach || dot(d, cf) < -c.r || dot(d, sideL) < -c.r || dot(d, sideR) < -c.r ||
                    dot(d, sideD) < -c.r || dot(d, sideU) < -c.r)
                    continue;
                tris += int(c.count / 3);
                glDrawElements(GL_TRIANGLES, GLsizei(c.count), GL_UNSIGNED_INT,
                               reinterpret_cast<void*>(size_t(c.first) * 4));
            }
        };
        life.draw(track, eye, cp0, car.speed() > 6 ? std::fabs(car.drift()) : 0, t, alive);
        if (!alive.i.empty()) {
            glBindVertexArray(mLife.vao);
            glBindBuffer(GL_ARRAY_BUFFER, mLife.vb);
            glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(alive.v.size() * sizeof(Vtx)), alive.v.data(), GL_STREAM_DRAW);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(alive.i.size() * 4), alive.i.data(), GL_STREAM_DRAW);
            glDrawElements(GL_TRIANGLES, GLsizei(alive.i.size()), GL_UNSIGNED_INT, nullptr);
            tris += int(alive.i.size() / 3);
        }
        chunks(mGrass, cg, 120);
        chunks(mRoad, cr, 1500);
        chunks(mProps, cp, 760);
        chunks(mLand, cl, 1500);
        common(pSky);
        glUniform3f(pSky["uF"], cf.x, cf.y, cf.z);
        glUniform3f(pSky["uR"], cR.x, cR.y, cR.z);
        glUniform3f(pSky["uU"], cU.x, cU.y, cU.z);
        glUniform2f(pSky["uTan"], std::tan(hx), std::tan(hy));
        glBindVertexArray(empty);
        glDisable(GL_CULL_FACE);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        common(pFx);
        glUniform1f(pFx["uSoft"], 0);
        fx.v.clear();
        auto sk = [&](V3 p, float a, float u) { fx.v.push_back({p, {0, 0, 0, a}, u, 0}); };
        for (auto& s : skids)
            if (s.k0 + s.k1 > 0 && len(s.a - eye) < 260) {
                sk(s.a, s.k0, -1);
                sk(s.b, s.k0, 1);
                sk(s.c, s.k1, 1);
                sk(s.a, s.k0, -1);
                sk(s.c, s.k1, 1);
                sk(s.d, s.k1, -1);
            }
        for (auto& m : traffic.all)
            if (len(m.pos - eye) < 200) {
                const V3 rr = norm(cross(m.fwd, m.up)) * (m.half * 1.25f), ff = m.fwd * (m.longHalf * 1.02f),
                         o = m.pos + m.up * .03f;
                const float a = m.kind == 1 ? .45f : .80f;
                sk(o - rr - ff, a, -1);
                sk(o + rr - ff, a, 1);
                sk(o + rr + ff, a, 1);
                sk(o - rr - ff, a, -1);
                sk(o + rr + ff, a, 1);
                sk(o - rr + ff, a, -1);
            }
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-2, -8);
        fx.draw();
        glDisable(GL_POLYGON_OFFSET_FILL);
        glUniform1f(pFx["uSoft"], 1);
        fx.v.clear();
        for (size_t i = 0; i < puffs.size(); ++i) {
            const Puff& p = puffs[(nextPuff + i) % puffs.size()];
            if (p.age >= p.life)
                continue;
            const float x = p.age / p.life, r = p.size + 2.1f * x * p.life * .8f,
                        a = p.heavy * (1 - x) * std::min(1.f, x * 8) * smooth(1.2f, 4, len(p.p - eye));
            const float an = p.seed * 6.28f + p.age * .4f, ca = std::cos(an) * r, sa = std::sin(an) * r;
            const V3 ax = cR * ca + cU * sa, ay = cU * ca - cR * sa;
            const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
            for (int j : {0, 1, 2, 0, 2, 3})
                fx.v.push_back(
                    {p.p + ax * q[j][0] + ay * q[j][1], {p.seed, p.seed * .37f, p.tint, a}, q[j][0], q[j][1]});
        }
        fx.draw();
        // Light in the damp air: every lamp blooms a little and leaves a streak on the wet road.
        glBlendFunc(GL_ONE, GL_ONE);
        glUniform1f(pFx["uSoft"], 2);
        fx.v.clear();
        auto glow = [&](V3 p, float size, float cr2, float cg2, float cb, float heart) {
            const V3 d = p - eye;
            const float l = len(d);
            if (l > 900 || dot(d, cf) < 0)
                return;
            const float f = std::exp(-l * .0022f);
            const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
            p = p - d * (std::min(.6f, l * .1f) / l);
            for (int j : {0, 1, 2, 0, 2, 3})
                fx.v.push_back({p + cR * (q[j][0] * size) + cU * (q[j][1] * size),
                                {cr2 * f, cg2 * f, cb * f, heart},
                                q[j][0],
                                q[j][1]});
        };
        auto streak = [&](V3 p, float ground, float w2, float cr2, float cg2, float cb) {
            const V3 d{p.x - eye.x, 0, p.z - eye.z};
            const float l = len(d);
            if (l > 160 || l < 3 || dot(d, cf) < 0)
                return;
            const float he = std::max(.3f, eye.y - ground), hp = std::max(.1f, p.y - ground), k = l * he / (he + hp);
            const V3 dn = d * (1 / l), sd = {-dn.z, 0, dn.x}, m{eye.x + dn.x * k, 0, eye.z + dn.z * k};
            int h = car.hint;
            const Ground g = track.ground(m.x, m.z, h);
            if (!g.road)
                return;
            const V3 o{m.x, g.height + .03f, m.z};
            const float ln = 1.2f + k * .22f;
            const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
            for (int j : {0, 1, 2, 0, 2, 3}) {
                V3 z = o + sd * (q[j][0] * w2) + dn * (q[j][1] * ln);
                int h2 = h;
                z.y = track.ground(z.x, z.z, h2).height + .03f;
                fx.v.push_back({z, {cr2, cg2, cb, 0}, q[j][0], q[j][1]});
            }
        };
        for (auto& l : lamps)
            if (len(l.p - eye) < 600) {
                const float k = l.size == 2.2f ? .7f + .3f * std::sin(t * 13 + l.p.x) * std::sin(t * 7.1f) : 1;
                glow(l.p, l.size * .62f, l.c[0] * .34f * k, l.c[1] * .30f * k, l.c[2] * .34f * k,
                     l.size > 4 ? 1.f : .15f);
                streak(l.p, l.ground, .42f, l.c[0] * .42f, l.c[1] * .36f, l.c[2] * .36f);
            }
        for (auto& m : traffic.all) {
            const V3 rr = norm(cross(m.fwd, m.up));
            const float toward2 = dot(norm(eye - m.pos), m.fwd), y = m.kind == 1 ? .85f : m.kind == 2 ? .93f : .73f;
            for (float e : {-1.f, 1.f}) {
                if (m.kind == 1 && e > 0)
                    continue;
                const float x = m.kind == 1 ? 0 : e * (m.half - .3f);
                const V3 a = m.pos + m.fwd * (m.longHalf + .05f) + rr * x + m.up * y,
                         b = m.pos - m.fwd * (m.longHalf + .05f) + rr * (x * 1.2f) + m.up * y;
                if (toward2 > 0) {
                    glow(a, .5f + 1.5f * toward2 * toward2, .62f * toward2, .52f * toward2, .34f * toward2, 1);
                    streak(a, m.pos.y, .30f, .5f * toward2, .42f * toward2, .28f * toward2);
                } else {
                    const float k = .25f + .55f * m.brake;
                    glow(b, .42f, k, .02f, .015f, .5f);
                    streak(b, m.pos.y, .22f, k * .6f, .012f, .01f);
                }
            }
        }
        if (cam != 1) {
            const float toward2 = dot(norm(eye - cp0), F), k = .16f + .5f * braking;
            if (toward2 < .2f)
                for (float e : {-1.f, 1.f}) {
                    const V3 b = cp0 - F * 2.24f + R * (e * .56f) + U * .24f;
                    glow(b, .42f, k, .012f, .008f, 0);
                    streak(b, cp0.y - .48f, .26f, k * .5f, .01f, .006f);
                }
            else
                for (float e : {-1.f, 1.f})
                    glow(cp0 + F * 2.05f + R * (e * .60f) + U * .10f, .8f * toward2, .5f, .42f, .3f, .6f);
            if (flame > 0)
                for (float e : {-1.f, 1.f}) {
                    const V3 o = cp0 - F * 2.32f + R * (e * .50f) - U * .19f;
                    for (int i = 0; i < 4; ++i)
                        glow(o - F * (.10f + .13f * float(i) * flame), (.17f - .028f * float(i)) * (1 + flame),
                             .9f * flame, (.50f - .10f * float(i)) * flame, (.30f - .09f * float(i)) * flame,
                             i ? 0.f : 1.f);
                    glow(o, .9f, .32f * flame, .15f * flame, .05f * flame, 0);
                }
        }
        for (auto& q : sparks)
            if (q.age < .6f)
                glow(q.p, .07f, 1 - q.age, .55f - q.age * .8f, .15f, 1);
        for (V3 f : life.fires)
            if (len(f - eye) < 120)
                for (int i = 0; i < 4; ++i) {
                    const float a = std::fmod(t * 1.7f + float(i) * .25f, 1.f);
                    glow(f + V3{.10f * std::sin(t * 9 + float(i) * 2), .15f + .7f * a,
                                .08f * std::cos(t * 8 + float(i))},
                         .30f * (1 - a * .7f), .9f * (1 - a), .38f * (1 - a), .06f, 0);
                }
        for (int i = 0; i < 70;
             ++i) { // fireflies: each one belongs to a place, wanders there and blinks in its own time
            auto h = [&](int k) {
                unsigned v = unsigned(i) * 2654435761u + unsigned(k) * 974711u;
                v ^= v >> 15;
                v *= 2246822519u;
                v ^= v >> 13;
                return float(v & 0xffff) / 65535.f;
            };
            const float cell = 90;
            float x = h(1) * cell, z = h(2) * cell;
            x += cell * std::round((eye.x + cf.x * 35 - x) / cell);
            z += cell * std::round((eye.z + cf.z * 35 - z) / cell);
            x += 1.6f * std::sin(t * .5f + h(3) * 9);
            z += 1.6f * std::cos(t * .43f + h(4) * 9);
            const float bl = std::pow(std::max(0.f, std::sin(t * (1.1f + h(5)) + h(6) * 9)), 6.f);
            if (bl < .03f)
                continue;
            int hh = car.hint;
            const Ground g = track.ground(x, z, hh);
            if (std::fabs(g.lateral) < 8)
                continue;
            const float y = (g.lateral > 60 || g.lateral < -60 ? track.grid(x, z) : g.height) + .5f + 1.3f * h(7);
            glow({x, y, z}, .16f, .45f * bl, .62f * bl, .12f * bl, 1);
        }
        fx.draw();
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_TRUE);
        // Reading matter
        hud.s.v.clear();
        const float X = float(W), Y = float(H), k1 = ui, white[4] = {.96f, .94f, .90f, 1},
                    dim[4] = {.96f, .94f, .90f, .55f}, hot[4] = {1, .54f, .24f, 1}, red[4] = {1, .24f, .16f, 1},
                    faint[4] = {.96f, .94f, .90f, .16f};
        {
            const float rx = X - 48 * k1, by = Y - 46 * k1;
            hud.text(hud.big, rx - 64 * k1, by, std::to_string(int(sp * 3.6f + .5f)), white, 1, true);
            hud.text(hud.small, rx - 54 * k1, by, "km/h", dim);
            hud.text(hud.mid, rx - 54 * k1, by - 34 * k1, car.gear < 0 ? "R" : std::to_string(car.gear),
                     car.rpm > 6900 ? red : hot);
            if (!hands.automatic)
                hud.text(hud.small, rx - 26 * k1, by - 34 * k1, "M", dim);
            constexpr int N = 40;
            const float w = 252 * k1, x0 = rx - w, y0 = by + 14 * k1, step = w / N;
            for (int i = 0; i < N; ++i) {
                const float at = float(i + 1) / N * 7600;
                hud.rect(std::floor(x0 + float(i) * step), y0, std::floor(step - 2 * k1), 7 * k1,
                         car.rpm < at ? faint
                         : at > 6800  ? red
                                      : white);
            }
        }
        hud.text(hud.mid, 44 * k1, 62 * k1, clock(lapT), white, 0, true);
        if (best > 0)
            hud.text(hud.small, 44 * k1, 86 * k1,
                     "Best " + clock(best) + (lastLap > 0 ? "   Last " + clock(lastLap) : ""), dim);
        if (slideShow > 25 && slideAge < 1.6f) {
            float c[4] = {hot[0], hot[1], hot[2], slideAge < .7f ? 1.f : 1 - (slideAge - .7f) / .9f};
            hud.text(hud.mid, X / 2, 92 * k1, "Slide " + std::to_string(int(slideShow)), c, .5f, true);
            if (slideAge < .1f)
                hud.text(hud.small, X / 2, 116 * k1,
                         std::to_string(int(std::fabs(car.drift()) * 57.3f + .5f)) + " degrees", dim, .5f);
        }
        { // The map: only the road itself, turning with you, clear just ahead and almost gone at the rim. No frame.
            const float cx = 150 * k1, cy = Y - 150 * k1, rad = 118 * k1, zoom = k1 * mix(.42f, .25f, s01);
            const V3 mf = norm(V3{camDir.x, 0, camDir.z}), mr{-mf.z, 0, mf.x};
            const V3 at0 = cp0 + mf * (rad * .30f / zoom);
            auto P2 = [&](V3 p) {
                const V3 d = p - at0;
                return V3{cx + dot(d, mr) * zoom, cy - dot(d, mf) * zoom, 0};
            };
            auto rim = [&](V3 q) { return smooth(rad, rad * .55f, std::hypot(q.x - cx, q.y - cy)); };
            const int n = int(track.pts.size());
            auto ribbon = [&](float w, bool shade) {
                for (int i = 0; i < n; i += 4) {
                    const V3 a = P2(track.at(i).p), b = P2(track.at(i + 4).p);
                    const float ra = rim(a), rb = rim(b);
                    if (ra + rb <= 0)
                        continue;
                    int ah = i - car.hint;
                    if (ah > n / 2)
                        ah -= n;
                    if (ah < -n / 2)
                        ah += n;
                    const bool front = (dot(car.vel, track.at(car.hint).dir) >= 0 ? ah : -ah) > 0 && std::abs(ah) < 170;
                    const float base = shade ? .34f : front ? mix(.95f, .42f, float(std::abs(ah)) / 170) : .30f;
                    const float tight = front && !shade ? smooth(1 / 90.f, 1 / 32.f, std::fabs(track.at(i).curve)) : 0;
                    V3 d = norm(V3{b.x - a.x, b.y - a.y, 0});
                    if (std::hypot(b.x - a.x, b.y - a.y) < 1e-3f)
                        continue;
                    const float nx = -d.y * w * k1, ny = d.x * w * k1, ex = d.x * .6f, ey = d.y * .6f;
                    const float col[3] = {shade ? 0.f : mix(.98f, 1, tight), shade ? 0.f : mix(.95f, .46f, tight),
                                          shade ? .02f : mix(.88f, .16f, tight)};
                    auto pt = [&](V3 p, float sx, float al) {
                        hud.s.v.push_back({p.x + nx * sx, p.y + ny * sx, -1, -1, {col[0], col[1], col[2], al}});
                    };
                    const V3 a2{a.x - ex, a.y - ey, 0}, b2{b.x + ex, b.y + ey, 0};
                    pt(a2, -1, ra * base);
                    pt(b2, -1, rb * base);
                    pt(b2, 1, rb * base);
                    pt(a2, -1, ra * base);
                    pt(b2, 1, rb * base);
                    pt(a2, 1, ra * base);
                }
            };
            ribbon(4.2f, true);
            ribbon(2.1f, false);
            auto dot2 = [&](V3 p, float r2, const float* c, float al) {
                const V3 q = P2(p);
                const float a = rim(q) * al;
                if (a <= 0)
                    return;
                const float cc[4] = {c[0], c[1], c[2], a};
                for (int i = 0; i < 8; ++i) {
                    const float u0 = .7853982f * float(i), u1 = u0 + .7853982f;
                    for (V3 z : {V3{0, 0, 0}, V3{std::cos(u0), std::sin(u0), 0}, V3{std::cos(u1), std::sin(u1), 0}})
                        hud.s.v.push_back(
                            {q.x + z.x * r2 * k1, q.y + z.y * r2 * k1, -1, -1, {cc[0], cc[1], cc[2], cc[3]}});
                }
            };
            for (auto& m : traffic.all)
                dot2(m.pos, m.kind == 1 ? 2.f : 2.9f, white, .55f);
            dot2(track.at(0).p, 3.4f, hot, .8f);
            const V3 q = P2(cp0);
            const V3 hd{dot(F, mr), -dot(F, mf), 0}, sd{-hd.y, hd.x, 0};
            for (float g : {1.55f, 1.f}) {
                const float s2 = 7.5f * k1 * g;
                const V3 tip = q + hd * (s2 * 1.25f), l = q - hd * s2 * .8f - sd * s2 * .8f, bk = q - hd * s2 * .35f,
                         r2 = q - hd * s2 * .8f + sd * s2 * .8f;
                const float c[4] = {g > 1.2f ? .02f : hot[0], g > 1.2f ? .02f : hot[1], g > 1.2f ? .03f : hot[2],
                                    g > 1.2f ? .55f : 1.f};
                for (V3 z : {tip, l, bk, tip, bk, r2})
                    hud.s.v.push_back({z.x, z.y, -1, -1, {c[0], c[1], c[2], c[3]}});
            }
        }
        if (hint > 0 && !demo && !paused) {
            float c[4] = {.96f, .94f, .90f, std::min(1.f, hint) * .85f};
            hud.text(hud.small, X / 2, Y - 74 * k1,
                     "Arrows or WASD to drive.  Space for the handbrake.  R puts you back on the road.", c, .5f);
            hud.text(hud.small, X / 2, Y - 50 * k1,
                     std::string("C camera.  M gears: ") +
                         (hands.automatic ? "automatic" : "manual, Shift up, Ctrl down") + ".  Esc pause.",
                     c, .5f);
        }
        if (paused) {
            const float v[4] = {.03f, .025f, .04f, .62f};
            hud.rect(0, 0, X, Y, v);
            hud.text(hud.mid, X / 2, Y / 2 - 8 * k1, "Paused", white, .5f);
            hud.text(hud.small, X / 2, Y / 2 + 22 * k1, "Esc to keep driving.  Q to leave.", dim, .5f);
        }
        glDisable(GL_DEPTH_TEST);
        glUseProgram(pHud.id);
        glUniform2f(pHud["uSize"], X, Y);
        glUniform1i(pHud["uFont"], 0);
        glBindTexture(GL_TEXTURE_2D, hud.tex);
        hud.s.draw();
        (void)quitAsk;
        if (shot && t >= shotAt) {
            std::vector<unsigned char> px(size_t(W * H * 3));
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, px.data());
            FILE* f = fopen(shot, "wb");
            fprintf(f, "P6 %d %d 255\n", W, H);
            for (int y = H - 1; y >= 0; --y)
                fwrite(&px[size_t(y * W * 3)], 3, size_t(W), f);
            fclose(f);
            printf("%d triangles, %.0f km/h at %d m, gl error %u\n", tris, sp * 3.6f, car.hint * 2, glGetError());
            run = false;
        }
        if (bench) {
            glFinish();
            frames.push_back(float(double(SDL_GetTicksNS() - frameStart) * 1e-6));
            if (getenv("SLOW") && frames.back() > 18)
                printf("  %.2fs %.1f ms, %d triangles, %zu smoke corners\n", t, frames.back(), tris, fx.v.size());
        }
        SDL_GL_SwapWindow(win);
    }
    if (bench && frames.size() > 30) {
        frames.erase(frames.begin(), frames.begin() + 10);
        std::vector<float> s = frames;
        std::sort(s.begin(), s.end());
        float sum = 0;
        for (float f : s)
            sum += f;
        printf("%zu frames at %dx%d: middle %.1f ms, slowest 1%% %.1f ms, worst %.1f ms, mean %.1f ms (budget 16.7)\n",
               s.size(), W, H, s[s.size() / 2], s[s.size() * 99 / 100], s.back(), sum / float(s.size()));
    }
    if (audio)
        SDL_DestroyAudioStream(audio);
    delete snd;
    SDL_Quit();
    return 0;
}
