#pragma once
#include "game/talk.hpp"
struct Job;
/// She poured a cup when you left, if you said you would be back before it was cold.
enum class Tea : uint8_t { None, Hot, Cold };
/// How it went with whoever pulled up beside you on the way back.
enum class Met : uint8_t { Nobody, Talking, Racing, Won, Lost, Refused, Ignored };
/// The first night, told in order: src/game/night.cpp. Whoever steps the game calls this; it only says what comes next.
struct Night {
    enum class Beat : uint8_t {
        None,
        Arrive,
        Keys,
        Errand,
        Brought,
        Crackle,
        Deck,
        Tape,
        Home,
        Still,
        Page
    } beat = Beat::None;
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
    // Back in the garage with the engine off. From kStir on it is a scene: nobody walks out of it or cuts it short
    static constexpr float kStir = 3, kDark = 1.8f, kLasts = 13.5f, kAfter = 2.6f;
    float ended = 0; // how old this part of it was when that was over, 0 while it is not
    bool seized() const { return beat == Beat::Still && age >= kStir; }
    bool late() const { return beat == Beat::Home || beat == Beat::Still || beat == Beat::Page; }
    bool stirs() const { return beat == Beat::Still && age >= kStir + kDark && ended <= 0; }
    /// F, Enter, Space or Escape while there is only something to look at. False when there is nothing of the kind.
    bool pass(bool on) {
        if (on && watching())
            age = kArrive;
        else if (on && beat == Beat::Page && age > .8f)
            read = true;
        return watching() || seized() || beat == Beat::Page;
    }
    bool read = false;
};
Chat keys();                                  // Mama Wanjiru has something for you
Chat pulled();                                // Wanjiku, through the window of her car
Chat after(bool won);                         // and at the other end of the race
Chat brought(Tea tea, Met met = Met::Nobody); // and what she says when you are back
struct Career;
std::vector<std::string> page(const Career& me); // what you wrote down before you slept
Chat visit(const Career& me, bool work);         // Mama Wanjiru, on any other night: src/game/home.cpp
const Job* usual(const Career& me);              // something she has asked for before, and can use once more
Chat asking(const Job&);                         // anybody with work, in their own words
