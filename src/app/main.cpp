#include "app/atlas.hpp"
#include "app/camera.hpp"
#include "app/director.hpp"
#include "app/menu.hpp"
#include "app/moments.hpp"
#include "app/radio.hpp"
#include "app/speaker.hpp"
#include "app/stage.hpp"
#include "app/street.hpp"
#include "app/tuner.hpp"
#include "render/scene.hpp"

#include <cstring>
#include <ctime>
#include <future>
#include <utility>
namespace {
const std::string kAssets = USIKU_ROOT "/assets";
struct Options {
    bool demo = false, windowed = false, empty = false;
    bool paced = false;
    int start = -1;
    int skill = 0, cam = 0, quality = -1, at = 0, width = 1366;
    float bench = 0, shotAt = 0, scale = 0, hour = -1, rain = -1, wanted = 0;
    bool behind = false, patrol = false;
    const char* scene = nullptr; // a staged moment on foot: street, fight, guns, talk, carry
    const char *shot = nullptr, *race = nullptr, *route = nullptr, *page = nullptr, *guide = nullptr;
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
        else if (a == "--guide")
            o.guide = text(); // shows the way to a place
        else if (a == "--foot")
            o.scene = text();
        else if (a == "--bench")
            o.bench = number();
        else if (a == "--paced")
            o.paced = true; // with --bench: sixty a second like a screen, not as fast as it goes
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
        else if (a == "--hour")
            o.hour = number(); // start at this time of day
        else if (a == "--patrol")
            o.patrol = true; // watch the last police car instead
        else if (a == "--behind")
            o.behind = true; // look back
        else if (a == "--wanted")
            o.wanted = number(); // start with the police after you, 0..5
        else if (a == "--rain")
            o.rain = clamp01(number()); // hold the weather there
        else if (a == "--window")
            o.windowed = true;
        else if (a == "--start")
            o.start = int(number()); // begin where this number leads, as a new evening would
        else if (a == "--empty")
            o.empty = true;
        else {
            const bool asked = a == "--help" || a == "-h";
            if (!asked)
                fprintf(stderr, "there is no option %s\n", a.c_str());
            fputs("usiku [--window] [--quality 0|1|2]\n"
                  "For looking and measuring:\n"
                  "  --demo --sideways --race <id> --route <id> --at <metres> --foot <scene> --page <name> --guide "
                  "<place>\n"
                  "  --hour <0..24> --rain <0..1> --wanted <0..5> --empty --cam 0|1|2 --behind --patrol --start <n>\n"
                  "  --bench <seconds> [--paced] --shot <file.ppm> <second> --size <width> --scale <.3..1>\n",
                  asked ? stdout : stderr);
            exit(asked ? 0 : 2);
        }
    }
    return o;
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
    // Without a window nobody is playing: make no noise and leave their save alone. Checks run at night too.
    const char* screen = SDL_GetCurrentVideoDriver();
    const bool unseen = screen && !strcmp(screen, "offscreen");
    const char* sound = getenv("SDL_AUDIO_DRIVER"); // the silent driver still runs all of the sound code
    const bool silent = sound && !strcmp(sound, "dummy");
    // The player's own save is never touched while taking pictures or measuring
    std::string save;
    if (!offline && !o.demo && !unseen)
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
    for (const char* name : {o.race, o.route})
        if (name && !eventCalled(name)) {
            fprintf(stderr, "there is no event called \"%s\". There are:\n", name);
            for (const Event& e : events())
                fprintf(stderr, "  %s\n", e.id);
            return 2;
        }
    Game game(*world);
    game.me = past;
    game.sky.time = past.sky;
    if (o.hour >= 0)
        game.sky.until(o.hour);
    if (offline || o.demo)
        game.home();
    else
        game.wake(unsigned(std::time(nullptr)));
    if (o.start >= 0)
        game.wake(unsigned(o.start));
    if (o.empty)
        game.traffic.density = 0;
    auto mapComing = std::async(std::launch::async, [&] { return Atlas::paint(*world); });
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
        stage::page(game, p);
        menu.show(p == "races"      ? Menu::Page::Races
                  : p == "garage"   ? Menu::Page::Garage
                  : p == "yard"     ? Menu::Page::Yard
                  : p == "settings" ? Menu::Page::Settings
                  : p == "pause"    ? Menu::Page::Pause
                  : p == "result"   ? Menu::Page::None
                  : p == "tapes"    ? Menu::Page::Tapes
                  : p == "dares"    ? Menu::Page::Dares
                                    : Menu::Page::Main);
    }
    if (o.guide)
        for (const Place& p : game.spots)
            if (!strcmp(p.id, o.guide))
                game.guide.to(game.car.pos, game.car.fwd(), p.door, p.name);
    for (float d = 0; run && d < 1;) {
        d = scene.tiles.load(game.car.pos);
        waitScreen(.4f + .6f * d, "Lighting the streets");
    }
    // Long enough to see the mark, never longer than the work needs otherwise
    while (run && !offline && !o.demo && since() < 2.2f)
        waitScreen(1, "Lighting the streets");
    if (o.scene) {
        menu.show(Menu::Page::None);
        stage::set(game, o.scene);
    }
    std::unique_ptr<Speaker> speaker = offline || (unseen && !silent) ? nullptr : std::make_unique<Speaker>();
    // Only somebody playing gets a radio: tests and pictures never ask anybody for songs
    std::unique_ptr<Radio> radio;
    if (speaker && !o.demo && !o.shot && !unseen) {
        const std::string own = save.substr(0, save.size() - strlen("save.txt")) + "radio";
        SDL_CreateDirectory(own.c_str());
        radio = std::make_unique<Radio>(speaker->cabin, own, Radio::findHelper());
        radio->tune(game.me.station);
    }
    Tuner tuner;
    Moments moments;
    std::unique_ptr<Cabin> spare; // for a picture of the radio, which nobody hears
    if (o.page && (!strcmp(o.page, "radio") || !strcmp(o.page, "air"))) {
        spare = std::make_unique<Cabin>(48000.f);
        radio = std::make_unique<Radio>(*spare, "", "");
        stage::songs(radio->songs);
        radio->station = 1, radio->song = 7, radio->since = 1;
        game.drive();
        menu.show(Menu::Page::None);
        if (!strcmp(o.page, "radio"))
            tuner.open(*radio), tuner.type(o.guide ? o.guide : "", *radio);
    }
    float knob = 99;       // seconds since the volume was touched
    bool ignition = false; // whether you have sat in the car yet
    Atlas atlas(*world, mapComing.get());
    Camera camera;
    Director director;
    Street street;
    FootKeys walk;
    bool mouseHeld = false;
    camera.seat = o.cam;
    camera.cut(Pose(game.car, 0));
    if (o.page && !strcmp(o.page, "map")) {
        menu.show(Menu::Page::None);
        atlas.open(game);
    }
    std::vector<float> frames, handed; // whole frames, and the processor's share of them
    float wanted = o.wanted, t = 0, shown = 0, sinceSave = 0, fade = 1, into = 0;
    unsigned bangs = 0;
    bool duel = false; // racing somebody across town
    Uint64 prev = SDL_GetTicksNS();
    auto keep = [&] {
        if (radio)
            game.me.station = radio->tuned();
        if (!save.empty() && !game.lasting().save(save))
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
        else if (a == Menu::Ask::Drive) { // the eye goes to where it belongs; nothing else changes
            game.drive();
            camera.cut(Pose(game.car, 0));
            into = 1;
        } else if (a == Menu::Ask::Race && menu.chosen) {
            game.enter(*menu.chosen);
            moved();
        } else if (a == Menu::Ask::Again && game.race) {
            const Event& e = game.race->event;
            game.enter(e);
            moved();
        } else if (a == Menu::Ask::First) {
            game.firstNight();
            moved();
            scene.figures.forget();
        } else if (a == Menu::Ask::Home) {
            game.wake(unsigned(std::time(nullptr)));
            moved();
            scene.figures.forget();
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
            if (mouseHeld && e.type == SDL_EVENT_MOUSE_MOTION)
                walk.dx += e.motion.xrel * .0026f, walk.dy += e.motion.yrel * .0022f;
            if (mouseHeld && e.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
                walk.strike |= e.button.button == SDL_BUTTON_LEFT, walk.kick |= e.button.button == SDL_BUTTON_MIDDLE;
            if (e.type == SDL_EVENT_TEXT_INPUT && tuner.showing() && radio)
                tuner.type(e.text.text, *radio);
            if (e.type != SDL_EVENT_KEY_DOWN || (e.key.repeat && !inMenu && !tuner.showing()))
                continue;
            using K = Menu::Key;
            const SDL_Scancode c = e.key.scancode;
            if (c == SDL_SCANCODE_F11) {
                game.me.fullscreen = !(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN);
                SDL_SetWindowFullscreen(win, game.me.fullscreen);
            } else if (tuner.showing()) {
                using T = Tuner::Key;
                const std::pair<SDL_Scancode, T> does[] = {
                    {SDL_SCANCODE_UP, T::Up},         {SDL_SCANCODE_DOWN, T::Down},
                    {SDL_SCANCODE_PAGEUP, T::PageUp}, {SDL_SCANCODE_PAGEDOWN, T::PageDown},
                    {SDL_SCANCODE_LEFT, T::Left},     {SDL_SCANCODE_RIGHT, T::Right},
                    {SDL_SCANCODE_RETURN, T::Enter},  {SDL_SCANCODE_KP_ENTER, T::Enter},
                    {SDL_SCANCODE_BACKSPACE, T::Rub}, {SDL_SCANCODE_ESCAPE, T::Escape}};
                for (auto& [code, what] : does)
                    if (c == code && radio) {
                        tuner.key(what, *radio);
                        if (what != T::Rub && !e.key.repeat)
                            speaker->foley.play(what == T::Enter ? Sfx::Accept : Sfx::Move);
                    }
                if (!tuner.showing())
                    SDL_StopTextInput(win);
            } else if (atlas.showing()) {
                if (c == SDL_SCANCODE_RETURN || c == SDL_SCANCODE_KP_ENTER || c == SDL_SCANCODE_SPACE) {
                    atlas.choose(game);
                    atlas.close();
                } else if (c == SDL_SCANCODE_X || c == SDL_SCANCODE_BACKSPACE) {
                    if (!game.busy())
                        game.guide.clear();
                } else if (c == SDL_SCANCODE_ESCAPE || c == SDL_SCANCODE_M)
                    atlas.close();
                else
                    continue;
                if (speaker)
                    speaker->foley.play(c == SDL_SCANCODE_RETURN ? Sfx::Accept : Sfx::Move);
            } else if (menu.page != Menu::Page::None) {
                if (speaker)
                    speaker->foley.play(c == SDL_SCANCODE_RETURN || c == SDL_SCANCODE_SPACE ? Sfx::Accept : Sfx::Move);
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
            } else if (game.held()) { // somebody is talking
                using T = Talk::Key;
                const bool go = c == SDL_SCANCODE_F || c == SDL_SCANCODE_RETURN || c == SDL_SCANCODE_KP_ENTER ||
                                c == SDL_SCANCODE_SPACE,
                           asked = game.talk.asks(), up = c == SDL_SCANCODE_UP || c == SDL_SCANCODE_W,
                           down = c == SDL_SCANCODE_DOWN || c == SDL_SCANCODE_S;
                if (game.first.watching())
                    game.first.age = go || c == SDL_SCANCODE_ESCAPE ? Night::kArrive : game.first.age;
                else if (go || up || down || c == SDL_SCANCODE_ESCAPE)
                    game.talk.key(go ? T::Go : up ? T::Up : down ? T::Down : T::Leave);
                if (speaker && asked && (go || up || down))
                    speaker->foley.play(go ? Sfx::Accept : Sfx::Move);
            } else if (game.talk.asks() && c >= SDL_SCANCODE_1 && c <= SDL_SCANCODE_3) {
                game.talk.say(int(c - SDL_SCANCODE_1)); // through the window, hands on the wheel
                if (speaker)
                    speaker->foley.play(Sfx::Accept);
            } else if (c == SDL_SCANCODE_ESCAPE)
                menu.show(Menu::Page::Pause);
            else if (c == SDL_SCANCODE_F) {
                const std::string what = game.prompt() ? game.prompt() : "";
                const bool was = game.foot.out(), did = game.use();
                if (speaker && did && was && what != "Get in") // the car's door speaks for itself, when it moves
                    speaker->foley.play(what == "Hand over" ? Sfx::Done : what == "Pick up" ? Sfx::Pickup : Sfx::Move);
            } else if (c == SDL_SCANCODE_RETURN && game.doorstep())
                game.yard = true;
            else if (game.foot.out() && c != SDL_SCANCODE_M) {
                walk.jump |= c == SDL_SCANCODE_SPACE;
                walk.strike |= c == SDL_SCANCODE_J;
                walk.kick |= c == SDL_SCANCODE_L;
                walk.reload |= c == SDL_SCANCODE_R;
                if (c >= SDL_SCANCODE_1 && c <= SDL_SCANCODE_3)
                    walk.arm = int(c - SDL_SCANCODE_1) + 1;
            } else if (radio && c == SDL_SCANCODE_T) {
                tuner.open(*radio);
                SDL_StartTextInput(win);
                speaker->foley.play(Sfx::Accept);
            } else if (radio && c == SDL_SCANCODE_PERIOD)
                radio->skip();
            else if (radio && c == SDL_SCANCODE_COMMA)
                radio->back();
            else if (radio && (c == SDL_SCANCODE_LEFTBRACKET || c == SDL_SCANCODE_RIGHTBRACKET))
                radio->turn(c == SDL_SCANCODE_LEFTBRACKET ? -1 : 1);
            else if (radio && (c == SDL_SCANCODE_MINUS || c == SDL_SCANCODE_EQUALS)) {
                game.me.radio = std::clamp(game.me.radio + (c == SDL_SCANCODE_MINUS ? -1 : 1), 0, 10);
                knob = 0;
            } else if (c == SDL_SCANCODE_R) {
                game.putBack();
                moved();
            } else if (c == SDL_SCANCODE_C)
                camera.seat = (camera.seat + 1) % Camera::Seats;
            else if (c == SDL_SCANCODE_M && game.mode == Game::Mode::Drive) {
                atlas.open(game);
                if (speaker)
                    speaker->foley.play(Sfx::Accept);
            } else if (c == SDL_SCANCODE_RETURN && game.nearby() && game.open(*game.nearby())) {
                game.enter(*game.nearby());
                moved();
            } else if (c == SDL_SCANCODE_RETURN && !game.nearby() && !game.challenger() && game.again()) {
                game.enter(*game.again());
                moved();
            } else if (c == SDL_SCANCODE_RETURN && !game.nearby() && game.challenge() && speaker)
                speaker->foley.play(Sfx::Accept);
        }
        if (std::exchange(game.yard, false))
            menu.show(Menu::Page::Yard);
        const bool* k = SDL_GetKeyboardState(nullptr);
        Keys keys = {k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W],
                     k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S],
                     k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A],
                     k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D],
                     k[SDL_SCANCODE_SPACE],
                     k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT] || k[SDL_SCANCODE_E],
                     k[SDL_SCANCODE_LCTRL] || k[SDL_SCANCODE_RCTRL] || k[SDL_SCANCODE_Q]};
        const bool still =
            (menu.page != Menu::Page::None && game.mode != Game::Mode::Menu) || atlas.showing() || tuner.showing();
        const float real = offline ? 1 / 60.f : std::clamp(float(double(frameStart - prev) * 1e-9), .0005f, .05f),
                    dt = still ? 0 : real * (game.foot.out() ? street.pace() : 1);
        street.slow = std::max(0.f, street.slow - real);
        prev = frameStart;
        t += dt;
        shown += real;
        if (o.demo && game.mode != Game::Mode::Menu)
            keys = game.race && game.race->stage == Race::Stage::Grid ? Keys{} : robot(demoRoute, game.car, dt);
        if (o.scene && !strncmp(o.scene, "turn:", 5)) // turn:<km/h>: one long bend, for looking at the camera
            keys = {.gas = game.car.speed() * 3.6f < float(atoi(o.scene + 5)), .right = t > .5f};
        Atlas::Push push;
        if (atlas.showing())
            push = {float(keys.right) - float(keys.left), float(keys.brake) - float(keys.gas),
                    float(k[SDL_SCANCODE_E]) - float(k[SDL_SCANCODE_Q])};
        if (menu.page != Menu::Page::None || atlas.showing() || tuner.showing())
            keys = {};
        const bool about = menu.page == Menu::Page::None && !atlas.showing() && !tuner.showing(),
                   afoot = game.foot.out() && about;
        if (!offline && mouseHeld != about) { // a mouse looks about, and hits when on foot, when there is one
            mouseHeld = about;
            SDL_SetWindowRelativeMouseMode(win, about);
        }
        V3 glance{}; // at the wheel the same mouse only looks about; so do J and L
        if (!afoot) {
            glance = {walk.dx, walk.dy, 0};
            walk.dx = walk.dy = 0, walk.strike = walk.kick = false;
            if (about && !offline)
                glance.x += (float(k[SDL_SCANCODE_L]) - float(k[SDL_SCANCODE_J])) * 2.4f * dt;
        }
        walk.ahead = walk.back = walk.left = walk.right = walk.run = walk.guard = false;
        walk.turn = walk.tilt = 0;
        if (afoot && !offline) {
            const SDL_MouseButtonFlags m = SDL_GetMouseState(nullptr, nullptr);
            walk.ahead = k[SDL_SCANCODE_W], walk.back = k[SDL_SCANCODE_S];
            walk.left = k[SDL_SCANCODE_A], walk.right = k[SDL_SCANCODE_D];
            walk.run = k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT];
            walk.guard = k[SDL_SCANCODE_K] || (m & SDL_BUTTON_RMASK);
            walk.turn = float(k[SDL_SCANCODE_RIGHT]) - float(k[SDL_SCANCODE_LEFT]);
            walk.tilt = float(k[SDL_SCANCODE_UP]) - float(k[SDL_SCANCODE_DOWN]);
        }
        if (o.scene)
            stage::act(game, o.scene, walk, shown);
        const int foes = game.foot.folk.standing();
        game.run(keys, walk, dt);
        if (foes > 0 && game.foot.folk.standing() == 0 && game.foot.folk.all.size() > 2)
            street.slow = .55f; // the last one falls slowly
        if (std::exchange(game.tapes.fresh, false) | std::exchange(game.dares.fresh, false))
            keep();
        if (const bool racing = game.rivalry.on(); std::exchange(duel, racing) && !racing) {
            if (speaker)
                speaker->foley.play(game.rivalry.news == Rivalry::News::Lost ? Sfx::Failed : Sfx::Done);
            keep();
        }
        if (game.woke) {
            game.woke = false;
            fade = 1;
            scene.figures.forget();
        }
        if (std::exchange(game.nicked, false))
            fade = 1;
        if (o.empty)
            game.traffic.clear();
        if (std::exchange(game.finish.fresh, false)) {
            if (speaker)
                speaker->foley.play(game.finish.won ? Sfx::Done : Sfx::Failed);
            keep();
        }
        sinceSave += real;
        if (sinceSave > 60)
            keep();
        Moment now;
        const float ahead = game.leftover();
        now.time = t;
        if (wanted > 0 && t > 3)
            game.police.crime(game.at(), std::exchange(wanted, 0.f), 260);
        if (o.rain >= 0)
            game.sky.rain = o.rain, game.sky.cloud = std::max(.3f, o.rain),
            game.sky.wet = mix(game.sky.wet, 1.f, o.rain);
        now.sky = &game.sky;
        for (Car* c : game.cars())
            now.cars.push_back(Pose(*c, ahead));
        now.hues.push_back(game.me.mine().hue);
        now.looks.push_back({game.me.mine().model, &game.me.mine().wear});
        now.brakes.push_back(game.brake);
        if (const Race* on = game.race ? game.race.get() : game.past.get())
            for (auto& r : on->rivals) {
                now.hues.push_back(r->hue);
                now.looks.push_back({r->model, nullptr});
                now.brakes.push_back(r->hands.brk);
            }
        if (game.rivalry.them) {
            now.hues.push_back(game.rivalry.them->hue);
            now.looks.push_back({game.rivalry.them->model, nullptr});
            now.brakes.push_back(game.rivalry.them->hands.brk);
        }
        for (auto& p : game.police.cops) {
            now.hues.push_back(kPolice);
            now.brakes.push_back(p->hands.brk);
        }
        now.police = game.police.cops.size();
        now.alight = game.police.state != Police::State::Quiet;
        now.traffic = &game.traffic;
        now.loose = &game.loose;
        const Pose& me = now.cars[0];
        now.rush = 0;
        const float aspect = float(W) / float(H);
        const bool grid = game.race && game.race->stage == Race::Stage::Grid && game.race->countdown > 2.6f,
                   showing = game.mode == Game::Mode::Menu;
        // Behind the menu: whoever you are tonight, going on with it
        auto scenery = [&] {
            const float turn = .75f + .35f * std::sin(t * .11f);
            if (!game.foot.out())
                return Camera::round(*world, me, turn, 6.4f, .55f, 1.5f, aspect);
            Pose who;
            who.p = game.foot.folk.me().pos + V3{0, .85f, 0}, who.f = game.foot.folk.me().forward();
            return Camera::round(*world, who, turn * .8f, 3.3f, .45f, .75f, aspect);
        };
        if (menu.page == Menu::Page::Yard) // walk round it: what happened to it is on every side
            now.view = world->bay.in(me.p) ? Camera::indoors(*world, me, shown, aspect)
                                           : Camera::round(*world, me, 1 + t * .16f, 8.4f, .75f, 1.1f, aspect);
        else if (showing)
            now.view = scenery();
        else if (grid)
            now.view = Camera::round(*world, me, 2.5f + (3.6f - game.race->countdown) * .5f, 5.6f, 1.1f, 0, aspect);
        else {
            camera.behind = o.behind || k[SDL_SCANCODE_B];
            camera.look(glance.x, glance.y, game.car.speed(), dt);
            now.view = camera.chase(*world, me, dt, t, aspect);
            now.rush = Camera::rush(game.car.speed()) * (game.foot.out() ? 0 : 1);
        }
        if (game.foot.out() && !showing && menu.page != Menu::Page::Yard) {
            const View over = camera.walk(game, real, t, aspect, street.shake, street.kick);
            now.view = game.foot.swing < 1 ? Camera::between(now.view, over, game.foot.swing, aspect) : over;
        }
        if (into > 0 && !showing && !grid && !game.race) {
            into = std::max(0.f, into - real / 1.1f);
            now.view = Camera::between(now.view, scenery(), into, aspect);
        }
        now.view = director.frame(game, now.view, real, aspect);
        if (o.patrol && now.police)
            now.view = Camera::round(*world, now.cars.back(), .9f + t * .3f, 5.2f, 1.3f, 0, aspect);
        if (o.scene)
            stage::frame(game, o.scene, now.view, aspect);
        street.show(game, now, dt);
        now.hideOwnCar = camera.seat == Camera::Bonnet && !showing && !grid && !game.foot.out();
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
        if (game.guide.on() && game.mode == Game::Mode::Drive) // a string of small lights along the way ahead
            for (int i = 6; i < 90; i += 7) {
                const RoadPoint& p = game.guide.route.at(game.guide.at + i);
                const float near = smooth(6, 14, float(i)) * smooth(90, 40, float(i));
                if (game.guide.at + i < int(game.guide.route.p.size()))
                    now.beacons.push_back({p.p + V3{0, .35f, 0}, V3{.95f, .40f, .12f} * (.55f * near), .55f});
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
        knob += real;
        if (radio) {
            radio->tape = game.tapes.near && game.mode == Game::Mode::Drive ? game.tapes.signal : 0;
            ignition |= !game.foot.out() && game.mode != Game::Mode::Menu; // it comes on with the car, the first time
            if (ignition && !spare)
                radio->step(real);
            if (const Moments::Beat b = moments.step(Moments::of(game), real); b.in > 0 && game.me.radio)
                radio->hit(b.in, b.gently);
            OnAir& air = hud->onAir;
            const bool lit = radio->song >= 0;
            const Song* s = lit ? &radio->songs.all[size_t(radio->song)] : nullptr;
            air.station = radio->on() ? radio->songs.stations[size_t(radio->station)].name : "Radio off";
            air.title = s ? s->title : "", air.artist = s ? s->artist : "";
            air.note = !radio->on()              ? ""
                       : !radio->trouble.empty() ? radio->trouble
                       : radio->awaited() >= 0   ? "Fetching " + radio->songs.all[size_t(radio->awaited())].title
                                                 : "Finding the station...";
            air.level = spare ? .2f : speaker->cabin.level.load();
            air.volume = knob < 1.6f ? game.me.radio : -1;
            air.age = std::min({lit ? radio->since : radio->touched, radio->touched, knob + OnAir::kShown - 2.2f}) +
                      (game.foot.out() ? 99.f : 0.f); // it is a thing in the car
        }
        const bool rolls = std::exchange(game.sky.thunder, false);
        if (speaker) {
            speaker->loud = float(game.me.volume) / 10;
            if (rolls)
                speaker->foley.play(Sfx::Thunder,
                                    (.35f + .65f * std::exp(-game.sky.bolt.far / 900)) * game.sky.bolt.size);
            listen(speaker->hear, game, now.hideOwnCar,
                   still ? 0 : float(game.me.volume) / 10 * (game.mode == Game::Mode::Menu ? .5f : 1));
            listen(speaker->woods, game, now.view.eye, now.view.right, now.hideOwnCar);
            listen(speaker->streets, game, now.view.eye, now.view.right, now.hideOwnCar);
            // The radio goes on while the game waits, only further back; the page of the radio is there to be listened
            // to
            const float set = turned(float(game.me.radio) / 10);
            listen(speaker->cabin, game, now.view.eye, now.view.right,
                   set * float(game.me.volume) / 10 *
                       (tuner.showing()                 ? 1.f
                        : still                         ? .5f
                        : game.mode == Game::Mode::Menu ? 0.f
                                                        : 1.f));
            speaker->hear.music =
                radio && radio->on() && radio->trouble.empty() && game.me.radio && game.mode != Game::Mode::Menu
                    ? smooth(16, 6, speaker->cabin.far)
                    : 0.f;
            if (game.mode == Game::Mode::Menu)
                speaker->cabin.play = false;
            if (still || game.mode == Game::Mode::Menu)
                speaker->woods.deep = 0, speaker->streets.busy = 0;
            const unsigned b = speaker->hear.bangs.load(std::memory_order_relaxed);
            if (b != bangs)
                scene.effects.bang();
            bangs = b;
        }
        street.tell(game, scene, speaker.get(), now.view.eye, now.view.right, dt);
        if (game.foot.taken) {
            game.foot.taken = false;
            if (speaker)
                speaker->foley.play(Sfx::Cash);
        }
        scene.effects.update(*world, now.cars, scene.tiles.fires, dt, t);
        scene.tiles.update(now.middle, game.foot.out() ? game.foot.folk.me().vel : game.car.vel);
        if (atlas.covers())
            glViewport(0, 0, W, H);
        else
            scene.draw(now, W, H);
        hud->begin(dt);
        atlas.draw(*hud, game, push, real);
        if (!showing && about) {
            if (!game.held())
                hud->driving(game, game.foot.out() ? game.foot.facing() : camera.aim, now.middle,
                             game.foot.out() ? game.foot.folk.me().forward() : me.f);
            if (game.foot.out() && !game.held())
                hud->afoot(game, now.view, t);
            if (game.mode == Game::Mode::Drive && !game.held())
                hud->working(game, t), hud->pointed(game, now.view);
            hud->curtains(game, director.bars(), real);
            if (game.first.watching())
                hud->arriving(game);
            hud->talking(game);
        }
        fade = std::max(0.f, fade - real * 2.2f);
        if (fade > 0)
            hud->t.rect(0, 0, float(W), float(H), ink::Night.fade(smooth(0, 1, fade)));
        menu.draw(*hud, game, real);
        if (radio)
            tuner.draw(*hud, *radio, real);
        hud->end();
        if (o.shot && shown >= o.shotAt) {
            run = false;
            if (!photograph(o.shot, W, H))
                fprintf(stderr, "could not write %s\n", o.shot);
            printf("%d triangles, %.0f km/h in %s, %d squares waiting, gl error %u\n", scene.triangles,
                   double(game.car.speed() * 3.6f), world->placeName(me.p.x, me.p.z), scene.tiles.waiting,
                   glGetError());
        }
        if (o.bench > 0) {
            handed.push_back(float(double(SDL_GetTicksNS() - frameStart) * 1e-6));
            if (o.paced) { // like a screen: the card may still be on this frame while the next begins, but only this
                           // one
                static GLsync before = nullptr;
                if (before) {
                    glClientWaitSync(before, GL_SYNC_FLUSH_COMMANDS_BIT, 1000000000);
                    glDeleteSync(before);
                }
                before = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
                glFlush();
            } else
                glFinish();
            frames.push_back(float(double(SDL_GetTicksNS() - frameStart) * 1e-6));
            if (getenv("SLOW") && frames.back() > 18)
                printf("  %.2fs %.1f ms, %d triangles, %d pieces hidden\n", double(t), double(frames.back()),
                       scene.triangles, scene.tiles.hidden);
            if (o.paced) { // the next turn of a screen that shows sixty a second
                constexpr Uint64 turn = 1000000000 / 60;
                static const Uint64 zero = SDL_GetTicksNS();
                SDL_DelayPrecise(turn - (SDL_GetTicksNS() - zero) % turn);
            }
            if (shown >= o.bench)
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
        printf("%.1f%% of the frames came late\n",
               100. * double(std::count_if(frames.begin(), frames.end(), [](float f) { return f > 1000 / 60.f; })) /
                   double(frames.size()));
        printf("processor %.1f ms of each frame, slowest 1%% %.1f ms\n", double(handed[handed.size() / 2]),
               double(handed[handed.size() * 99 / 100]));
        printf("%zu frames at %dx%d: middle %.1f ms, slowest 1%% %.1f ms, worst %.1f ms, mean %.1f ms (budget 16.7)\n",
               frames.size(), W, H, double(frames[frames.size() / 2]), double(frames[frames.size() * 99 / 100]),
               double(frames.back()), double(sum / float(frames.size())));
    }
    keep();
    radio.reset(); // before the loudspeaker it plays through
    speaker.reset();
    SDL_Quit();
    return 0;
}
