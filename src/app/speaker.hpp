#pragma once
#include "audio/cabin.hpp"
#include "audio/foley.hpp"
#include "audio/impact.hpp"
#include "audio/land.hpp"
#include "audio/sound.hpp"
#include "audio/town.hpp"
#include "audio/wild.hpp"
#include "game/game.hpp"

#include <SDL3/SDL.h>
/// The loudspeaker side: SDL asks for sound on its own thread, and the car answers from the last numbers it was given.
class Speaker {
public:
    Speaker() : foley(48000), impacts(48000), car(48000), wild(48000), town(48000), land(48000), cabin(48000) {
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
    Woods woods;
    Streets streets;
    Country country;
    Foley foley;
    Impacts impacts;
    std::atomic<float> loud{1}; // for the short sounds, which the menu makes too

private:
    static void SDLCALL feed(void* self, SDL_AudioStream* s, int need, int) {
        Speaker& me = *static_cast<Speaker*>(self);
        float block[2048];
        while (need > 0) {
            const int f = std::min(1024, need / 8 + (need % 8 ? 1 : 0));
            me.car.render(me.hear, block, f);
            const float loud = me.loud.load(std::memory_order_relaxed);
            me.wild.render(me.woods, block, f, loud);
            me.town.render(me.streets, block, f, loud);
            me.land.render(me.country, block, f, loud);
            me.foley.render(block, f, loud);
            me.impacts.render(block, f, loud);
            me.cabin.render(block, f);
            me.limiter.render(block, f);
            SDL_PutAudioStreamData(s, block, f * 8);
            need -= f * 8;
        }
    }
    CarSound car;
    Wild wild;
    Town town;
    Land land;
    Limiter limiter;

public:
    Cabin cabin; // the radio puts its music here

private:
    SDL_AudioStream* out = nullptr;
};
/// What the trees would notice about whoever is among them.
inline void listen(Woods& w, const Game& g, V3 ear, V3 right, bool inside) {
    float deep = 0;
    for (V3 o : {V3{}, V3{45, 0, 0}, V3{-45, 0, 0}, V3{0, 0, 45}, V3{0, 0, -45}}) // it is heard before you are in it
        deep += .2f * g.world.forest(ear.x + o.x, ear.z + o.z);
    w.deep = deep * (inside ? .45f : 1.f);
    w.dark = g.sky.night(), w.rain = g.sky.rain * (g.world.bay.in(ear) ? .45f : 1.f), w.wind = g.sky.wind;
    w.x = ear.x, w.z = ear.z, w.rightX = right.x, w.rightZ = right.z;
    const float car = std::max(clamp01(g.car.speed() / 14), clamp01((g.car.rpm - 2600) / 2500)) *
                      clamp01(1.4f - len(g.car.pos - ear) / 60);
    w.noise = g.foot.out() ? std::max(car * (g.car.speed() > 1 ? 1.f : 0.f), g.foot.folk.awake() ? 1.f : 0.f) : car;
}
/// And the car's radio: all round you in the seat, a thud in the panels from beside it.
inline void listen(Cabin& c, const Game& g, V3 ear, V3 right, float volume) {
    const V3 d = g.car.pos - ear;
    const float l = std::max(.5f, len(d)), out = g.foot.out() ? g.foot.swing : 0;
    c.volume = volume;
    c.inside = std::max(1 - out * (1 - .7f * g.foot.leaf),
                        g.first.stirs() ? .9f : 0.f); // the eye is at its window
    c.far = g.foot.out() ? l : 0;
    c.pan = out * std::clamp(dot(d, right) / l, -1.f, 1.f);
    c.worn = smooth(.40f, .85f, g.me.mine().wear.all());
    c.play = !(g.foot.out() && l > 60); // nobody there to hear it: the song waits
}
/// And what a town would sound like from there.
inline void listen(Streets& w, const Game& g, V3 ear, V3 right, bool inside) {
    const Spot s = g.world.nearest(ear.x, ear.z, 60);
    float town = 0;
    if (s.road >= 0) {
        const Road& r = g.world.roads[size_t(s.road)];
        town = std::max(r.town[size_t(s.i)], r.isStreet() ? .6f : 0.f) * smooth(60, 15, std::fabs(s.lateral));
    }
    w.busy = town * (inside ? .5f : 1.f) * (g.first.seized() ? .3f : 1.f);
    w.dark = g.sky.night(), w.rain = g.sky.rain * (g.world.bay.in(ear) ? .45f : 1.f);
    w.x = ear.x, w.z = ear.z, w.rightX = right.x, w.rightZ = right.z;
}
/// And what is out there where the town stops.
inline void listen(Country& c, const Game& g, V3 ear, V3 right, bool inside) {
    const World& w = g.world;
    const V3 land = w.biome(ear.x, ear.z);
    const float shut = inside ? .45f : 1.f, hour = g.sky.hour(), wood = w.forest(ear.x, ear.z);
    const float gap = w.shoreGap(ear.x, ear.z);
    c.water = smooth(60, 5, gap) * shut;
    if (gap < 60) {
        const V3 to = w.toShore(ear.x, ear.z);
        c.waterX = ear.x + to.x * gap, c.waterZ = ear.z + to.z * gap;
    }
    c.bare = land.y * shut;
    c.grass = (1 - land.x) * (1 - land.y) * (1 - wood) * shut;
    const Spot s = w.nearest(ear.x, ear.z, 60);
    const float town = s.road < 0 ? 0 : w.roads[size_t(s.road)].town[size_t(s.i)];
    c.homes = std::max(town, .35f * (1 - wood)) * (1 - land.y) * (1 - .75f * land.x) * shut;
    c.dawn = smooth(4.8f, 5.8f, hour) * smooth(8, 6.8f, hour);
    c.day = g.sky.day(), c.rain = g.sky.rain, c.wind = g.sky.wind;
    c.x = ear.x, c.z = ear.z, c.rightX = right.x, c.rightZ = right.z;
}
/// What the microphone in the car would notice about the world around it.
inline void listen(Hear& h, const Game& g, bool inside, float volume) {
    const Car& car = g.car;
    h.from(car, g.gas);
    const Owned& mine = g.me.mine();
    h.motor = mine.model == Model::Kifaru ? Motor::Six : Motor::Three;
    h.turbo = mine.model == Model::Kifaru ? 1.f : float(mine.parts[size_t(Part::Turbo)]) / float(kTop);
    h.wet = g.sky.wet;
    h.inside = inside ? 1.f : 0.f;
    h.volume = volume;
    h.running = g.foot.out() ? 0.f : 1.f;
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
    h.wood = g.world.forest(car.pos.x, car.pos.z);
    h.bare = g.world.biome(car.pos.x, car.pos.z).y;
    h.rain = g.sky.rain * (g.world.bay.in(car.pos) ? .45f : 1.f);
    h.dark = g.sky.night();
    h.wallL = left;
    h.wallR = right;
    h.scrape = car.scrape * clamp01(car.speed() / 12);
    float cry = 0, pan = 0, rush = 0;
    if (g.police.state != Police::State::Quiet)
        for (auto& c : g.police.cops) {
            if (c->wreck)
                continue;
            const V3 d = c->car.pos - g.at(), r = g.foot.out() ? V3{-g.facing().z, 0, g.facing().x} : car.right();
            const float l = std::max(1.f, len(d)), much = 1 / (1 + l * l / 1600);
            if (much > cry) {
                cry = much;
                pan = std::clamp(dot(d, r) / l, -1.f, 1.f);
                rush = -dot(c->car.vel - (g.foot.out() ? V3{} : car.vel), d) / l;
            }
        }
    h.siren = cry;
    h.sirenPan = pan;
    h.sirenRush = rush;
    const Mover* near = nullptr;
    float closest = 1e9f;
    for (const Mover& m : g.traffic.all) {
        const float d = len(m.pos - car.pos) - (m.horn > 0 ? 25 : 0);
        if (d < closest) {
            closest = d;
            near = &m;
        }
    }
    for (const Mover& m : g.loose.parked)
        if (const float d = len(m.pos - car.pos) - 25; m.horn > 0 && d < closest) { // a car alarm
            closest = d;
            near = &m;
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
