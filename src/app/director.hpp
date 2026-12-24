#pragma once
#include "game/game.hpp"
#include "render/view.hpp"
/// Where the eye goes when it is not behind you: into a conversation, or over the town before there is anything to do.
/// It cuts between pictures, and each picture moves a little, as if somebody were holding it.
class Director {
public:
    /// `play`: what would be seen otherwise. The eye leaves it and comes back to it without a jump.
    View frame(const Game& g, const View& play, float real, float aspect);
    float bars() const { return in; } // how far the picture has been narrowed, 0..1

private:
    float in = 0, time = 0, back = 99, enter = 99;
    float side = 1; // both faces are seen from this side of them, all the way through
    int cut = -1;
    float held = 0; // seconds in this picture
    View last, from;
    bool was = false;
    View talk(const Game& g, float aspect);
    View arrive(const Game& g, float aspect) const;
    View alone(const Game& g, float aspect) const; // you, and the car
    static int part(const Night& n);
    View look(const Game& g, V3 eye, V3 at, float degrees, float aspect) const;
};
