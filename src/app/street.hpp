#pragma once
#include "app/speaker.hpp"
#include "audio/cooling.hpp"
#include "render/scene.hpp"
#include "sim/rock.hpp"

#include <unordered_map>
/// The lights that can go under the car; the first is none.
inline const V3 kGlows[] = {{}, {.05f, .80f, .75f}, {1, .16f, .45f}, {1, .38f, .06f}, {.45f, .20f, 1}};
/// Turns what happens to people on foot into what is seen, heard and felt.
class Street {
public:
    void tell(Game& g, Scene& scene, Speaker* speaker, V3 ear, V3 earRight, float dt);
    void show(const Game& g, Moment& now, float dt); // fills in the people, the things and the flashes
    float shake = 0, kick = 0;                       // for the eye: a jolt, and the climb of a gun
    V3 push;                                         // and what the air of a lorry does to it, metres a second
    float slow = 0;                                  // real seconds of slowed time still to come
    float pace() const { return slow <= 0 ? 1 : slow < .15f ? mix(1, .28f, slow / .15f) : .28f; }

private:
    void dares(const Game& g, Moment& now); // street_dares.cpp
    void knocks(const Game& g, Effects& fx, Speaker* speaker, V3 ear, V3 right, float dt);
    void little(const Game& g, Effects& fx, Speaker* speaker, V3 ear, V3 right, float dt); // street_little.cpp
    void home(const Game& g, Moment& now);                                                 // street_home.cpp
    std::array<Car, 2> stored;                      // what the cars in the garage are made of
    Body busy;                                      // Mama Wanjiru, with something on the bench
    static constexpr float kHeavy = 8000;           // newtons on one wheel
    std::unordered_map<const Car*, unsigned> blows; // how many of each car's knocks have been heard
    float cough = 0, bottomed = 0, passed = 0;
    V3 wasAt;
    Cooling cooling;
    bool gone = false; // the light in the garage, by itself
    Rock rock;         // the car on its engine
    float breath = 0, soot = 0;
    std::array<int, 4> under{1, 1, 1, 1}; // whether each wheel was on something hard
    std::array<float, 2> edge{};          // seconds until each axle may be heard again
    Alarm alarm;
    struct Flash {
        V3 p;
        float age = 9, size = 1;
    };
    std::array<Flash, 4> flash;
    size_t next = 0;
    float jingled = 0;               // how far along the keys were
    float dared = 99, glimpsed = 99; // how long ago the last star and the last near miss were
    float crackle = 0,
          heldFor = 99; // the radio near a tape: seconds to its next try, and how long one has been in hand
};
