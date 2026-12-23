#pragma once
#include "render/shapes.hpp"
#include "render/stance.hpp"
/// How somebody looks: what they wear, their hair, how they are built.
struct Look {
    enum Hair : uint8_t { Fade, Cap, Beanie, Braids, Wrap, Afro, Grey, Bald, Bun, Crest } hair = Fade;
    enum Top : uint8_t { Jacket, Shirt, Hood, Coat, Dress, Vest, Cardigan } top = Shirt;
    V3 skin{.085f, .045f, .028f}, main, trim, legs, shoes, hairs;
    float tall = 1, wide = 1;
    bool woman = false, glasses = false, loose = false, pouch = false;
};
Look lookOf(int n);      // 0 the player, 1-8 those with a name, more: anybody, always the same for a number
Look passer(float seed); // somebody in the street
enum class Close : uint8_t { Near, Mid, Far };
/// Builds a body at `at`, looking along `face`, standing as `s` says.
void drawFigure(Shape& out, V3 at, float face, const Stance& s, const Look& look, Close detail, Arm arm = Arm::Fists,
                float armUp = 0, bool carrying = false);
void drawCrate(Shape& out, const Frame& at);
/// On their ring at `at`: hanging, `swing` radians aside, or lying down as `flat` goes to 1.
void drawKeys(Shape& out, V3 at, float swing, float flat);
/// Remembers how everybody stood a moment ago, so no change of mind makes a limb jump.
class Figures {
public:
    void draw(Shape& out, const Folk& folk, V3 eye, float time, float dt, float ahead, float doorSwing);
    void forget() { was.clear(); }

private:
    struct Was {
        Stance s, from; // now, and when the present act began
        V3 pos;
        float face = 0, t = 0;
        Steps feet;
        Act act = Act::Free;
        bool known = false;
    };
    std::vector<Was> was;
    float tense = 0;
};
