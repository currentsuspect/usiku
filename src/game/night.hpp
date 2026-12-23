#pragma once
#include "game/talk.hpp"
struct Job;
/// The first night, told in order: src/game/night.cpp. Whoever steps the game calls this; it only says what comes next.
struct Night {
    enum class Beat : uint8_t { None, Arrive, Keys, Errand } beat = Beat::None;
    float age = 0; // seconds into this part of it
    bool on() const { return beat != Beat::None; }
    /// Nothing to do yet but look: the town, the car, two people by a door.
    bool watching() const { return beat == Beat::Arrive; }
    static constexpr float kArrive = 13.5f;
};
Chat keys();             // Mama Wanjiru has something for you
Chat asking(const Job&); // anybody with work, in their own words
