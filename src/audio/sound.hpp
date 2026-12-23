#pragma once
#include "aestra_sound/blocks.hpp"

#include <array>
#include <atomic>
struct Car;
/// What the car is doing, as the sound needs it. Written by the game, read by the audio thread, one number at a time.
struct Hear {
    std::atomic<float> rpm{900}, load{0}, throttle{0}, boost{0}, cut{0}, speed{0}, slideF{0}, slideR{0}, side{0},
        rough{0}, shift{0}, inside{0}, volume{1}, wallL{0}, wallR{0}, village{0}, scrape{0}, nearGap{99}, running{1},
        nearPan{0}, nearRush{0}, nearKind{0}, horn{0}, rain{0}, wood{0}, dark{1}, siren{0}, sirenPan{0}, sirenRush{0},
        music{0};                   // 1 while the car's own radio is what you hear: the shops' radios keep out of it
    std::atomic<unsigned> bangs{0}; // counts the loud exhaust cracks, so the picture can show a flame for each
    void from(const Car& c, float throttleFoot);
};
/// A straight six you can hear thinking: every cylinder fires on its own, down a pipe that rings, into a muffler.
/// Then the turbo, the intake, the gears, four tyres, the road and the air. No recordings.
class CarSound {
public:
    explicit CarSound(float rate);
    void render(Hear& h, float* stereo, int frames);

private:
    float R;
    asnd::Noise n1{1}, n2{2}, n3{3}, n4{4};
    struct Fire {
        float age = 9, size = 0, tau = 0.001f, dirt = 0;
    };
    std::array<Fire, 6> cyl;
    float cycle = 0;
    int last = -1;
    std::array<asnd::Delay, 2> header;
    asnd::Delay pipe;
    std::array<asnd::Svf, 2> headLp;
    asnd::Svf pipeLp, muffle, sing, body, boom, intake, tick, blow, grav, rumble;
    std::array<asnd::Svf, 4> squeal;
    asnd::Smooth on; // the engine is off while its driver walks about
    asnd::Smooth rpm, load, thr, boost, speed, sf, sr, side, rough, cut, inside, vol;
    asnd::DcBlock dc;
    asnd::Sine turbo, turbo2, whine;
    std::array<float, 2> chirp{};
    float blowAge = 9, blowSize = 0, wasThr = 0, shiftAge = 9, wasShift = 0, wobble = 0, used = 0;
    // Crackle: unburnt fuel going off in the hot pipe. Several can ring at once, and they come in runs, not evenly.
    struct Bang {
        float age = 9, size = 0, push = 0.003f, snap = 0, pan = 0; // push: how long the push lasts, seconds
    };
    std::array<Bang, 5> bang;
    size_t nextBang = 0;
    float heat = 0, fuel = 0, gap = 0;
    asnd::Svf bangBody, bangSnap;
    asnd::Space hills;
    void crack(Hear& h, float size);
    // The night around the road
    struct Cricket {
        float wait = 0, t = 9, hz = 4300, pan = 0, size = 0;
        int left = 0;
    };
    std::array<Cricket, 5> cr;
    std::array<asnd::Sine, 5> crV;
    asnd::Sine bird;
    float birdT = 9, birdWait = 6, birdPan = 0, birdHz = 900, gust = 0.3f, gustTo = 0.3f, gustWait = 0;
    asnd::Smooth pour, dark, wood, own;
    asnd::Svf pat, patLow;
    float drop = 0, dropLow = 0;
    std::array<asnd::Svf, 2> hiss, wash, leaf, low, cicada, airLr, roadLr;
    std::array<asnd::Delay, 2> wall;
    asnd::Smooth wl, wr, vil, scr, calm;
    asnd::Svf metal, metal2;
    asnd::Noise n5{5}, n6{6};
    float slow = 0;
    asnd::Smooth oth, othPan, othRush, hornS;
    asnd::Svf dies, rush[2], radio, horns, wail, wailTop;
    asnd::Smooth sir, sirPan, sirRush;
    float sirT = 0, sirP = 0, sirP2 = 0;
    asnd::Sine h1v, h2v;
    float othP = 0, song = 0;
    int note = -1;
    float pl[3] = {}, plHz[3] = {}, plP[3] = {}, kick = 9, sizz = 0;
};
