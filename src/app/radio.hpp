#pragma once
#include "audio/cabin.hpp"
#include "game/songs.hpp"

#include <SDL3/SDL.h>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <set>
#include <thread>
/// The radio in the car. It asks for songs (from a folder, or from a program such as the Tunes link), unpacks them on
/// a thread of its own and hands them to the cabin. Everything here is called from the game's own thread.
class Radio {
public:
    /// `folder`: your own songs. `helper`: a program to ask for more, or empty.
    Radio(Cabin& cabin, const std::string& folder, const std::string& helper);
    ~Radio();
    Radio(const Radio&) = delete;
    Radio& operator=(const Radio&) = delete;
    static std::string findHelper(); // $USIKU_RADIO, or usiku-radio among your programs

    void step(float dt);
    void tune(const std::string& id); // the station of last time; it waits until that is known
    void turn(int way);               // along the dial; off is one of its stops
    void skip();
    void back();         // to the start of the song, or to the one before
    void play(int song); // one you asked for by name; the station goes on after it
    /// One song and nothing after it, from `wait` seconds on: a cassette. Turning the dial or skipping takes it out.
    /// The radio is quiet when it is over, until `resume` or a hand on the knobs.
    /// `from`: how far into it, in seconds.
    void lone(int song, float wait, float from = 0);
    bool alone() const { return single; }
    void halt() { // takes the cassette out, if one is in
        if (single)
            stop();
    }
    void rest();   // off, until `resume`
    void resume(); // back to the station there was before
    /// Something is about to happen, in so many seconds: let the music hit just then. It stays with the song that plays
    /// if that has it in it, and otherwise takes one kept for this. `gently`: only if it is not about to hit anyway.
    /// False when it leaves everything as it is.
    bool hit(float seconds, bool gently);
    bool on() const { return station >= 0; }
    std::string tuned() const {
        return !behind.empty() ? behind == "?" ? "" : behind
               : station < 0   ? off ? "off" : hoped
                               : songs.stations[size_t(station)].id;
    }
    bool empty() const { return songs.stations.empty(); }
    int awaited() const { return fetching; }        // a song asked for by name and still on its way, or -1
    bool asking() const { return helper && !told; } // still being told what there is

    Songs songs;
    int station = -1, song = -1;    // -1: off, and nothing yet
    float since = 99, touched = 99; // seconds since the song began, and since somebody last touched the knobs
    float at() const;               // seconds into the song
    std::string trouble;            // why it is silent, when it is
    float tape = 0;                 // 0..1: how near a hidden tape is, which the radio does not like
    float stray = 0;                // 0..1: noise on the line, whatever is on or off
    const std::string folder;

private:
    struct Job {
        int song = -1;
        std::string file;
        unsigned number = 0;
        int drop = 0;   // where it should hit, ms, and
        Uint64 due = 0; // when, on SDL's clock; 0: play it from the start, when its turn comes
    };
    struct News {
        enum What : uint8_t { Began, Ran, Cut, Broke } what; // Ran: it is unpacked to its end
        int song;
        unsigned frame, number;
        int ms = 0;
    };
    Cabin& cabin;
    // The other program
    SDL_Process* helper = nullptr;
    std::string line;
    bool told = false, off = false;
    std::string hoped; // the station wanted before there were any
    void hear();
    void say(const std::string& s);
    // What is wanted
    std::map<std::string, Job> kept; // songs that came for a station nobody was listening to any more
    std::set<std::string> asked;     // the stations a song was asked of, until it comes
    std::vector<int> before;
    std::map<std::string, int> spare; // for each station, a song that hits, waiting for its moment
    std::set<std::string> begged;     // the stations one of those was asked of
    unsigned cued = 0;                // the number of the last song put on for its drop
    bool cueing = false;              // which is not playing yet: the one before goes on until then
    float beg = 0;
    int fetching = -1;                // a song asked for by name
    bool single = false;              // a cassette is in
    float into = 0;                   // from here on
    float soon = 0;                   // and it starts in so many seconds
    int inside = -1;                  // which one
    std::string behind;               // the station that was on when it went in, or "off"
    void stop();                      // it is over, or somebody took it out
    bool coming = false, ran = false; // the next one is lined up; this one is unpacked to its end
    unsigned began = 0, number = 0, live = 0;
    float patience = 0, retry = 0, flicker = 0;
    void ask();
    void give(Job j);      // after what plays; or now, when nothing does
    void silence();        // drop what plays and what was lined up
    void leave(bool mine); // the song stops here; `mine`: because of what was thought of it
    // The thread that unpacks
    std::mutex m;
    std::condition_variable wake;
    std::optional<Job> next;
    std::vector<News> news;
    std::atomic<bool> hurry{false}, quit{false}; // hurry changes only together with `next`
    std::thread unpacker;
    void unpack();
    void one(const Job& j);
};
