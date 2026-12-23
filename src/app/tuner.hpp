#pragma once
#include "app/hud.hpp"
class Radio;
/// The page of the radio: the stations on the left, every song on the right. Up and Down flick through them, Left and
/// Right turn the dial, and whatever is typed is looked for.
class Tuner {
public:
    enum class Key : uint8_t { Up, Down, PageUp, PageDown, Left, Right, Enter, Rub, Escape };
    void open(const Radio& r);
    void close() { on = false; }
    bool showing() const { return on; }
    void type(const std::string& letters, const Radio& r);
    void key(Key k, Radio& r);
    void draw(Hud& h, const Radio& r, float dt);
    std::string words; // what was typed
    std::vector<int> found;
    int pick = 0;

private:
    bool on = false;
    float age = 0, slide = 0, dial = 0;
    size_t knew = 0; // how many songs there were when it last looked
    void look(const Radio& r, bool stay);
};
