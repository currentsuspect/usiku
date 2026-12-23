#include "world/weather.hpp"

#include "world/world.hpp"
float Weather::hour() const {
    // Real seconds against hours on the clock. The night is what this game is about, so it lasts.
    constexpr float at[][2] = {{0, 18.6f}, {1560, 29}, {1860, 31}, {2460, 40.5f}, {kRound, 42.6f}};
    const float t = std::fmod(time, kRound);
    for (int i = 1; i < 5; ++i)
        if (t <= at[i][0]) {
            const float h = mix(at[i - 1][1], at[i][1], (t - at[i - 1][0]) / (at[i][0] - at[i - 1][0]));
            return h >= 24 ? h - 24 : h;
        }
    return 18.6f;
}
void Weather::until(float want) {
    for (int i = 0; i < int(kRound) && std::fabs(std::remainder(hour() - want, 24.f)) > .02f; ++i)
        time += 1;
}
V3 Weather::sun() const {
    // Up in the east, over the north at noon, down behind the hills in the west: this is just south of the equator
    const float a = (hour() - 6.4f) / 12.2f * 3.14159265f,
                up = std::sin(a) * .62f + .015f; // never overhead: long light suits this land
    const float side = std::cos(a);
    const V3 flat = norm(V3{side > 0 ? side * .95f : side * .62f, 0, -(.35f + .60f * (1 - std::max(0.f, side)))});
    return flat * std::sqrt(std::max(0.f, 1 - up * up)) + V3{0, up, 0};
}
float Weather::front(float time) {
    const float x = time / 210, f = x - std::floor(x);
    const int i = int(std::floor(x));
    return smooth(.54f, .80f, mix(hash2(i, 48), hash2(i + 1, 48), f * f * (3 - 2 * f)));
}
void Weather::step(float desert, float dt) {
    time += dt;
    const float want = held >= 0 ? held : front(time) * (1 - smooth(.15f, .6f, desert)),
                soon = held >= 0 ? held : front(time + 50);
    rain += (want - rain) * (1 - std::exp(-dt / 7));
    cloud += (std::max(.25f, std::max(want, soon)) - cloud) * (1 - std::exp(-dt / 12));
    wind += (.25f + .6f * rain + .15f * std::sin(time * .13f) - wind) * (1 - std::exp(-dt / 5));
    // It wets quickly and dries slowly, slower still without the sun. A town by night never dries out quite.
    const float least = mix(.42f, .05f, std::max(day(), desert));
    if (rain > .08f)
        wet += (1 - wet) * (1 - std::exp(-dt * rain / 22));
    else
        wet += (least - wet) * (1 - std::exp(-dt / mix(260, 70, day())));
    const float before = bolt.age;
    bolt.age += dt;
    if (const float heard = bolt.far / 340; before < heard && bolt.age >= heard && bolt.far < 3200)
        thunder = true;
    next -= dt * (.35f + 2.2f * rain);
    if (next < 0 && bolt.age > 10) { // let the last one finish rolling
        const float h = hash2(++bolts, 61);
        bolt.age = 0;
        bolt.size = .4f + .6f * hash2(bolts, 62);
        bolt.far = mix(6000.f, 350.f, rain * (.4f + .6f * h));
        next = 14 + 30 * hash2(bolts, 63);
    }
}
