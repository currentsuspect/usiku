#pragma once
#include "app/icons.hpp"
/// The map of the whole land. Arrows slide it, Q and E look closer or further, Enter shows the way there.
class Atlas {
public:
    enum class Ask : uint8_t { Nothing, Close, Guide, Forget };
    struct Pin {
        V3 at;
        Icon icon;
        Ink ink;
        std::string name, about, note;
        bool open = true;
        float round = 0; // metres: it is somewhere in this circle
    };
    struct Push {
        float x = 0, y = 0, zoom = 0;
    }; // what is held down, -1..1
    /// Paints the land from above. Takes a moment, so it is done while the logo is up.
    static std::vector<unsigned char> paint(const World& w);
    Atlas(const World& w, const std::vector<unsigned char>& picture);
    void open(const Game& g);
    void close() { on = false; }
    bool showing() const { return on; }
    bool covers() const { return on && age > .25f; } // nothing behind it can be seen any more
    void draw(Hud& h, const Game& g, const Push& push, float dt);
    void choose(Game& g); // Enter
    static constexpr int kSize = 1024;

private:
    const World& w;
    Prog flat;
    GLuint tex = 0;
    Stream<HudV> sheet;
    bool on = false;
    float age = 0, zoom = .12f, wanted = .12f, still = 0; // zoom: design pixels per metre
    V3 mid, speed;
    std::vector<Pin> pins;
    int over = -1;
    void gather(const Game& g);
};
