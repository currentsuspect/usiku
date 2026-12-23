#pragma once
#include "app/speaker.hpp"
#include "render/scene.hpp"
/// Turns what happens to people on foot into what is seen, heard and felt.
class Street {
public:
    void tell(Game& g, Scene& scene, Speaker* speaker, V3 ear, V3 earRight, float dt);
    void show(const Game& g, Moment& now, float dt); // fills in the people, the things and the flashes
    float shake = 0, kick = 0;                       // for the eye: a jolt, and the climb of a gun
    float slow = 0;                                  // real seconds of slowed time still to come
    float pace() const { return slow <= 0 ? 1 : slow < .15f ? mix(1, .28f, slow / .15f) : .28f; }

private:
    Alarm alarm;
    struct Flash {
        V3 p;
        float age = 9, size = 1;
    };
    std::array<Flash, 4> flash;
    size_t next = 0;
    float crackle = 0,
          heldFor = 99; // the radio near a tape: seconds to its next try, and how long one has been in hand
};
