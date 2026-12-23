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
    bool on() const { return station >= 0; }
    std::string tuned() const { return station < 0 ? off ? "off" : hoped : songs.stations[size_t(station)].id; }
    bool empty() const { return songs.stations.empty(); }
    int awaited() const { return fetching; }        // a song asked for by name and still on its way, or -1
    bool asking() const { return helper && !told; } // still being told what there is

    Songs songs;
    int station = -1, song = -1;    // -1: off, and nothing yet
    float since = 99, touched = 99; // seconds since the song began, and since somebody last touched the knobs
    float at() const;               // seconds into the song
    std::string trouble;            // why it is silent, when it is
    float tape = 0;                 // 0..1: how near a hidden tape is, which the radio does not like
    const std::string folder;

private:
    struct Job {
        int song = -1;
        std::string file;
        unsigned number = 0;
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
    int fetching = -1;                // a song asked for by name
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
