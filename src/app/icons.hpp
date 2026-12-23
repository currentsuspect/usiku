#pragma once
#include "app/hud.hpp"
/// Signs drawn for this game out of the same leaning shapes as everything else. One size, one weight, every screen.
enum class Icon : uint8_t {
    Race,
    Duel,
    Slide,
    Clock,
    Garage,
    Spot,
    Fuel,
    Job,
    Find,
    Goal,
    Left,
    Right,
    Ahead,
    Back,
    Lock,
    Heart,
    Fist,
    Gun,
    Star,
    Coin,
    Tape
};
void icon(Hud& h, Icon i, float x, float y, float size, const Ink& ink); // x, y: its middle; size: its height
Icon iconOf(Kind k);
