#pragma once
#include "world/world.hpp"
/// Shows the way: keeps one line from where you are to where you are going, and knows the next turn.
class Guide {
public:
    explicit Guide(const World& world) : w(world) {}
    void to(V3 from, V3 facing, V3 goal, std::string name);
    void follow(Route way, V3 goal, std::string name); // a way somebody else has chosen
    void clear();
    void update(V3 at, V3 facing, float dt);
    bool on() const { return going; }
    struct Turn {
        int way = 0;      // -1 left, 1 right, 2 turn round, 0 straight on to the end
        float metres = 0; // until it
        const char* onto = "";
    };
    Turn next;
    Route route;
    int at = 0;     // where on the line you are
    float left = 0; // metres to go
    V3 goal;
    std::string name;
    int found = 0; // how often a way was worked out, for tests

private:
    const World& w;
    bool going = false;
    float lost = 0, wait = 0;
    void find(V3 from, V3 facing);
    void look(V3 at, V3 facing);
};
