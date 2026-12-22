#pragma once
#include "aestra_sound/blocks.hpp"
#include <array>
#include <atomic>
struct Car;
/// What the car is doing, as the sound needs it. Written by the game, read by the audio thread, one number at a time.
struct Hear {
    std::atomic<float> rpm{900}, load{0}, throttle{0}, boost{0}, cut{0}, speed{0}, slideF{0}, slideR{0}, side{0}, rough{0}, shift{0}, inside{0}, volume{1};
    void from(const Car& c, float throttleFoot);
};
/// A straight six you can hear thinking: every cylinder fires on its own, down a pipe that rings, into a muffler.
/// Then the turbo, the intake, the gears, four tyres, the road and the air. No recordings.
class CarSound {
public:
    explicit CarSound(float rate);
    void render(const Hear& h, float* stereo, int frames);
private:
    float R; asnd::Noise n1{1}, n2{2}, n3{3}, n4{4};
    struct Fire { float age = 9, size = 0, tau = 0.001f, dirt = 0; }; std::array<Fire, 6> cyl; float cycle = 0; int last = -1;
    std::array<asnd::Delay, 2> header, echo; asnd::Delay pipe; std::array<asnd::Svf, 2> headLp; asnd::Svf pipeLp, muffle, sing, body, boom, intake, tick, blow, roadLp, wind, grav, rumble; std::array<asnd::Svf, 4> squeal;
    asnd::Smooth rpm, load, thr, boost, speed, sf, sr, side, rough, cut, inside, vol; asnd::DcBlock dc; asnd::Sine turbo, turbo2, whine;
    std::array<float, 2> chirp{}; float blowAge = 9, blowSize = 0, wasThr = 0, popAge = 9, popSize = 0, shiftAge = 9, wasShift = 0, wobble = 0, flutter = 0;
};
