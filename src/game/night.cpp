// What people say. Funny because of who they are; the thing itself is serious.
#include "game/night.hpp"

#include "game/game.hpp"

#include <set>
#include <utility>
Chat keys() {
    using S = Say;
    using V = Shot;
    Chat c{.id = "keys", .who = "Mama Wanjiru", .about = "", .look = 1, .all = {}, .parting = "", .sure = true};
    c.parting = "It's the big gate at Gikomba! And put your lights on!";
    c.all = {
        /* 0 */ {"There you are. Come under here, you're getting wet for no reason.", S::Fold, V::Both, {}, 0},
        /* 1 */
        {"Your aunt left her car with me nine days ago. She told me it was just for the weekend.",
         S::Tell,
         V::Them,
         {},
         0},
        /* 2 */
        {"It's been sitting in the middle of my garage since then, and I've been walking around it with hot tea.",
         S::Shrug,
         V::Them,
         {},
         0},
        /* 3 */
        {"Anyway, she said I should give you these when you show up. So here, take them.", S::Give, V::Hands, {}, 0},
        /* 4 */
        {"She also told me you know how to drive. I really hope she was being honest with me.",
         S::Hips,
         V::Close,
         {{"Where did she go?", 5, "asked-where", false},
          {"I know how to drive.", 8, "can-drive", false},
          {"Is something wrong with the car?", 10, "asked-car", false}},
         0},
        /* 5 */
        {"I don't know. I asked her, and she said she would call me when she got there.", S::Fold, V::Them, {}, 0},
        /* 6 */
        {"She had one small bag, and she left without a jacket. It was already raining that day too.",
         S::Rest,
         V::Close,
         {},
         0},
        /* 7 */
        {"She hasn't called yet. I'm sure she's fine, so please don't start worrying.", S::Tell, V::Close, {}, 5},
        /* 8 */
        {"Good, because that car is not very kind to people who are still learning.", S::Laugh, V::Them, {}, 0},
        /* 9 */
        {"Your aunt cried the first week she had it. Please don't tell her I told you that.", S::Tell, V::Close, {}, 3},
        /* 10 */
        {"Nothing that will stop it from moving. It's just old, and second gear is a bit stubborn.",
         S::Point,
         V::Car,
         {},
         0},
        /* 11 */
        {"If you hear a noise when it changes, don't worry. It has been making that noise since before you were born.",
         S::Laugh,
         V::Car,
         {},
         0},
        /* 12 */
        {"Now, I need a small favour. Your family has been using my garage for free, so you can't really say no.",
         S::Hips,
         V::Both,
         {},
         0},
        /* 13 */
        {"There's a gearbox waiting for me at Gikomba Depot. I've paid for it, and the customer has called me four "
         "times today.",
         S::Point,
         V::Them,
         {{"Okay, I'll go and get it.", 18, "", false},
          {"How much are you paying me?", 14, "asked-pay", false},
          {"What if I say no?", 16, "asked-no", false}},
         0},
        /* 14 */ {"Straight to the money! You and your aunt are exactly the same.", S::Laugh, V::Close, {}, 0},
        /* 15 */
        {"Four thousand five hundred. And I'm only giving you that much because it's raining.",
         S::Tell,
         V::Them,
         {},
         3},
        /* 16 */
        {"Then I'll give the customer your number, and you can explain to her why she's taking a matatu to work.",
         S::Fold,
         V::Close,
         {},
         0},
        /* 17 */
        {"Come on, it's not that far. I'll give you four thousand five hundred for it.", S::Shrug, V::Them, {}, 0},
        /* 18 */
        {"I was just about to make some tea. How long do you think you'll take?",
         S::Tell,
         V::Them,
         {{"I'll go slowly, the road is wet.", 19, "going-slow", false},
          {"I'll be back before it gets cold.", 20, "before-tea", false}},
         0},
        /* 19 */
        {"Thank you. That's what I wanted to hear. It's the big gate at Gikomba, you can't miss it.",
         S::Rest,
         V::Wide,
         {},
         -1},
        /* 20 */
        {"Okay, I'm pouring it now. If it's still hot when you're back I'll add a thousand. If it's cold, I'm taking "
         "one off.",
         S::Laugh,
         V::Wide,
         {},
         -1},
    };
    return c;
}
Chat pulled() {
    using S = Say;
    using V = Shot;
    Chat c{.id = "pulled", .who = "Wanjiku", .about = "", .look = 8, .all = {}, .parting = "", .sure = false};
    c.parting = "Okay, so we're not talking! That's fine!";
    c.rolling = true;
    c.all = {
        /* 0 */ {"Hey! I know that car! I thought it didn't move anymore!", S::Laugh, V::Them, {}, 0},
        /* 1 */
        {"Wait, you're not her. Who are you, and why are you driving so slowly?",
         S::Tell,
         V::Them,
         {{"It's my aunt's. She left it for me.", 2, "told-wanjiku", false},
          {"I'm carrying a gearbox.", 3, "", false},
          {"I'm not driving slowly.", 4, "", false}},
         0},
        /* 2 */
        {"Oh, so it's you! She used to race me on this road, and she never let me win. Not even on my birthday.",
         S::Laugh,
         V::Them,
         {},
         3},
        /* 3 */ {"In that small car? Okay, now I feel bad for it.", S::Laugh, V::Them, {}, 2},
        /* 4 */
        {"A man with a handcart just passed you, and he was looking at his phone.", S::Laugh, V::Them, {}, 0},
        /* 5 */
        {"I'm also going to Mama Wanjiru's. First one there wins, and the loser buys chapati. Do you want to?",
         S::Tell,
         V::Them,
         {{"Okay, let's go!", -1, "raced-wanjiku", true}, {"Not tonight, I have to be careful.", 6, "", false}},
         0},
        /* 6 */
        {"That's okay, somebody has to be the responsible one. I'll see you around!", S::Rest, V::Them, {}, -1},
    };
    return c;
}
Chat after(bool won) {
    Chat c{.id = "after", .who = "Wanjiku", .about = "", .look = 8, .all = {}, .parting = "", .sure = true};
    c.rolling = true;
    if (won)
        c.all = {{"How? That car is older than me!", Say::Laugh, Shot::Them, {}, 0},
                 {"Fine, I'm leaving money for your chapati inside. Go before I ask for another one.",
                  Say::Tell,
                  Shot::Them,
                  {},
                  -1}};
    else
        c.all = {{"You made it! I was about to come and look for you.", Say::Laugh, Shot::Them, {}, 0},
                 {"It's two chapatis, and I want them soft. We'll go again when you've learned that car.",
                  Say::Tell,
                  Shot::Them,
                  {},
                  -1}};
    return c;
}
/// The way back with the gearbox. Somebody knows the car, and she would like to know who is in it.
void Game::company(float dt) {
    if (first.beat != Night::Beat::Errand || !work.now || !work.loaded)
        return;
    const Place* p = work.goal();
    if (first.met == Met::Nobody) {
        first.road += !foot.out() && car.speed() > 7 ? dt : 0;
        first.side += dt; // tried twice a second, and only while there is road enough left to talk and to race on
        if (first.road > 3 && first.side > .5f && !foot.out() && guide.on() && guide.left > 750 && !rivalry.them) {
            first.side = 0;
            if (rivalry.join(world, car, me, p->road, p->name))
                first.met = Met::Talking;
        }
        return;
    }
    const float gap = rivalry.them ? len(rivalry.them->car.pos - car.pos) : 1e9f;
    if (rivalry.them && talk.on() && talk.chat.rolling)
        talk.them = rivalry.them->car.pos;
    if (first.met == Met::Talking) {
        if (rivalry.state != Rivalry::State::Beside) { // you turned off, or got out
            first.met = talk.no ? Met::Refused : Met::Ignored;
            talk.stop(talk.no ? Talk::End::Said : Talk::End::Walked);
        } else if (!talk.on() && talk.end == Talk::End::None) { // and once it has ended, it has ended
            first.side = gap < 10 ? first.side + dt : 0;
            if (first.side > .6f)
                talk.begin(pulled(), rivalry.them->car.pos);
        } else if (talk.quiet > 11 || gap > 55) // no answer is an answer
            talk.stop(talk.no ? Talk::End::Said : Talk::End::Walked);
    } else if (first.met == Met::Racing && !rivalry.on()) {
        first.met = rivalry.news == Rivalry::News::Won ? Met::Won : Met::Lost;
        me.money = std::max(0L, me.money + (first.met == Met::Won ? 200 : -200));
        if (gap < 70)
            talk.begin(after(first.met == Met::Won), rivalry.them->car.pos);
    }
}
Chat brought(Tea tea, Met met) {
    using S = Say;
    using V = Shot;
    Chat c{.id = "brought", .who = "Mama Wanjiru", .about = "", .look = 1, .all = {}, .parting = "", .sure = true};
    c.parting = "And check that radio for me! It's behind the shops!";
    if (tea == Tea::Hot)
        c.all = {{"Wait, you're already back? I've only had two sips of this tea!", S::Laugh, V::Both, {}, 0},
                 {"Okay, I said what I said. There's an extra thousand in there for you.", S::Tell, V::Them, {}, 0}};
    else if (tea == Tea::Cold)
        c.all = {{"I finished the tea a while ago, and the last part was cold.", S::Fold, V::Both, {}, 0},
                 {"I'm keeping the thousand, because we agreed. Next time just tell me you'll take your time.",
                  S::Tell,
                  V::Close,
                  {},
                  0}};
    else
        c.all = {
            {"You're back, and you're both still in one piece. Thank you for not rushing.", S::Rest, V::Both, {}, 0}};
    c.all.push_back(
        {"Let me see it. Yes, this is the right one, and all the teeth are still there.", S::Point, V::Them, {}, 0});
    if (met == Met::Won)
        c.all.push_back(
            {"I could hear you two from all the way down the road. Wanjiku is going to say you cheated, you know.",
             S::Laugh,
             V::Close,
             {},
             0});
    else if (met == Met::Lost)
        c.all.push_back({"Wanjiku was here before you. She was laughing, and she told me you owe her chapati.",
                         S::Laugh,
                         V::Close,
                         {},
                         0});
    else if (met == Met::Refused)
        c.all.push_back({"Wanjiku told me you said no to a race. Nobody ever says no to her. I like that.",
                         S::Tell,
                         V::Close,
                         {},
                         0});
    else if (met == Met::Ignored)
        c.all.push_back({"Wanjiku says you drove off while she was still talking. I'll be hearing about it all week.",
                         S::Shrug,
                         V::Close,
                         {},
                         0});
    c.all.push_back(
        {"I'll call the customer before she calls me again. But before you go up to sleep, one small thing.",
         S::Tell,
         V::Close,
         {},
         0});
    c.all.push_back(
        {"The radio in that car keeps breaking up behind the shops. It only does it there, and it's driving "
         "me crazy.",
         S::Shrug,
         V::Car,
         {},
         0});
    c.all.push_back(
        {"Go there, listen for where it's loudest, and see what's doing it. You might have to get out and walk.",
         S::Point,
         V::Wide,
         {},
         -1});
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
    c.all = {{j.brief,
              Say::Tell,
              Shot::Them,
              {{"Okay, I'll do it.", -1, "", true}, {"Not right now, sorry.", -1, "", false}},
              0}};
    return c;
}
/// Tonight, from the start. What you own stays where it is until you come back from it.
void Game::firstNight(bool tape) {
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
    car.place(world, world.bay.at(kLane, 1.2f), world.bay.z);   // inside, where it has stood for nine days
    foot.stand(p.door + out * 1.12f, std::atan2(out.x, out.z)); // facing her
    foot.pitch = -.05f;
    talk.them = p.door;
    talk.idle = Say::Fold;
    first = {Night::Beat::Arrive, 0};
    if (tape) { // or from the best of it: at the wheel, a few streets from the back of the shops
        first = {Night::Beat::Crackle, 0};
        const V3 shops = tapes.all[0].at;
        const RoadPoint& q = world.at(world.nearest(mix(p.door, shops, .6f).x, mix(p.door, shops, .6f).z, 400));
        const float way = dot(shops - q.p, q.dir) < 0 ? -1.f : 1.f;
        car.place(world, q.p - q.right * (way * 2), q.dir * way);
        foot.reset();
        if (const Spot s = world.nearest(shops.x, shops.z, 200); s.road >= 0)
            guide.to(at(), facing(), world.at(s).p, "the back of the shops");
    }
}
/// From here there is nothing to do and nowhere to be. It stops raining, the last matatus go home, and a song plays.
bool Game::load() {
    if (mode != Mode::Drive || first.beat != Night::Beat::Deck || foot.out() || held())
        return false;
    first = {Night::Beat::Tape, 0};
    first.left = Night::kTape;
    traffic.density = .12f;
    sky.held = 0;
    return true;
}
/// Told again, it leaves your own life alone. The first time it is the beginning of it, and from here on it is saved.
void Game::opened() {
    first = {};
    traffic.density = 1;
    sky.held = -1;
    if (kept && kept->fresh())
        kept.reset();
}
/// The song is over: back to the garage, which is where you sleep.
void Game::homeward(float dt) {
    using Beat = Night::Beat;
    const Place& p = *work.place("garage");
    if (first.beat == Beat::Tape && (first.left -= dt) <= 0) {
        first = {Beat::Home, 0};
        traffic.density = .25f;
    }
    if (first.beat == Beat::Home) {
        if (!guide.on() && len(p.door - at()) > 60)
            guide.to(at(), facing(), p.door, p.name);
        if (foot.out() && foot.steady() && foot.leaf <= 0 && car.speed() < .5f && world.bay.in(car.pos)) {
            first = {Beat::Still, 0};
            guide.clear();
        }
    }
    if (first.beat == Beat::Still) {
        if (!foot.out())
            first = {Beat::Home, 0};
        else if (first.age < Night::kStir) {
            if (len(at() - car.pos) > 14)
                first.age = 0; // it waits until you are there
        } else if (first.ended <= 0) {
            const V3 to = car.pos - at();
            foot.folk.me().face = foot.yaw = std::atan2(-to.x, -to.z); // you turn round to it
            if (first.age > Night::kStir + Night::kDark + Night::kLasts)
                first.ended = first.age, ++me.said["heard-car"];
        } else if (first.age > first.ended + Night::kAfter)
            first = {Beat::Page, 0};
    }
    if (first.beat == Beat::Page && first.read) { // and the town is open
        opened();
        point();
        if (lead) // the first time, the way there as well
            guide.to(at(), facing(), work.place(lead->from)->door, work.place(lead->from)->name);
    }
}
std::vector<std::string> page(const Career& me) {
    auto did = [&](const char* what) { return me.said.contains(what); };
    std::vector<std::string> all;
    all.push_back(did("asked-where")
                      ? "Mama Wanjiru gave me the keys. She doesn't know where my aunt is, and she hasn't called."
                      : "Mama Wanjiru gave me the keys. My aunt left the car with her nine days ago.");
    all.push_back(did("tea-hot")    ? "I got the gearbox back before the tea was cold, so she added a thousand."
                  : did("tea-cold") ? "The tea was cold when I got back with the gearbox, and she took off a thousand."
                                    : "I went to get a gearbox for her in the rain, and she paid me for it.");
    if (did("met-won"))
        all.push_back("I met Wanjiku on the way back. We raced and I won, so she's paying for the chapati.");
    else if (did("met-lost"))
        all.push_back("I met Wanjiku on the way back. She won, and I owe her two chapatis. Soft ones.");
    else if (did("met-refused"))
        all.push_back("I met Wanjiku on the way back. She wanted to race, and I told her not tonight.");
    else if (did("met-ignored"))
        all.push_back("Somebody pulled up next to me and she knew this car. I should have talked to her.");
    all.push_back("I found a tape behind the shops. It says Usiku Mwema on it, and it still plays.");
    all.push_back("When I had parked, the light in the garage went out. Then the car's lights came on, and the radio.");
    all.push_back(
        "The engine was off, and I had the keys and the tape in my pocket. It stopped in the middle of the song.");
    return all;
}
void Game::tonight(float dt) {
    talk.step(dt);
    company(dt);
    keeper();
    // Your own side of it: you hold out a hand for what is given, and listen to the rest
    const Say mine = !talk.on() || talk.chat.rolling ? Say::None
                     : talk.mine()                   ? Say::Tell
                     : talk.now().how == Say::Give   ? Say::Take
                                                     : Say::Listen;
    foot.folk.me().speaks(mine, talk.mine() ? talk.voice() : 0, dt);
    if (first.on())
        first.age += dt;
    if (first.beat == Night::Beat::Arrive && first.age >= Night::kArrive) {
        first = {Night::Beat::Keys, 0};
        talk.begin(keys(), work.place("garage")->door);
    }
    if (first.tea > 0)
        first.waited += dt;
    if (first.beat == Night::Beat::Errand && !work.now) {
        if (work.end == Work::End::Done) { // she has something to say about it, and about the tea
            const Tea tea = first.cup();
            if (first.met == Met::Racing) // left the car and walked the last of it
                first.met = rivalry.mine < rivalry.theirs ? Met::Won : Met::Lost;
            const Met met = first.met;
            if (tea != Tea::None)
                ++me.said[tea == Tea::Hot ? "tea-hot" : "tea-cold"];
            static const char* const how[] = {"",         "met-ignored", "met-ignored", "met-won",
                                              "met-lost", "met-refused", "met-ignored"};
            if (met != Met::Nobody)
                ++me.said[how[size_t(met)]];
            rivalry.clear();
            me.money += tea == Tea::Hot ? 1000 : tea == Tea::Cold ? -1000 : 0;
            first = {Night::Beat::Brought, 0};
            talk.begin(brought(tea, met), work.place("garage")->door);
        } else
            opened(), rivalry.clear(); // it came to nothing, and the town is open all the same
    }
    if (first.beat == Night::Beat::Crackle && me.tapes.contains(tapes.all[0].id) && me.tapes.at(tapes.all[0].id) == 2) {
        first = {Night::Beat::Deck, 0}; // found: the car has a player in it
        guide.clear();
    }
    homeward(dt);
    if (work.offer && !talk.on() && talk.end == Talk::End::None)
        talk.begin(asking(*work.offer), work.stands(*work.offer));
    if (talk.end == Talk::End::None)
        return;
    const Talk::End how = std::exchange(talk.end, Talk::End::None);
    for (const std::string& k : talk.kept)
        ++me.said[k];
    const std::set<std::string> asked(talk.kept.begin(), talk.kept.end());
    talk.kept.clear();
    ++me.said[talk.chat.id];
    if (work.offer)
        accept(how == Talk::End::Yes);
    yard = yard || asked.contains("hers-car");
    if (asked.contains("hers-work"))
        work.offer = usual(me);
    if (talk.chat.id == "pulled" && first.met == Met::Talking) {
        first.met = how == Talk::End::Yes ? Met::Racing : how == Talk::End::Said ? Met::Refused : Met::Ignored;
        how == Talk::End::Yes ? rivalry.dare() : rivalry.part();
    }
    if (first.beat == Night::Beat::Brought) { // the radio, then: somewhere behind the shops
        first = {Night::Beat::Crackle, 0};
        const Tape& t = tapes.all[0];
        const Spot s = world.nearest(t.at.x, t.at.z, 200);
        if (s.road >= 0)
            guide.to(at(), facing(), world.at(s).p, "the back of the shops");
    }
    if (first.beat == Night::Beat::Keys) { // agreed, whatever you said to it
        first = {Night::Beat::Errand, 0};
        for (const Job& j : jobs())
            if (std::string(j.id) == "spare-parts")
                work.offer = &j;
        accept(true);
        if (me.said.contains("before-tea")) // there and back at a good pace, and a minute on foot
            first.tea = 2 * guide.route.length() / (50 / 3.6f) + 60;
    }
}
