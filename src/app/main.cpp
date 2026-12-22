#include "app/camera.hpp"
#include "app/menu.hpp"
#include "audio/sound.hpp"
#include "render/scene.hpp"

#include <cstring>
#include <future>
namespace {
const std::string kAssets = USIKU_ROOT "/assets";
struct Options {
    bool demo = false, windowed = false, empty = false;
    int skill = 0, cam = 0, quality = -1, at = 0, width = 1366;
    float bench = 0, shotAt = 0, scale = 0, night = -1;
    const char *shot = nullptr, *race = nullptr, *route = nullptr, *page = nullptr;
    bool offline() const { return shot || bench > 0; }
};
Options read(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto text = [&]() -> const char* { return i + 1 < argc ? argv[++i] : ""; };
        auto number = [&] { return float(atof(text())); };
        if (a == "--demo")
            o.demo = true; // the computer drives
        else if (a == "--sideways")
            o.demo = true, o.skill = 1;
        else if (a == "--race")
            o.race = text(); // straight into an event
        else if (a == "--route")
            o.route = text(); // out on the road, along an event's route
        else if (a == "--at")
            o.at = int(number()) / 2; // metres along it
        else if (a == "--page")
            o.page = text();
        else if (a == "--bench")
            o.bench = number();
        else if (a == "--shot")
            o.shot = text(), o.shotAt = number();
        else if (a == "--cam")
            o.cam = std::clamp(int(number()), 0, 2);
        else if (a == "--quality")
            o.quality = std::clamp(int(number()), 0, 2);
        else if (a == "--size")
            o.width = std::max(160, int(number())); // with --bench or --shot, always 16 by 9
        else if (a == "--scale")
            o.scale = std::clamp(number(), .3f, 1.f); // hold the picture at one sharpness
        else if (a == "--night")
            o.night = clamp01(number());
        else if (a == "--window")
            o.windowed = true;
        else if (a == "--empty")
            o.empty = true;
        else
            fprintf(stderr, "don't know %s\n", a.c_str());
    }
    return o;
}
/// The loudspeaker side: SDL asks for sound on its own thread, and the car answers from the last numbers it was given.
class Speaker {
public:
    Speaker() : car(48000) {
        const SDL_AudioSpec want{SDL_AUDIO_F32, 2, 48000};
        SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
        out = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &want, feed, this);
        if (out)
            SDL_ResumeAudioStreamDevice(out);
        else
            fprintf(stderr, "no sound: %s\n", SDL_GetError());
    }
    ~Speaker() {
        if (out)
            SDL_DestroyAudioStream(out);
    }
    Speaker(const Speaker&) = delete;
    Speaker& operator=(const Speaker&) = delete;
    Hear hear;

private:
    static void SDLCALL feed(void* self, SDL_AudioStream* s, int need, int) {
        Speaker& me = *static_cast<Speaker*>(self);
        float block[2048];
        while (need > 0) {
            const int f = std::min(1024, need / 8 + (need % 8 ? 1 : 0));
            me.car.render(me.hear, block, f);
            SDL_PutAudioStreamData(s, block, f * 8);
            need -= f * 8;
        }
    }
    CarSound car;
    SDL_AudioStream* out = nullptr;
};
/// What the microphone in the car would notice about the world around it.
void listen(Hear& h, const Game& g, bool inside, float volume) {
    const Car& car = g.car;
    h.from(car, g.gas);
    h.inside = inside ? 1.f : 0.f;
    h.volume = volume;
    const Spot s = car.here;
    float town = 0, left = 0, right = 0;
    if (s.road >= 0 && std::fabs(s.lateral) < 40) {
        const Road& r = g.world.roads[size_t(s.road)];
        const size_t i = size_t(s.i);
        town = std::max(r.town[i], r.isStreet() ? .55f : 0.f);
        const bool with = dot(car.fwd(), r.at(s.i).dir) > 0;
        left = std::max(r.rail[i] & (with ? 1 : 2) ? 1.f : 0.f, town * .6f);
        right = std::max(r.rail[i] & (with ? 2 : 1) ? 1.f : 0.f, town * .6f);
    }
    h.village = town;
    h.wallL = left;
    h.wallR = right;
    h.scrape = car.scrape * clamp01(car.speed() / 12);
    h.thump = std::max(g.traffic.hit, car.crash);
    const Mover* near = nullptr;
    float closest = 1e9f;
    for (const Mover& m : g.traffic.all) {
        const float d = len(m.pos - car.pos) - (m.horn > 0 ? 25 : 0);
        if (d < closest) {
            closest = d;
            near = &m;
        }
    }
    if (!near)
        return;
    const V3 d = near->pos - car.pos;
    const float l = std::max(.5f, len(d));
    h.nearGap = l;
    h.nearPan = std::clamp(dot(d, car.right()) / l, -1.f, 1.f);
    h.nearRush = -dot(near->vel - car.vel, d) / l;
    h.nearKind = near->ride == Ride::Boda || near->ride == Ride::TukTuk ? 1.f : near->ride == Ride::Lorry ? 2.f : 0.f;
    h.horn = near->horn > 0 ? 1.f : 0.f;
}
bool photograph(const char* file, int W, int H) {
    std::vector<unsigned char> px(size_t(W * H * 3));
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    FILE* f = fopen(file, "wb");
    if (!f)
        return false;
    fprintf(f, "P6 %d %d 255\n", W, H);
    for (int y = H - 1; y >= 0; --y)
        fwrite(&px[size_t(y * W * 3)], 3, size_t(W), f);
    fclose(f);
    return true;
}
const Event* eventCalled(const char* id) {
    for (const Event& e : events())
        if (id && !strcmp(e.id, id))
            return &e;
    return nullptr;
}
} // namespace
int main(int argc, char** argv) {
    const Options o = read(argc, argv);
    const bool offline = o.offline();
    SDL_SetHint(SDL_HINT_APP_ID, "studio.usiku.Usiku");
    if (!SDL_Init(SDL_INIT_VIDEO | (offline ? 0 : SDL_INIT_AUDIO))) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    // The player's own save is never touched while taking pictures or measuring
    std::string save;
    if (!offline && !o.demo)
        if (char* p = SDL_GetPrefPath("Usiku", "Usiku")) {
            save = std::string(p) + "save.txt";
            SDL_free(p);
        }
    Career past;
    if (!save.empty())
        past.load(save);
    if (o.quality >= 0)
        past.quality = o.quality;
    const Quality q = quality(past.quality);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    int W = o.width, H = o.width == 1366 ? 768 : o.width * 9 / 16;
    const bool window = o.windowed || offline || !past.fullscreen;
    SDL_Window* win =
        SDL_CreateWindow("Usiku", W, H, SDL_WINDOW_OPENGL | (window ? SDL_WINDOW_RESIZABLE : SDL_WINDOW_FULLSCREEN));
    SDL_GLContext gl = win ? SDL_GL_CreateContext(win) : nullptr;
    if (!gl || !loadGl()) {
        fprintf(stderr, "graphics: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetSwapInterval(offline ? 0 : 1);
    if (!offline)
        SDL_HideCursor();
    SDL_GetWindowSizeInPixels(win, &W, &H);
    auto hud = std::make_unique<Hud>(W, H, kAssets);

    // The logo is up within a moment; the world, the paint and the horizon are made behind it.
    const Uint64 began = SDL_GetTicksNS();
    auto since = [&] { return float(double(SDL_GetTicksNS() - began) * 1e-9); };
    bool run = true;
    auto waitScreen = [&](float done, const char* what) {
        for (SDL_Event e; SDL_PollEvent(&e);)
            if (e.type == SDL_EVENT_QUIT)
                run = false;
        SDL_GetWindowSizeInPixels(win, &W, &H);
        glViewport(0, 0, W, H);
        hud->begin();
        hud->loading(done, since(), what);
        hud->end();
        SDL_GL_SwapWindow(win);
    };
    auto worldComing = std::async(std::launch::async, [] { return std::make_unique<World>(); });
    auto paintComing = std::async(std::launch::async, paintPictures, USIKU_ROOT "/assets/Archivo-Bold.ttf");
    auto ready = [](auto& f) { return f.wait_for(std::chrono::seconds(0)) == std::future_status::ready; };
    while (run && !(ready(worldComing) && ready(paintComing)))
        waitScreen(.4f * (1 - std::exp(-since() * .9f)), "Raising the land");
    const std::unique_ptr<World> world = worldComing.get();
    const Pictures pictures = paintComing.get();
    Scene scene(*world, pictures, q);
    if (o.scale > 0)
        scene.canvas.scale = o.scale, scene.canvas.fixed = true;
    else
        scene.canvas.fixed = o.shot != nullptr;
    Game game(*world);
    game.me = past;
    game.home();
    if (o.empty)
        game.traffic.density = 0;
    Menu menu;
    Route demoRoute;
    Autopilot robot{.skill = o.skill, .push = .72f};
    if (const Event* e = eventCalled(o.race)) {
        game.me.rep = std::max(game.me.rep, Career::repFor(e->level));
        game.enter(*e);
        demoRoute = game.race->route;
        menu.show(Menu::Page::None);
    } else if (const Event* r = eventCalled(o.route ? o.route : o.demo ? "uhuru-loop" : nullptr)) {
        demoRoute = raceRoute(*world, *r);
        const RoadPoint& p = demoRoute.at(o.at);
        game.drive();
        game.car.place(*world, p.p - p.right * (demoRoute.width(o.at) * .4f), p.dir);
        robot.lane = -demoRoute.width(o.at) * .4f;
        menu.show(Menu::Page::None);
    }
    if (o.page) {
        const std::string p = o.page;
        menu.show(p == "races"      ? Menu::Page::Races
                  : p == "garage"   ? Menu::Page::Garage
                  : p == "settings" ? Menu::Page::Settings
                  : p == "pause"    ? Menu::Page::Pause
                  : p == "result"   ? Menu::Page::Result
                                    : Menu::Page::Main);
    }
    for (float d = 0; run && d < 1;) {
        d = scene.tiles.load(game.car.pos);
        waitScreen(.4f + .6f * d, "Lighting the streets");
    }
    // Long enough to see the mark, never longer than the work needs otherwise
    while (run && !offline && !o.demo && since() < 2.2f)
        waitScreen(1, "Lighting the streets");
    std::unique_ptr<Speaker> speaker = offline ? nullptr : std::make_unique<Speaker>();
    Camera camera;
    camera.seat = o.cam;
    camera.cut(Pose(game.car, 0));
    std::vector<float> frames, handed; // whole frames, and the processor's share of them
    float t = 0, sinceSave = 0, fade = 1, over = 0;
    unsigned bangs = 0;
    Game::Mode was = game.mode;
    Uint64 prev = SDL_GetTicksNS();
    auto keep = [&] {
        if (!save.empty() && !game.me.save(save))
            fprintf(stderr, "could not save to %s\n", save.c_str());
        sinceSave = 0;
    };
    auto moved = [&] { // the car is somewhere else now: cut to it
        camera.cut(Pose(game.car, 0));
        scene.effects.lift();
        fade = 1;
    };
    auto answer = [&](Menu::Ask a) {
        if (a == Menu::Ask::Quit)
            run = false;
        else if (a == Menu::Ask::Drive)
            game.drive();
        else if (a == Menu::Ask::Race && menu.chosen) {
            game.enter(*menu.chosen);
            moved();
        } else if (a == Menu::Ask::Again && game.race) {
            const Event& e = game.race->event;
            game.enter(e);
            moved();
        } else if (a == Menu::Ask::Leave)
            game.leave();
        else if (a == Menu::Ask::Home) {
            game.home();
            moved();
        } else if (a == Menu::Ask::Changed) {
            scene.tiles.reach = quality(game.me.quality).reach;
            if (!offline && !o.windowed && bool(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN) != game.me.fullscreen)
                SDL_SetWindowFullscreen(win, game.me.fullscreen);
        }
        if (a != Menu::Ask::Nothing)
            keep();
    };
    while (run) {
        const Uint64 frameStart = SDL_GetTicksNS();
        const bool inMenu = menu.page != Menu::Page::None;
        for (SDL_Event e; SDL_PollEvent(&e);) {
            if (e.type == SDL_EVENT_QUIT)
                run = false;
            if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST && !offline && !o.demo && !inMenu)
                menu.show(Menu::Page::Pause);
            if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
                SDL_GetWindowSizeInPixels(win, &W, &H);
                hud = std::make_unique<Hud>(W, H, kAssets); // letters are drawn for one exact size, so make them again
            }
            if (e.type != SDL_EVENT_KEY_DOWN || (e.key.repeat && !inMenu))
                continue;
            using K = Menu::Key;
            const SDL_Scancode c = e.key.scancode;
            if (c == SDL_SCANCODE_F11) {
                game.me.fullscreen = !(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN);
                SDL_SetWindowFullscreen(win, game.me.fullscreen);
            } else if (menu.page != Menu::Page::None) {
                if (c == SDL_SCANCODE_UP || c == SDL_SCANCODE_W)
                    menu.key(K::Up, game);
                else if (c == SDL_SCANCODE_DOWN || c == SDL_SCANCODE_S)
                    menu.key(K::Down, game);
                else if (c == SDL_SCANCODE_LEFT || c == SDL_SCANCODE_A)
                    answer(menu.key(K::Left, game));
                else if (c == SDL_SCANCODE_RIGHT || c == SDL_SCANCODE_D)
                    answer(menu.key(K::Right, game));
                else if (c == SDL_SCANCODE_RETURN || c == SDL_SCANCODE_SPACE || c == SDL_SCANCODE_KP_ENTER)
                    answer(menu.key(K::Enter, game));
                else if (c == SDL_SCANCODE_ESCAPE || c == SDL_SCANCODE_BACKSPACE)
                    answer(menu.key(K::Back, game));
            } else if (c == SDL_SCANCODE_ESCAPE)
                menu.show(Menu::Page::Pause);
            else if (c == SDL_SCANCODE_R) {
                game.putBack();
                moved();
            } else if (c == SDL_SCANCODE_C)
                camera.seat = (camera.seat + 1) % Camera::Seats;
            else if (c == SDL_SCANCODE_M) {
                game.hands.automatic = game.me.automatic = !game.hands.automatic;
                game.hands.gear = std::max(1, game.car.gear);
            } else if (c == SDL_SCANCODE_RETURN && game.nearby() && game.open(*game.nearby())) {
                game.enter(*game.nearby());
                moved();
            }
        }
        const bool* k = SDL_GetKeyboardState(nullptr);
        Keys keys = {k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W],
                     k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S],
                     k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A],
                     k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D],
                     k[SDL_SCANCODE_SPACE],
                     k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT] || k[SDL_SCANCODE_E],
                     k[SDL_SCANCODE_LCTRL] || k[SDL_SCANCODE_RCTRL] || k[SDL_SCANCODE_Q]};
        const bool still =
            menu.page != Menu::Page::None && menu.page != Menu::Page::Result && game.mode != Game::Mode::Menu;
        const float real = offline ? 1 / 60.f : std::clamp(float(double(frameStart - prev) * 1e-9), .0005f, .05f),
                    dt = still ? 0 : real;
        prev = frameStart;
        t += dt;
        if (o.demo && game.mode != Game::Mode::Menu)
            keys = robot(demoRoute, game.car, dt);
        if (menu.page != Menu::Page::None)
            keys = {};
        game.run(keys, dt);
        if (o.empty)
            game.traffic.clear();
        if (game.mode == Game::Mode::Over && was != Game::Mode::Over)
            over = 0, keep();
        was = game.mode;
        if (game.mode == Game::Mode::Over) { // cross the line, breathe, then the board
            const float before = over;
            over += real;
            if (before < 1.6f && over >= 1.6f)
                menu.show(Menu::Page::Result);
        }
        sinceSave += real;
        if (sinceSave > 60)
            keep();
        Moment now;
        const float ahead = game.leftover();
        now.time = t;
        now.night = o.night >= 0 ? o.night : game.night();
        for (Car* c : game.cars())
            now.cars.push_back(Pose(*c, ahead));
        now.hues.push_back(game.me.hue);
        now.brakes.push_back(game.brake);
        if (game.race)
            for (auto& r : game.race->rivals) {
                now.hues.push_back(r->hue);
                now.brakes.push_back(r->hands.brk);
            }
        now.traffic = &game.traffic;
        const Pose& me = now.cars[0];
        const float aspect = float(W) / float(H);
        const bool grid = game.race && game.race->stage == Race::Stage::Grid && game.race->countdown > 2.6f,
                   showing = game.mode == Game::Mode::Menu || menu.page == Menu::Page::Result;
        if (showing)
            now.view = Camera::round(*world, me, .75f + .35f * std::sin(t * .11f), 6.4f, .55f,
                                     menu.page == Menu::Page::Result ? 0 : 1.5f, aspect);
        else if (grid)
            now.view = Camera::round(*world, me, 2.5f + (3.6f - game.race->countdown) * .5f, 5.6f, 1.1f, 0, aspect);
        else
            now.view = camera.chase(*world, me, dt, t, aspect);
        now.hideOwnCar = camera.seat == Camera::Bonnet && !showing && !grid;
        if (game.mode == Game::Mode::Drive)
            for (const Event& e : events()) // two flares stand where a race starts
                if (const V3 p = game.startOf(e); len(p - me.p) < 500)
                    for (float s : {-1.f, 1.f}) {
                        const V3 at{p.x + s * 4, 0, p.z};
                        const float beat = .75f + .25f * std::sin(t * 5 + s);
                        now.beacons.push_back({{at.x, world->height(at.x, at.z) + 1.1f, at.z},
                                               (game.open(e) ? V3{.62f, .34f, 1} : V3{.22f, .22f, .26f}) * beat,
                                               2.6f});
                    }
        if (game.race && game.mode == Game::Mode::Race) { // and where it ends
            const Route& r = game.race->route;
            const RoadPoint& p = r.at(r.loop ? kStartLine : int(r.p.size()) - 12);
            if (len(p.p - me.p) < 600)
                for (float s : {-1.f, 1.f})
                    for (float h : {.6f, 1.8f, 3.f})
                        now.beacons.push_back(
                            {p.p + p.right * (s * (r.width(kStartLine) + .6f)) + V3{0, h, 0}, {.9f, .36f, .12f}, 1.5f});
        }
        if (speaker) {
            listen(speaker->hear, game, now.hideOwnCar,
                   still ? 0 : float(game.me.volume) / 10 * (game.mode == Game::Mode::Menu ? .5f : 1));
            const unsigned b = speaker->hear.bangs.load(std::memory_order_relaxed);
            if (b != bangs)
                scene.effects.bang();
            bangs = b;
        }
        scene.effects.update(*world, now.cars, scene.tiles.fires, dt, t);
        scene.tiles.update(me.p, game.car.vel);
        scene.draw(now, W, H);
        hud->begin();
        if (!showing && menu.page == Menu::Page::None)
            hud->driving(game, camera.aim, me.p, me.f, dt);
        fade = std::max(0.f, fade - real * 2.2f);
        if (fade > 0)
            hud->t.rect(0, 0, float(W), float(H), ink::Night.fade(smooth(0, 1, fade)));
        menu.draw(*hud, game, real);
        hud->end();
        if (o.shot && t >= o.shotAt) {
            run = false;
            if (!photograph(o.shot, W, H))
                fprintf(stderr, "could not write %s\n", o.shot);
            printf("%d triangles, %.0f km/h in %s, %d squares waiting, gl error %u\n", scene.triangles,
                   double(game.car.speed() * 3.6f), world->placeName(me.p.x, me.p.z), scene.tiles.waiting,
                   glGetError());
        }
        if (o.bench > 0) {
            handed.push_back(float(double(SDL_GetTicksNS() - frameStart) * 1e-6));
            glFinish();
            frames.push_back(float(double(SDL_GetTicksNS() - frameStart) * 1e-6));
            if (getenv("SLOW") && frames.back() > 18)
                printf("  %.2fs %.1f ms, %d triangles\n", double(t), double(frames.back()), scene.triangles);
            if (t >= o.bench)
                run = false;
        }
        SDL_GL_SwapWindow(win);
    }
    if (frames.size() > 30) {
        frames.erase(frames.begin(), frames.begin() + 10);
        std::sort(frames.begin(), frames.end());
        float sum = 0;
        for (float f : frames)
            sum += f;
        std::sort(handed.begin(), handed.end());
        printf("picture at %.0f%% sharpness, graphics card %.1f ms\n", double(scene.canvas.scale * 100),
               double(scene.canvas.gpuMs));
        printf("processor %.1f ms of each frame, slowest 1%% %.1f ms\n", double(handed[handed.size() / 2]),
               double(handed[handed.size() * 99 / 100]));
        printf("%zu frames at %dx%d: middle %.1f ms, slowest 1%% %.1f ms, worst %.1f ms, mean %.1f ms (budget 16.7)\n",
               frames.size(), W, H, double(frames[frames.size() / 2]), double(frames[frames.size() * 99 / 100]),
               double(frames.back()), double(sum / float(frames.size())));
    }
    keep();
    speaker.reset();
    SDL_Quit();
    return 0;
}
