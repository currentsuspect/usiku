#pragma once
#include "world/world.hpp"
/// People who can walk, fight, shoot and fall over: the player on foot, and whoever stands against them.
enum class Arm : uint8_t { Fists, Pistol, Shotgun };
constexpr int kArms = 3;
struct ArmInfo {
    const char* name;
    int holds, pellets;
    float every, damage, spread, reach, reload; // seconds between shots; harm of one pellet; radians; metres; seconds
};
const ArmInfo& info(Arm a);
enum class Act : uint8_t {
    Free,
    Jab,
    Cross,
    Hook,
    Kick,
    Charge,
    Dodge,
    Flinch,
    Stagger,
    Fall,
    Lie,
    Rise,
    Reload,
    Lift
};
/// What somebody does while nothing asks anything of them.
enum class Habit : uint8_t { None, Lean, Call, Write, Stretch, Lace };
/// What hands do while their owner talks, or listens.
enum class Say : uint8_t { None, Rest, Tell, Point, Shrug, Give, Take, Fold, Hips, Laugh, Listen };
/// What each blow is made of. Contact comes early and the hand comes back late: that is what makes it feel heavy.
struct Blow {
    float hits, ends, reach, damage, push, holds; // holds: how long both stand still at the moment of contact
    int force;                                    // 0 they flinch, 1 they stagger, 2 they go down
};
const Blow& blow(Act a);
struct Wish { // what a body wants this moment, from keys or from a mind
    V3 move, look{0, 0, -1};
    bool run = false, guard = false;                                 // held. guard: aim, when a gun is out
    bool jump = false, strike = false, kick = false, reload = false; // pressed: set them for one step
};
struct Mind { // only for those the player does not steer
    bool awake = false, turn = false;
    float wait = 0, circle = 1, change = 0, aimed = 0, notice = 0, stuck = 0, around = 0;
    int burst = 0;
};
struct Body {
    V3 pos, vel;
    float face = 0; // looks along -z when 0, like everything else
    int side = 0;   // 0 the player's
    float health = 100, full = 100, strength = 1, skill = .5f;
    Arm arm = Arm::Fists;
    int rounds[kArms] = {}, spare[kArms] = {};
    Act act = Act::Free;
    float t = 0; // seconds into it
    Wish wish;
    Mind mind;
    bool grounded = true, carrying = false, struck = false, away = false; // away: inside a car
    bool out = false;                                                     // down for good
    float held = 0;                                                       // stopped dead by a hit, given or taken
    float guard = 0, aim = 0;                                             // 0..1, how far the arms have come up
    float guardAge = 9, steady = 0;                                       // steady: a gun settles while you hold still
    float recoil = 0, cycle = 0, hurt = 0, sinceHurt = 9;
    float stride = 0, pace = 0; // where in a step, 0..1, and how fast the ground goes by
    float jumpFor = 0, strikeFor = 0, kickFor = 0, reloadFor = 0; // a press is remembered for a moment
    float air = 0, wade = 0, fired = -9;                          // fired: when the gun last did
    int combo = 0, mark = -1;
    V3 push; // how the speed is changing, m/s2, in the body's own space: x right, z behind
    V3 grip; // what a hand is on, in the world, and how firmly 0..1
    float gripping = 0;
    V3 thrown; // which way the last hit pushed
    Surface on = Surface::Paving;
    int look = 0;
    Habit habit = Habit::None;
    float settled = 0; // how far into it they are, 0..1
    Say say = Say::None, sayWas = Say::None;
    float sayAge = 9, voice = 0; // seconds since the hands changed their mind; how far the mouth is open
    void speaks(Say how, float mouth, float dt) {
        sayAge += dt;
        voice = mouth;
        if (how != say)
            sayWas = say, say = how, sayAge = 0;
    }
    V3 forward() const { return {-std::sin(face), 0, -std::cos(face)}; }
    V3 right() const { return {std::cos(face), 0, -std::sin(face)}; }
    bool standing() const { return !out && !away && act != Act::Fall && act != Act::Lie && act != Act::Rise; }
    bool striking() const { return act >= Act::Jab && act <= Act::Charge; }
    bool busy() const { return act != Act::Free && act != Act::Reload; }
    V3 chest() const { return pos + V3{0, standing() ? 1.30f : .3f, 0}; }
    V3 muzzle() const { return pos + V3{0, 1.42f, 0} + right() * .16f + forward() * .62f; }
};
/// Something that happened, for the ears and the eyes. The simulation only says so and moves on.
struct News {
    enum What : uint8_t {
        Step,
        Land,
        Swing,
        Hit,
        Blocked,
        Parried,
        Down,
        Shot,
        Struck,
        Zip,
        Dry,
        Reload,
        Jump,
        Wade,
        Latch,
        Shut,
        Seat
    };
    What what;
    V3 at, to;      // to: for a shot, where it ended; for a hit, which way it went
    float size = 1; // how hard
    int who = 0;
    Surface on = Surface::Paving;
};
/// A thing on wheels, as those on foot meet it.
struct Block {
    V3 o, x, z, vel;
    float w = .92f, d = 2.1f, top = 1.3f; // top: height above the road
};
/// Something lying about that can be picked up.
struct Prop {
    enum Kind : uint8_t { Crate, Cash, Ammo, Tape } kind = Crate;
    V3 pos;
    float turn = 0, age = 0;
    int worth = 0;
    Arm arm = Arm::Fists;
};
class Folk {
public:
    explicit Folk(const World& world) : w(world) {
        all.reserve(kMost);
        all.emplace_back();
    }
    Folk(const Folk&) = delete;
    Folk& operator=(const Folk&) = delete;
    static constexpr size_t kMost = 32; // never more, so a Body never moves in memory while somebody looks at it
    std::vector<Body> all;              // the first is the player
    std::vector<News> news;
    std::vector<Block> blocks;
    void step(float dt);
    Body& me() { return all[0]; }
    const Body& me() const { return all[0]; }
    void clear() { all.resize(1); }
    void add(V3 at, float face, Arm arm, float health, float skill, int look);
    int awake() const, standing() const; // of those against the player
    /// How far along from `a` to `b` one can see, 0..1, before a wall, a car or the ground is in the way.
    float sight(V3 a, V3 b, float thick = 0) const;
    void hurt(Body& o, int by, float damage, V3 dir, float push, int force);
    /// The one the player would mean, looking this way: an index, or -1.
    int meant(const Body& b, V3 look, float within, float wide) const;
    float clock = 0;
    int lastBy = -1; // who did the last harm, -1 for a car or a fall

private:
    const World& w;
    std::vector<Solid> near;
    unsigned seed = 40961;
    float random();
    void move(Body& b, float dt);
    void meet(Body& b);
    void deeds(Body& b, float dt);
    void begin(Body& b, Act a);
    void land(Body& b);
    void fire(Body& b);
    void think(Body& b, float dt);
    int index(const Body& b) const { return int(&b - all.data()); }
};
