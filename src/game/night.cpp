// What people say. Funny because of who they are; the thing itself is serious.
#include "game/night.hpp"

#include "game/game.hpp"

#include <utility>
Chat keys() {
    using S = Say;
    using V = Shot;
    Chat c{.id = "keys", .who = "Mama Wanjiru", .about = "", .look = 1, .all = {}, .parting = "", .sure = true};
    c.parting = "Gikomba! The big gate! And turn your lights on!";
    c.all = {
        /* 0 */ {"There you are. Your aunt's car has been in my best bay for nine days.", S::Fold, V::Both, {}, 0},
        /* 1 */ {"My best bay is also my only bay.", S::Shrug, V::Them, {}, 0},
        /* 2 */ {"She left you this.", S::Give, V::Hands, {}, 0},
        /* 3 */
        {"She said you can drive. She has been wrong before.",
         S::Hips,
         V::Close,
         {{"Where did she go?", 4, "asked-where", false},
          {"I can drive.", 6, "can-drive", false},
          {"What is wrong with it?", 8, "asked-car", false}},
         0},
        /* 4 */ {"Away. One bag, no jacket, in the rains. She did not say, and I did ask.", S::Fold, V::Them, {}, 0},
        /* 5 */ {"I asked twice.", S::Rest, V::Close, {}, 5},
        /* 6 */ {"Good. Then you have already met a second gear that bites.", S::Laugh, V::Them, {}, 0},
        /* 7 */ {"No? You will.", S::Tell, V::Close, {}, 3},
        /* 8 */ {"Wrong? It is old, it is loud, and it has opinions about second gear.", S::Point, V::Car, {}, 0},
        /* 9 */ {"So had she.", S::Rest, V::Close, {}, 0},
        /* 10 */ {"Now. Nine days in my only bay.", S::Hips, V::Both, {}, 0},
        /* 11 */
        {"There is a gearbox at Gikomba Depot with my name on it. Bring it before somebody else reads the label.",
         S::Point,
         V::Them,
         {{"I will bring it.", 14, "", false}, {"And if I say no?", 12, "asked-no", false}},
         0},
        /* 12 */ {"Then you walk to Gikomba, and carry it back on your head.", S::Tell, V::Close, {}, 0},
        /* 13 */
        {"It pays four thousand five hundred. I am soft, everybody says so.",
         S::Shrug,
         V::Them,
         {{"Nobody says so.", 14, "nobody-says", false}, {"I will bring it.", 14, "", false}},
         0},
        /* 14 */ {"Slowly, in the wet. The gearbox is not insured. Neither are you.", S::Point, V::Wide, {}, -1},
    };
    return c;
}
Chat asking(const Job& j) {
    Chat c{.id = j.id, .who = j.who, .about = "", .look = j.look, .all = {}, .parting = "", .sure = false};
    c.about = "KES " + std::to_string(j.pay);
    if (j.pay >= 1000)
        c.about.insert(c.about.size() - 3, ",");
    if (j.pace > 0)
        c.about += "    Against the clock";
    if (j.fragile)
        c.about += "    Fragile";
    c.all = {{j.brief, Say::Tell, Shot::Them, {{"I will do it.", -1, "", true}, {"Not now.", -1, "", false}}, 0}};
    return c;
}
/// Tonight, from the start. What you own stays where it is until you come back from it.
void Game::firstNight() {
    home();
    Career mine;
    mine.quality = me.quality, mine.volume = me.volume, mine.automatic = me.automatic;
    mine.fullscreen = me.fullscreen, mine.radio = me.radio, mine.station = me.station;
    kept = std::move(me);
    me = std::move(mine);
    refit();
    pockets(false);
    drive();
    sky.time = me.sky = 0; // the evening everything begins
    sky.held = .34f;       // and it rains on it, lightly
    sky.rain = sky.held, sky.wet = .8f, sky.cloud = .5f;
    const Place& p = *work.place("garage");
    const V3 out{-std::sin(p.face), 0, -std::cos(p.face)};
    const Road& r = world.roads[size_t(p.road.road)];
    // The car at the kerb a few steps off, looking down the street
    const RoadPoint* q = &r.at(p.road.i);
    for (int i = -14; i <= 14; ++i)
        if (const RoadPoint& a = r.at(p.road.i + i); len(a.p - p.door) < len(q->p - p.door))
            q = &a;
    const float s = dot(p.door - q->p, q->right) > 0 ? 1.f : -1.f;
    const V3 ahead = q->dir * -s;
    car.place(world, q->p + q->right * (s * (r.half - 1.15f)) + ahead * 3.4f, ahead);
    foot.stand(p.door + out * 1.12f, std::atan2(out.x, out.z)); // facing her
    foot.pitch = -.05f;
    talk.them = p.door;
    talk.idle = Say::Fold;
    first = {Night::Beat::Arrive, 0};
}
void Game::tonight(float dt) {
    talk.step(dt);
    // Your own side of it: you hold out a hand for what is given, and listen to the rest
    const Say mine = !talk.on()                    ? Say::None
                     : talk.mine()                 ? Say::Tell
                     : talk.now().how == Say::Give ? Say::Take
                                                   : Say::Listen;
    foot.folk.me().speaks(mine, talk.mine() ? talk.voice() : 0, dt);
    if (first.on())
        first.age += dt;
    if (first.beat == Night::Beat::Arrive && first.age >= Night::kArrive) {
        first = {Night::Beat::Keys, 0};
        talk.begin(keys(), work.place("garage")->door);
    }
    if (first.beat == Night::Beat::Errand && !work.now) // done or not, the town is open
        first = {};
    if (work.offer && !talk.on() && talk.end == Talk::End::None)
        talk.begin(asking(*work.offer), work.stands(*work.offer));
    if (talk.end == Talk::End::None)
        return;
    const Talk::End how = std::exchange(talk.end, Talk::End::None);
    for (const std::string& k : talk.kept)
        ++me.said[k];
    talk.kept.clear();
    ++me.said[talk.chat.id];
    if (work.offer)
        accept(how == Talk::End::Yes);
    if (first.beat == Night::Beat::Keys) { // agreed, whatever you said to it
        first = {Night::Beat::Errand, 0};
        for (const Job& j : jobs())
            if (std::string(j.id) == "spare-parts")
                work.offer = &j;
        accept(true);
    }
}
