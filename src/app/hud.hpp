#pragma once
#include "game/game.hpp"
#include "render/text.hpp"
#include "render/view.hpp"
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
/// Everything drawn flat over the picture while driving.
class Hud {
public:
    Hud(int width, int height, const std::string& assets);
    void begin();
    void end(); // sends it all to the screen
    void driving(const Game& g, V3 heading, V3 at, V3 facing, float dt);
    void afoot(const Game& g, const View& view, float time, float dt); // hud_foot.cpp, with the next three
    void working(const Game& g, float time);
    void talking(const Game& g, float dt);
    float key(float x, float y, const char* cap, const std::string& does, float solid = 1);
    // hud_sheet.cpp: what every page is built from. `age`: seconds since the page opened
    void wall(float age, bool whole);
    float sign(float x, float y, const std::string& what, const Ink& board, float age);
    void paper(float x, float y, float w, float h, float age);
    float arrive(int row, float age) const; // 0..1, each row a moment after the one above
    void keys(float x, float y, std::initializer_list<std::pair<const char*, const char*>> all, float align = 0,
              float solid = 1);
    void stat(float x, float y, const char* name, const std::string& value, const Ink& c, float solid);
    void purse(const Career& me, float age);
    void cassette(float x, float y, float w, float turn, const Ink& body, float solid);
    void loading(float done, float time, const char* what);
    float X, Y, k; // size of the screen, and pixels per design unit (768 high)
    Text t;
    void quad(V3 a, V3 b, V3 c, V3 d, const Ink& i);
    void line(V3 a, V3 b, float width, const Ink& i);
    void ribbon(V3 a, V3 b, float width, const Ink& i, float fromAlpha = 1, float toAlpha = 1);
    void shade(float x, float y, float halfWidth, float halfHeight, float dark);
    void fall(float from, float to, float dark);
    void disc(V3 at, float r, const Ink& i);
    void slab(float x, float y, float w, float h, const Ink& i); // a leaning box, the shape everything here is cut from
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
    Glyph mark;
    float message = 8, seenHealth = 1, taught = 0, said = 0;
    void minimap(const Game& g, V3 at, V3 heading, V3 facing);
    void dial(const Game& g);
    void turning(const Game& g);
    void racing(const Game& g);
    void rival(const Game& g);           // hud_rival.cpp
    void law(const Game& g, float dt);   // hud_law.cpp
    void tapes(const Game& g, float dt); // hud_tapes.cpp
    void finished(const Game& g);        // hud_finish.cpp
    float reel = 0, lit = 0;
    std::string clue;
    Police::News told{};
    float toldAge = 9, throb = 0;
    std::string word, under;
};
