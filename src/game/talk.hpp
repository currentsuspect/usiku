#pragma once
#include "sim/folk.hpp"

#include <string>
/// Two people talking: what is said, by whom, with which hands, seen from where, and what you can answer. No graphics
/// in here; the eye, the figures and the board each read what they need.
enum class Shot : uint8_t { Both, Them, Me, Close, Hands, Car, Wide };
struct Reply {
    std::string words;
    int to = -1;       // which thing is said next, -1: that was all
    std::string keeps; // remembered under this name
    bool yes = false;  // takes the job, when there is one
};
struct Words {
    std::string words;
    Say how = Say::Tell;
    Shot shot = Shot::Them;
    std::vector<Reply> replies;
    int to = 0; // without replies: how many further on, 0 for the next one, -1 for the end
};
struct Chat {
    std::string id, who, about; // about: one line under it all, the pay or nothing
    int look = 0;
    std::vector<Words> all;
    std::string parting;  // called after you when you walk off
    bool sure = false;    // walking off changes nothing: it is agreed anyway
    bool rolling = false; // from one car to another: nothing stops for it, and answers are given by number
};
class Talk {
public:
    enum class Key : uint8_t { Up, Down, Go, Leave };
    enum class End : uint8_t { None, Said, Yes, Walked };
    Chat chat;
    V3 them;
    Say idle = Say::None;    // what their hands do before a word has been said
    Body host;               // the one you are talking to, for as long as they have something to do with their hands
    float age = 0, been = 0; // seconds since these words began, and since the talk did
    float over = 99;         // seconds since the last talk ended
    int at = 0, pick = 0, cuts = 0;
    bool left = false;             // the last one ended with your back turned
    bool no = false;               // you were asked, and said no: whatever happens after that, it was an answer
    End end = End::None;           // how it ended; whoever acts on it clears it
    std::vector<std::string> kept; // what to remember of it, cleared likewise
    bool on() const { return going; }
    void begin(Chat c, V3 at);
    void stop(End why);
    void key(Key k);
    void say(int which); // answer by number, from 0
    void step(float dt);
    bool mine() const { return answer >= 0; } // you are the one speaking
    const Words& now() const { return chat.all[size_t(at)]; }
    const std::string& words() const { return mine() ? now().replies[size_t(answer)].words : now().words; }
    Shot shot() const { return mine() ? Shot::Me : now().shot; }
    size_t shown() const { return heard(words(), age); }
    bool said() const { return shown() >= words().size(); }
    bool asks() const { return on() && !mine() && said() && !now().replies.empty(); }
    float quiet = 0;     // seconds it has been your turn
    float voice() const; // how far the mouth is open, 0..1
    /// How many bytes of it have been spoken after so many seconds. People breathe at a full stop.
    static size_t heard(const std::string& s, float seconds);
    static float lasts(const std::string& s);

private:
    bool going = false;
    int answer = -1;
    void to(int next);
};
