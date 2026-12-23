#pragma once
#include "game/talk.hpp"
struct Job;
/// She poured a cup when you left, if you said you would be back before it was cold.
enum class Tea : uint8_t { None, Hot, Cold };
/// The first night, told in order: src/game/night.cpp. Whoever steps the game calls this; it only says what comes next.
struct Night {
    enum class Beat : uint8_t { None, Arrive, Keys, Errand, Brought } beat = Beat::None;
    float age = 0;             // seconds into this part of it
    float tea = 0, waited = 0; // how long a cup stays hot, 0 when nobody promised anything, and how long it has been
    Tea cup() const { return tea <= 0 ? Tea::None : waited < tea ? Tea::Hot : Tea::Cold; }
    bool on() const { return beat != Beat::None; }
    /// Nothing to do yet but look: the town, the car, two people by a door.
    bool watching() const { return beat == Beat::Arrive; }
    static constexpr float kArrive = 13.5f;
};
Chat keys();             // Mama Wanjiru has something for you
Chat brought(Tea tea);   // and what she says when you are back
Chat asking(const Job&); // anybody with work, in their own words
