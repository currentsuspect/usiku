#pragma once
#include "sim/traffic.hpp"
/// What stands about on the pavements and moves when it is hit: market goods, chairs, bins, cones, and cars left at the
/// kerb. Only what is near exists. It is put out the same way every time, and tidied up once you have gone.
class Loose {
public:
    enum class Kind : uint8_t { Bin, Crate, Chair, Cone, Basket, Can, Tyre, Box, Fruit, Plank, Count };
    struct Item {
        Kind kind{};
        V3 pos, vel, om;
        Quat q;
        unsigned look = 0;
        float still = 0; // seconds without moving, once it has been touched
        bool awake = false;
        int tile = 0;
    };
    struct Knock {
        V3 at;
        Kind kind{};
        float hard = 0;   // 0..1
        bool car = false; // a car did it
    };
    static V3 half(Kind k); // half its size, metres
    static float mass(Kind k);
    static Stuff stuff(Kind k);
    std::vector<Item> items;
    std::vector<Mover> parked;
    std::vector<int> parkedIn; // the square each of them belongs to
    std::vector<Knock> news;   // the reader clears it
    bool closed = false;       // a race: nobody may park on the course
    /// `walker` is the player on foot, or null.
    void step(const World& world, std::vector<Car*>& cars, const V3* walker, V3 walking, float dt);
    void clear();
    static constexpr float kNear = 120;

private:
    std::vector<int> out; // squares that have been furnished
    float wait = 0;
    unsigned seed = 7177;
    float random();
    void furnish(const World& world, int tile);
    void put(const World& world, Kind k, V3 at, float turn, int tile, float lift = 0);
    void hit(Item& t, V3 from, V3 vel, float carMass, float share);
    void burst(size_t i);
    void fly(const World& world, Item& t, float dt);
    void shove(const World& world, Mover& m, Car& c);
    std::vector<Solid> walls;
};
