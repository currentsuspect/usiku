#pragma once
#include "app/radio.hpp"
#include "app/speaker.hpp"
#include "game/game.hpp"
/// The cassette player under the radio: the tapes you have found, and the first of them on the first night.
class TapeDeck {
public:
    /// Puts in the one in your pocket. False when there is none.
    bool press(Game& g, Radio* radio, Speaker* speaker) {
        if (!g.load())
            return false;
        if (speaker)
            speaker->foley.play(Sfx::Cassette);
        if (radio)
            if (const int s = shelf(g.tapes.all[0], *radio); s >= 0)
                radio->lone(s, 1.2f), playing = true;
        return true;
    }
    void step(Game& g, Radio& radio) {
        if (!radio.asking()) // the stations you know come first on the dial
            for (const Tape& t : g.tapes.all)
                if (const auto k = g.me.tapes.find(t.id); k != g.me.tapes.end() && k->second == 2)
                    shelf(t, radio);
        if (late(g, radio) || !playing)
            return;
        const bool drive = g.first.beat == Night::Beat::Tape;
        if (drive && radio.alone()) {
            const int ms = radio.song < 0 ? 0 : radio.songs.all[size_t(radio.song)].ms;
            g.first.left = ms ? float(ms) / 1000 - radio.at() + kQuiet : Night::kTape;
        } else if (drive)
            g.first.left = std::min(g.first.left, kQuiet);
        else // the drive is over, or you went back to the menu in the middle of it
            radio.halt(), radio.resume(), playing = false;
    }

private:
    static constexpr float kQuiet = 4; // seconds of nothing after a song, before anybody wants something of you
    bool playing = false, resting = false, again = false;
    /// In the garage, when the engine is off and nobody is at the wheel. True while the dial is not for anybody.
    bool late(const Game& g, Radio& radio) {
        const Night& n = g.first;
        const bool still = n.beat == Night::Beat::Still;
        if (still && !resting)
            radio.rest(), resting = true, playing = false;
        if (n.stirs()) {
            const float on = n.age - Night::kStir - Night::kDark;
            radio.stray = smooth(0, .1f, on) * mix(1, .10f, smooth(.9f, 2.2f, on));
            if (on > .7f && !again)
                if (const int s = shelf(g.tapes.all[0], radio); s >= 0)
                    radio.lone(s, 0, 62); // from the middle, where it is loudest
            again |= on > .7f;
        } else if (still || resting)
            radio.stray = 0, radio.halt();
        if (still || (resting && n.beat == Night::Beat::Page))
            return true;
        if (resting)
            radio.resume(), resting = again = false;
        return false;
    }
    std::set<std::string> none; // tapes there is no song for yet
    /// On the station Tapes from now on; -1 when nobody has made that song. A finished one goes in assets/tapes and is
    /// taken before the sketch that is made with the game.
    int shelf(const Tape& t, Radio& radio) {
        if (none.contains(t.id))
            return -1;
        const char* base = SDL_GetBasePath();
        const std::string name = std::string("tapes/") + t.id + ".flac";
        for (const std::string& f : {std::string(USIKU_ROOT "/assets/") + name, std::string(base ? base : "") + name})
            if (SDL_GetPathInfo(f.c_str(), nullptr))
                return radio.songs.tape(t.id, t.title, std::string("Found in ") + t.region, f);
        none.insert(t.id);
        return -1;
    }
};
