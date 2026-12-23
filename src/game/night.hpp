#pragma once
#include "game/talk.hpp"
struct Job;
/// She poured a cup when you left, if you said you would be back before it was cold.
enum class Tea : uint8_t { None, Hot, Cold };
/// How it went with whoever pulled up beside you on the way back.
enum class Met : uint8_t { Nobody, Talking, Racing, Won, Lost, Refused, Ignored };
/// The first night, told in order: src/game/night.cpp. Whoever steps the game calls this; it only says what comes next.
struct Night {
    enum class Beat : uint8_t { None, Arrive, Keys, Errand, Brought, Crackle, Deck, Tape } beat = Beat::None;
    float age = 0;             // seconds into this part of it
    float tea = 0, waited = 0; // how long a cup stays hot, 0 when nobody promised anything, and how long it has been
    Tea cup() const { return tea <= 0 ? Tea::None : waited < tea ? Tea::Hot : Tea::Cold; }
    Met met = Met::Nobody;
    float road = 0, side = 0; // seconds on the way back, and seconds with her beside you
    bool on() const { return beat != Beat::None; }
    /// Nothing to do yet but look: the town, the car, two people by a door.
    bool watching() const { return beat == Beat::Arrive; }
    static constexpr float kArrive = 13.5f;
    /// Seconds of the tape still to come. Whoever plays it keeps this true; with nobody playing it runs down by itself.
    float left = 0;
    static constexpr float kTape = 182;
};
Chat keys();                                  // Mama Wanjiru has something for you
Chat pulled();                                // Wanjiku, through the window of her car
Chat after(bool won);                         // and at the other end of the race
Chat brought(Tea tea, Met met = Met::Nobody); // and what she says when you are back
struct Career;
Chat visit(const Career& me, bool work); // Mama Wanjiru, on any other night: src/game/home.cpp
const Job* usual(const Career& me);      // something she has asked for before, and can use once more
Chat asking(const Job&);                 // anybody with work, in their own words
