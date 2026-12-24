#pragma once
#include "game/game.hpp"
#include "render/text.hpp"
#include "render/view.hpp"
enum class Icon : uint8_t;
struct Ink { // colours for flat drawing; `a` is how solid
    float c[4];
    operator const float*() const { return c; }
    Ink fade(float k) const { return {{c[0], c[1], c[2], c[3] * k}}; }
};
namespace ink {
constexpr Ink Paper{{.96f, .94f, .90f, 1}}, Dim{{.96f, .94f, .90f, .58f}}, Faint{{.96f, .94f, .90f, .16f}},
    Hot{{1, .54f, .24f, 1}}, Red{{1, .24f, .16f, 1}}, Teal{{.30f, .84f, .80f, 1}}, Night{{.03f, .025f, .04f, 1}},
    Violet{{.545f, .361f, .965f, 1}}, Rose{{.98f, .45f, .60f, 1}};
}
inline Ink mix(const Ink& a, const Ink& b, float k) {
    return {{mix(a.c[0], b.c[0], k), mix(a.c[1], b.c[1], k), mix(a.c[2], b.c[2], k), mix(a.c[3], b.c[3], k)}};
}
using Keycaps = std::vector<std::pair<const char*, const char*>>; // a key, and what it does
struct Box { // room given to a board, in pixels; a: how solid it is by now
    float x, y, w, h, a;
};
/// Something that happened, said once. No head: a word in passing instead of a sign.
struct Notice {
    std::string head, line, prize;
    Ink board = ink::Hot;
    float lasts = 4;
    int sign = -1;
    std::string extra;
    int pips = -1; // races won against a rival
    float age = 0;
    Notice(std::string h, std::string l, std::string p, const Ink& b, float s = 4, Icon i = Icon(-1),
           std::string e = "", int n = -1)
        : head(std::move(h)), line(std::move(l)), prize(std::move(p)), board(b), lasts(s), sign(int(int8_t(i))),
          extra(std::move(e)), pips(n) {}
};
/// What the radio would like shown. Whoever owns it fills this in before each picture.
struct OnAir {
    static constexpr float kShown = 6;
    std::string station, title, artist, note; // note: instead of a song
    float level = 0, age = 99;                // seconds since there was a reason to show it
    int volume = -1;                          // while the knob is being turned
    void show(const class Radio& r, float loud, int set, float knob, bool afoot); // knob: seconds since it was turned
};
/// Everything drawn flat over the picture while driving.
enum class Side : uint8_t { Left, Right, Top, Foot, Low }; // Low: up from the corner at the right
class Hud {
public:
    Hud(int width, int height, const std::string& assets, bool screen = true); // screen: false only measures
    void begin(float dt = 1 / 60.f);
    void end(); // sends it all to the screen
    void driving(const Game& g, V3 heading, V3 at, V3 facing);
    void afoot(const Game& g, const View& view, float time); // hud_foot.cpp, with the next two
    void working(const Game& g, float time);
    // hud_talk.cpp. `in`: how far the picture has been narrowed
    void curtains(const Game& g, float in, float dt);
    void arriving(const Game& g);
    void pointed(const Game& g, const View& view); // a small mark over the door or the thing you were sent to
    void shouted(const Game& g);
    void talking(const Game& g);
    void notes(const Game& g); // hud_notes.cpp: the page you write before you sleep
    // hud_boards.cpp: room for a board, w by h, in one of the columns. `id` tells one from another between frames
    Box board(Side side, const char* id, float w, float h, const Ink& accent, float solid = 1);
    void advice(const char* id, const Keycaps& all, const Ink& accent, float solid = 1);
    void advice(const char* id, const std::string& words, const Ink& accent, float solid = 1);
    void slats(float x, float y, float w, float h, int n, float share, const Ink& c, float solid);
    std::vector<std::string> wrapped(const Font& f, const std::string& s, float width) const;
    std::string fit(const Font& f, const std::string& s, float width) const; // cut short with dots when too long
    OnAir onAir;
    void tell(Notice n);
    void stars(float x, float y, float size, int have, int of, const Ink& c, float solid);
    struct Used { // what stands where this frame, for the test
        std::string id;
        float x, y, w, h;
    };
    std::vector<Used> used;
    float key(float x, float y, const char* cap, const std::string& does, float solid = 1);
    // hud_sheet.cpp: what every page is built from. `age`: seconds since the page opened
    void wall(float age, bool whole);
    float sign(float x, float y, const std::string& what, const Ink& board, float age);
    void paper(float x, float y, float w, float h, float age, int which = 0);
    float arrive(int row, float age) const; // 0..1, each row a moment after the one above
    void keys(float x, float y, const Keycaps& all, float align = 0, float solid = 1);
    float keysWide(const Keycaps& all) const;
    void stat(float x, float y, const char* name, const std::string& value, const Ink& c, float solid);
    void purse(const Career& me, float age);
    void cassette(float x, float y, float w, float turn, const Ink& body, float solid);
    void loading(float done, float time, const char* what);
    static constexpr float kFoot = 500; // how wide a board at the foot may be
    float X, Y, k;                      // size of the screen, and pixels per design unit (768 high)
    Text t;
    /// What a shape is made of. Paint, a wash of ink and torn paper have rough edges and hide a little of themselves.
    enum class Stuff : uint8_t { Flat, Letter, Paint, Wash, Paper, Round };
    static constexpr float kLean = .05f; // nobody hangs a sign quite straight
    /// One stroke: from the upper left round to the lower left. `which` picks its hairs and its crooked corners.
    void stroke(V3 a, V3 b, V3 c, V3 d, const Ink& i, Stuff s, int which);
    void quad(V3 a, V3 b, V3 c, V3 d, const Ink& i);
    void line(V3 a, V3 b, float width, const Ink& i);
    void ribbon(V3 a, V3 b, float width, const Ink& i, float fromAlpha = 1, float toAlpha = 1);
    void shade(float x, float y, float halfWidth, float halfHeight, float dark);
    void fall(float from, float to, float dark);
    void disc(V3 at, float r, const Ink& i);
    void dish(V3 at, float r, const Ink& i);
    void slab(float x, float y, float w, float h, const Ink& i, int which = 0); // a box, as a hand would paint it
    /// The roads inside a rectangle of world, for the race page. `route` is drawn on top.
    void chart(const World& w, const Route& route, float x, float y, float width, float height);
    std::string clock(float seconds) const;
    static std::string money(long shillings) {
        std::string s = std::to_string(shillings);
        for (int i = int(s.size()) - 3; i > 0; i -= 3)
            s.insert(size_t(i), ",");
        return s;
    }

private:
    Prog flat;
    GLuint inks = 0; // bristles, clouds and grain for all of it
    Glyph mark;
    struct Seen {
        float on = 0, y = 0;
        long frame = -9;
    };
    std::map<std::string, Seen> seen;
    std::array<float, 5> taken{}; // where each column has got to
    std::vector<Notice> news;
    std::array<float, 8> heard{99, 99, 99, 99, 99, 99, 99, 99};
    long frame = 0, gained = 0;
    int known = 0;
    bool raced = false;
    float step = 0, message = 12, seenHealth = 1, taught = 0, said = 0, throb = 0, reel = 0, mapAge = 0;
    float talkTall = 0, asked = 0;
    float needle = 0, purseShown = -1, purseWas = 0, gainAge = 9, nameShown = 0;
    Police::News told{};
    void listen(const Game& g);
    void notice();
    void count(float left, const std::string& under);
    void minimap(const Game& g, V3 at, V3 heading, V3 facing); // hud_map.cpp
    // hud_drive.cpp
    void wallet(const Game& g);
    void where(const Game& g, V3 at);
    void offer(const Game& g, const Event& e);
    void dial(const Game& g);
    void turning(const Game& g);
    void racing(const Game& g);
    void rival(const Game& g); // hud_rival.cpp
    void law(const Game& g);   // hud_law.cpp
    void tapes(const Game& g); // hud_tapes.cpp
    void deck(const Game& g);  // the one in your pocket, and the player in the car
    void playing();            // hud_radio.cpp
    void dares(const Game& g); // hud_dares.cpp, with the next
    void dared(const Game& g);
};
