#pragma once
#include "app/hud.hpp"
/// The pages shown while not driving. Arrow keys move, Enter chooses, Esc goes back.
class Menu {
public:
    enum class Page : uint8_t { None, Main, Races, Garage, Settings, Pause, Tapes, Dares, Yard };
    enum class Ask : uint8_t { Nothing, Drive, Race, Again, Leave, Home, Quit, Changed, First };
    enum class Key : uint8_t { Up, Down, Left, Right, Enter, Back };
    Page page = Page::Main;
    const Event* chosen = nullptr; // with Ask::Race
    Ask key(Key k, Game& g);
    void show(Page p);
    void draw(Hud& h, const Game& g, float dt);

private:
    Page before = Page::Main; // where Esc leads
    int pick = 0;
    float age = 0, slide = 0, said = 9, come = 0; // come: how far the right-hand side has come in
    static constexpr float kLeft = 76;            // where every page begins, in design units
    std::string say;
    Route route;
    int routed = -1;
    int count(const Game& g) const;
    std::vector<std::string> lines(const Game& g) const;
    static std::vector<const char*> regions(const Game& g);
    void line(Hud& h, int i, float y, float wide, int sign, const std::string& name, const std::string& note,
              const Ink& c, const Ink& noted);
    void list(Hud& h, const Game& g);
    void races(Hud& h, const Game& g);
    void tapes(Hud& h, const Game& g);
    void dares(Hud& h, const Game& g);
    void garage(Hud& h, const Game& g);
    void yard(Hud& h, const Game& g); // menu_yard.cpp
    Ask inYard(Key k, Game& g);
    void settings(Hud& h, const Game& g);
    void tell(std::string what) {
        say = std::move(what);
        said = 0;
    }
};
