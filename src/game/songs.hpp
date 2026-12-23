#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
/// What the car radio can play, and where the dial can stop. Songs come from a folder of your own, and from any program
/// that speaks the few lines written down in docs/RADIO.md. Nothing here plays anything.
struct Song {
    std::string id, title, artist, album;
    int ms = 0;
    std::vector<int> drops; // where it hits hardest, in milliseconds, when somebody has worked that out
    std::string file;       // known at once for a song from the folder, later for the rest
};
struct Station {
    std::string id, name;
    int count = 0;
    std::vector<int> own; // songs from the folder; empty when somebody else does the choosing
    size_t at = 0;        // how far down its shuffled list it is
};
class Songs {
public:
    enum class Said : uint8_t { Nothing, Ready, Next, Play, Hit, Sorry, NoHit };
    struct Heard { // one line from the other side, understood
        Said what = Said::Nothing;
        std::string about, file; // the station or the song it is about, and where the song is
        int song = -1;
    };
    std::vector<Song> all;
    std::vector<Station> stations;
    Heard hear(const std::string& line);
    /// Every song under a folder. Each folder inside it is a station; songs lying loose are "My songs".
    void folder(const std::string& path, unsigned seed);
    /// A cassette somebody found: a song on the station Tapes, which is there from the first one on. Says which song.
    int tape(const std::string& id, const std::string& title, const std::string& from, const std::string& file);
    static constexpr const char* kTapes = "tapes";
    /// The next song of a station from the folder: each once before any comes round again.
    int next(Station& s);
    int find(const std::string& id) const; // -1 when there is no such song
    int station(const std::string& id) const;
    /// Songs in the order you flick through them: by artist, then title. With words, only those that have every one of
    /// them somewhere, the closest first. Capitals and accents make no difference.
    std::vector<int> search(const std::string& words) const;
    /// Where `song` hits, in ms, for a moment that comes in `lead` ms: the first place after `at` that leaves room for
    /// the wait, and for some music after it. -1 when there is none.
    int drop(int song, int at, int lead) const;
    static std::string plain(const std::string& s); // small letters without accents, for comparing

private:
    std::map<std::string, int> known;
    struct Key {
        std::string title, artist, album;
    };
    mutable std::vector<Key> keys; // of each song, made when first needed
    void add(Song s);
};
