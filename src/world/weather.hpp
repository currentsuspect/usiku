#pragma once
#include "core/vec.hpp"
/// The time of day and what falls out of the sky. No graphics in here: the car feels it, the sound hears it, the
/// picture shows it.
class Weather {
public:
    static constexpr float kRound = 2880; // seconds for a whole day and night: 26 minutes of night, 10 of full day
    float time = 0;                       // seconds since the first evening began
    float rain = 0;                       // 0 none .. 1 it pours, where the player is
    float wet = .55f;                     // what the ground remembers of it
    float cloud = .3f, wind = .3f;
    struct Bolt { // the latest lightning: seconds ago, how strong, and how far off in metres
        float age = 99, size = 0, far = 4000;
    } bolt;
    float held = -1;      // rain that was asked for and stays, or -1 for whatever the sky has in mind
    bool thunder = false; // the sound of it arrives now; whoever plays it clears it
    /// `desert`: 0 .. 1, how much of one the player is in.
    void step(float desert, float dt);
    /// Moves the clock on to an hour, for tests, pictures and sleeping.
    void until(float hour);
    /// Hours on a clock, 0 .. 24.
    float hour() const;
    /// Towards the sun, wherever it is.
    V3 sun() const;
    float day() const { return smooth(.03f, .34f, sun().y); }     // 0 until sunrise, 1 in full light
    float night() const { return smooth(-.04f, -.42f, sun().y); } // 0 around sunset and sunrise, 1 in the dark
    /// How well tyres hold on a wet road, as a share of the dry one.
    float grip() const { return 1 - .13f * smooth(.45f, 1, wet); }
    /// What the sky has in mind at a moment, before the land has a say.
    static float front(float time);

private:
    float next = 40;
    int bolts = 0;
};
