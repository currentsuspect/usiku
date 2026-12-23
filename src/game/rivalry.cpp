#include "game/rivalry.hpp"

#include "game/police.hpp"
#include "sim/traffic.hpp"
const std::vector<Driver>& drivers() {
    static const std::vector<Driver> all = {
        {"wanjiku",
         "Wanjiku",
         "Downtown Jiji",
         "Learned to drive in her uncle's matatu, at rush hour.",
         0,
         0,
         640,
         2.5f,
         1,
         0,
         .56f,
         1500,
         Part::Tyres,
         {"Hey, I know that car! Your aunt used to race me in it. Do you want to try?",
          "Okay, last time I had a bad tyre. Let's go again.", "This is the last one, I actually have work tomorrow."},
         {"I told you it's two chapatis. Come, let me win the next two as well.",
          "Are you still thinking about last time? Let's go again, you'll feel better.",
          "You're getting closer! I had to actually look in my mirror. One more?"},
         {"I finished work early. Do you want to race to wherever this road goes?",
          "My uncle says I should stop racing you, so let's do it quickly.",
          "I washed the car today, so please don't follow me too closely."},
         {"Okay, okay, you got me. Go before I change my mind.",
          "Again? I'm checking your engine next time, I'm serious."},
         {"That was fun! Don't worry, I won't tell your aunt.", "I waited for you a little bit. Did you see?",
          "You took that last corner like my grandmother, and she's a very good driver."},
         "Take my spare tyres. You'll need them for the others, trust me."},
        {"baraka",
         "Baraka",
         "Gikomba",
         "Sells engines by day. Tests them by night.",
         -600,
         560,
         520,
         .9f,
         2,
         2,
         .62f,
         3000,
         Part::Engine,
         {"I built this whole car from things people threw away.", "I changed a few things since last time. Come on.",
          "I put a new engine in last night. I haven't even slept."},
         {"You're back. Did you buy something for that engine, or are we doing the same thing again?",
          "I was just telling somebody about you. Come, let's go one more time.",
          "If you beat me I'll check your spark plugs for free."},
         {"I have a new one on the bench and I need somebody to test it against.",
          "Business is slow tonight. Let's go.", "I sold my good engine this morning, so this could be your night."},
         {"I should have charged you for that one.", "Okay, that wasn't luck. What did you put in there?"},
         {"Come by my stall. We'll find you a better engine.", "I could hear yours struggling from in front.",
          "That was close, but close doesn't pay for parts."},
         "This one came off a lorry. You can have it."},
        {"neema",
         "Neema",
         "Majani Highlands",
         "Drives the tea to the factory before the sun is up.",
         760,
         -3000,
         1500,
         1.7f,
         3,
         3,
         .68f,
         5000,
         Part::Suspension,
         {"The road is really wet up here. Are you sure?",
          "Last time you were braking too early. Do you want to try again?",
          "I drive this road every morning. Let's see what you learned."},
         {"The road is a bit drier today. That should help you.",
          "You came all the way back up here? Okay, let's do it properly.",
          "Follow my lights this time, and brake when I brake."},
         {"I have one more load at four. We have time.", "The mist is coming down, so let's go before it does.",
          "My brother didn't believe you beat me. He's watching from the shop."},
         {"You're starting to know my hills. That was good.",
          "I even knew that corner was coming, and you still got past me."},
         {"Be careful on your way down, the tea lorries are out.",
          "You were good until the bend with the big tree. Everybody has trouble there.",
          "You drove well. I've just been doing it for longer."},
         "Take these springs. They were made for this road."},
        {"farouk",
         "Farouk",
         "The Coast",
         "Says he has never been late for a boat.",
         3700,
         700,
         1200,
         4.3f,
         4,
         3,
         .71f,
         8000,
         Part::Brakes,
         {"Whoever gets there last is buying the food.", "I wasn't ready last time. Let's do it properly.",
          "One more, I still have some time before I'm needed at home."},
         {"You still owe me a plate of fish from last time. Do you want to make it two?",
          "The boat is late today, so I have time to beat you again.",
          "Come on, the wind is behind us. Maybe it helps you more than me."},
         {"My wife says hello. She also says I should let you win, but I can't.",
          "I found a new place that does very good pilau. Loser pays.", "One race, and then I really have to go home."},
         {"Fine, you win. I'm paying for the food.", "Okay, order whatever you want. Not the lobster."},
         {"You're not from the coast, are you? I could tell.", "I'm ordering the big fish, just so you know.",
          "You turned too late at the end there. The sea was distracting you, right?"},
         "Take my brakes. You'll want good ones this close to the water."},
        {"zawadi",
         "Zawadi",
         "The Escarpment",
         "Goes down the wall of the valley with the lights off.",
         -2000,
         -100,
         1500,
         5.3f,
         5,
         4,
         .75f,
         12000,
         Part::Gearbox,
         {"Just so you know, it's a very long way down.", "You didn't look scared last time. I want to fix that.",
          "Do you want to try it with the lights off?"},
         {"So you did get to the bottom. I was starting to wonder.",
          "Let's go again. This time, try not to look at the drop.",
          "I'll give you a tip: the third bend is tighter than it looks."},
         {"It's a clear night. You can see the whole valley, if you have time to look.",
          "Nobody else wants to come down with me anymore. Only you.",
          "I changed my brakes, so I'm going to use them less."},
         {"Nobody has ever stayed with me the whole way down.",
          "I looked in the mirror and you were still there. That was scary."},
         {"I'll be waiting for you at the bottom!",
          "You were braking the whole way down. I could see the red on the rocks.",
          "You're still in one piece, so I'd say that went well."},
         "This is my old gearbox. It's been through a lot, but it works."},
        {"juma",
         "Juma",
         "Jangwa",
         "There is nothing out here, so he drives through it.",
         -4300,
         1300,
         1500,
         .3f,
         6,
         5,
         .79f,
         20000,
         Part::Turbo,
         {"Wait, you drove all the way out here just to race me?", "You came back! Nobody ever comes back out here.",
          "One more, before the wind covers the road with sand."},
         {"You got sand in your engine last time, I heard it. Did you clean it out?",
          "I've been practising. There's nothing else to do here.",
          "I can see you coming from ten kilometres away, so I've been getting ready."},
         {"I kept some cold water for you. Race first, then water.",
          "I drew a new line in the sand for us and everything.",
          "A camel is sleeping on the road further on. We go around it."},
         {"That was the most fun I've had in months.", "I'm going to be thinking about that one all week."},
         {"Drink some water before you drive home, okay?",
          "The trick is to stop fighting the sand. Just let the car swim.",
          "You did well. Most people turn back at the salt."},
         "Take my turbo. It's a bit too loud for out here anyway."},
    };
    return all;
}
float Rivalry::random() {
    seed = seed * 1664525u + 1013904223u;
    return float(seed >> 8) / 16777216.f;
}
void Rivalry::clear() {
    them.reset();
    who = nullptr;
    goal.clear();
    state = State::None;
    mine = theirs = 1e9f;
    wait = 20 + 25 * random();
}
/// Her own car, tuned to be a match for yours: nobody is proud of beating a car half as strong.
static CarSpec like(const CarSpec& yours, float edge) {
    CarSpec s = factory(Model::Chiriku);
    const float k = edge * yours.torque / yours.mass * s.mass / s.torque;
    s.torque *= k;
    s.final = yours.final * s.radius / yours.radius;
    s.redline = yours.redline;
    s.muF = std::max(s.muF, yours.muF), s.muR = std::max(s.muR, yours.muR);
    return s;
}
bool Rivalry::appear(const World& world, const Car& player, const Career& me) {
    const Driver* near = nullptr;
    float best = 1;
    for (const Driver& d : drivers()) { // whose ground is this? Gikomba lies inside the city, so the closest claim wins
        const float in = std::hypot(player.pos.x - d.x, player.pos.z - d.z) / d.reach;
        if (in < best && me.level() >= d.level)
            best = in, near = &d;
    }
    if (!near)
        return false;
    RoadPoint p;
    float half = 0;
    if (!Police::corner(world, player.pos, player.pos, player.fwd(), 130, 260, [this] { return random(); }, p, half))
        return false;
    who = near;
    friendly = false;
    them = std::make_unique<Rival>();
    them->name = near->name;
    them->hue = near->hue;
    const auto had = me.rivals.find(near->id);
    const int wins = had == me.rivals.end() ? 0 : had->second;
    them->model = me.mine().model; // nobody is proud of beating a car half as strong
    them->car.s = built(them->model, every(std::min(kTop, near->parts + std::min(wins, kEnough) / 2)));
    if (near == &drivers()[0]) // everybody knows what she drives
        them->model = Model::Chiriku, them->car.s = like(them->car.s, 1);
    them->driver.push = near->push;
    const float side = dot(p.dir, player.pos - p.p) > 0 ? 1.f : -1.f; // coming your way
    them->car.place(world, p.p - p.right * (side * half * .5f), p.dir * side);
    them->car.vel = p.dir * (side * 9.f);
    way = Route{};
    plan = gone = stuck = shy = 0;
    settled = false;
    state = State::Cruising;
    news = News::Seen;
    last = who;
    since = 0;
    return true;
}
const Driver* Rivalry::asking(const Car& player, bool afoot, bool busy) const {
    return state == State::Cruising && !afoot && !busy && shy <= 0 && settled &&
                   dot(them->car.fwd(), player.fwd()) > .2f && len(them->car.pos - player.pos) < kBeside
               ? who
               : nullptr;
}
bool Rivalry::accept(const World& world, const std::vector<Place>& spots, const Career& me) {
    if (state != State::Cruising || me.money < who->stake)
        return false;
    const Car& c = them->car;
    Spot from;
    float along = -1; // on a crossing the nearest road may be the one you are only passing over
    for (float d : {0.f, 8.f, 16.f}) {
        const V3 q = c.pos + c.fwd() * d;
        if (const Spot s = world.nearest(q.x, q.z, 90); s.road >= 0)
            if (const float a = std::fabs(dot(world.at(s).dir, c.fwd())); a > along + .05f)
                along = a, from = s;
    }
    if (from.road < 0)
        return false;
    const Road& road = world.roads[size_t(from.road)];
    const int n = int(road.p.size()), sign = dot(world.at(from).dir, c.fwd()) >= 0 ? 1 : -1;
    // It starts the way you are both facing. Usually a few metres on is enough to settle that; when everything lies
    // behind, the way leads on past a crossing or two and round the block.
    constexpr int kOn[] = {14, 45, 90, 180};
    auto onward = [&](int step, Spot to) {
        std::vector<Spot> lead;
        for (int k = 0; k <= step; ++k) {
            const int i = from.i + k * sign;
            if (!road.loop && (i < 0 || i >= n))
                break;
            lead.push_back({from.road, ((i % n) + n) % n, 0});
        }
        std::vector<Spot> s = world.path(lead.back(), to);
        for (size_t k = 1; k < std::min<size_t>(s.size(), 8); ++k)
            for (size_t l = 0; l + 1 < lead.size(); ++l)
                if (s[k].road == from.road && s[k].i == lead[l].i)
                    return std::vector<Spot>{}; // straight back again
        if (s.size() > 1)
            s.insert(s.begin(), lead.begin(), lead.end() - 1);
        return s;
    };
    std::vector<Spot> line;
    float best = -1e9f;
    for (int step : kOn) {
        for (const Place& p : spots) {
            const float gap = std::hypot(p.door.x - c.pos.x, p.door.z - c.pos.z);
            if (p.road.road < 0 || gap < 420 || gap > 3200)
                continue;
            std::vector<Spot> s = onward(step, p.road);
            const float score = random() - std::fabs(float(s.size()) - 700) / 900;
            if (s.size() < 500 || s.size() > 2400 || score <= best)
                continue;
            best = score;
            goal = p.name;
            line = std::move(s);
        }
        if (!line.empty())
            break;
    }
    if (line.empty()) { // no place worth the name ahead, as so often in the country: then to a point a good way along
        for (int i = from.i; int(line.size()) < 800 && (road.loop || (i >= 0 && i < n)); i += sign)
            line.push_back({from.road, ((i % n) + n) % n, 0});
        for (int attempt = 0; line.size() < 300 && attempt < 24; ++attempt) { // the road stops short: on along another
            const float a = random() * 6.2831853f, far = 700 + 900 * random();
            const Spot to = world.nearest(c.pos.x + std::cos(a) * far, c.pos.z + std::sin(a) * far, 250);
            if (to.road < 0 || to.road == from.road)
                continue;
            if (std::vector<Spot> s = onward(kOn[attempt % 4], to); s.size() >= 300 && s.size() <= 1600)
                line = std::move(s);
        }
        if (line.size() < 300) {
            shy = 8; // not here, then: a little further on
            return false;
        }
        const Road& last = world.roads[size_t(line.back().road)];
        const V3 end = world.at(line.back()).p;
        goal = last.name.empty() ? std::string(world.placeName(end.x, end.z)) : "the far end of " + last.name;
    }
    way = Route(world, line, false);
    state = State::Count;
    left = kCount;
    at = -1;
    away = 0;
    stuck = 0;
    them->driver = Autopilot{.push = who->push};
    mine = theirs = gained = way.length();
    return true;
}
std::string greets(const Driver& d, const Career& me) {
    auto count = [](const std::map<std::string, int>& of, const std::string& id) {
        const auto it = of.find(id);
        return it == of.end() ? 0 : it->second;
    };
    const std::string id = d.id;
    const int won = count(me.rivals, id), lost = count(me.said, "lost-" + id), last = count(me.said, "last-" + id);
    if (last == 2) // they won the last one, and have not forgotten it
        return d.again[size_t(std::max(0, lost - 1) % 3)];
    if (won >= Rivalry::kEnough)
        return d.ever[size_t(won % 3)];
    if (id == "wanjiku" && !won && !last && count(me.said, "pulled")) // the night with the gearbox
        return "It's you again! You never raced me that night with the gearbox. Do you have time now?";
    return d.hail[size_t(std::max(won, last ? 1 : 0))];
}
void remember(const Driver& d, Career& me, bool won) {
    const std::string id = d.id;
    me.said["last-" + id] = won ? 1 : 2;
    if (!won)
        me.said["lost-" + id] = std::min(9999, me.said["lost-" + id] + 1);
}
bool Rivalry::join(const World& world, const Car& player, const Career& me, Spot to, std::string name) {
    const Spot s = player.here;
    if (them || s.road < 0 || to.road < 0 || std::fabs(s.lateral) > 8)
        return false;
    const Road& r = world.roads[size_t(s.road)];
    const int n = int(r.p.size()), sign = dot(world.at(s).dir, player.fwd()) > 0 ? 1 : -1;
    Spot from = s; // behind you, where nobody is looking
    float back = 0;
    for (int k = 1; k < 60 && back < 60; ++k) {
        const int i = s.i - k * sign;
        if (!r.loop && (i < 0 || i >= n))
            break;
        from.i = ((i % n) + n) % n;
        back = len(world.at(from).p - player.pos);
    }
    if (back < 38)
        return false;
    Route line(world, world.path(from, to), false);
    float off = 0;
    if (line.p.size() < 100 || line.nearest(player.pos, 0, &off) <= 0 || std::fabs(off) > 8 ||
        dot(line.at(4).dir, player.fwd()) < .5f)
        return false; // her way there is not yours
    way = std::move(line);
    goal = std::move(name);
    who = &drivers()[0];
    them = std::make_unique<Rival>();
    them->name = who->name, them->hue = who->hue;
    them->model = Model::Chiriku;
    them->car.s = like(built(me.mine().model, me.mine().parts), 1);
    const RoadPoint& p = way.at(0);
    them->car.place(world, p.p - p.right * (way.width(0) * .4f), p.dir);
    them->car.vel = p.dir * std::max(12.f, player.speed() + 6);
    friendly = true;
    state = State::Beside;
    plan = gone = stuck = shy = lost = 0;
    mine = theirs = gained = 1e9f;
    at = -1;
    return true;
}
void Rivalry::dare() {
    if (state != State::Beside)
        return;
    state = State::Count;
    left = kCount;
    away = stuck = 0;
    them->driver = Autopilot{.push = who->push};
    mine = theirs = gained = way.length();
}
void Rivalry::part() {
    if (state != State::Beside)
        return;
    state = State::Cruising;
    way = Route{};
    plan = 0;
    shy = 60;
}
void Rivalry::beside(const Car& player, const std::vector<Mover>& traffic, Keys& k, float dt) {
    Car& car = them->car;
    const V3 f = car.fwd(), d = player.pos - car.pos;
    const float ahead = dot(d, f), v = dot(player.vel, f);
    float off = 0;
    const int here = way.nearest(player.pos, at, &off);
    at = here;
    lost = std::fabs(off) > way.width(here) + 14 || len(d) > 130 ? lost + dt : 0;
    const float room = way.width(std::max(0, them->driver.at)) - 1.1f;
    if (off * lean > room - 2.9f) // no space on that side of you: the other one, if there is more there
        lean = off > 0 ? -1.f : 1.f;
    them->driver.push = .62f;
    them->driver.lane = toward(them->driver.lane, std::clamp(off + lean * 3.1f, -room, room), 3.5f * dt);
    k = them->driver(way, car, dt);
    float bend = 0; // two do not fit round a corner side by side: she drops in behind until it is over
    for (int i = -3; i < 6 + int(v * .9f); ++i)
        bend = std::max(bend, std::fabs(way.at(here + i).curve));
    const float back = 8.5f * smooth(1 / 70.f, 1 / 35.f, bend);
    float want = v + std::clamp((ahead - back) * .55f, -7.f, 17.f);
    if (std::fabs(ahead) < 5 && std::fabs(dot(d, car.right())) < 2.2f) // not enough road for two: she waits behind
        want = std::min(want, v - 3);
    for (const Mover& m : traffic) {
        const V3 to = m.pos - car.pos;
        const float z = dot(to, f);
        if (z > 0 && z < 8 + car.speed() * 1.1f && std::fabs(dot(to, car.right())) < 1.9f)
            want = std::min(want, std::max(0.f, dot(m.vel, f)) + (z - 8) * .4f);
    }
    want = std::max(want, 0.f);
    k.gas &= car.speed() < want;
    k.brake |= car.speed() > want + 1.5f;
    k.hand = false;
    if (want < 1 && car.speed() < 1)
        k = {.hand = true};
}
void Rivalry::finish(Career& me, bool won) {
    last = who;
    since = 0;
    remember(*who, me, won);
    if (friendly) { // nothing changes hands here; what it comes to is the story's to say
        news = won ? News::Won : News::Lost;
        since = 99;
        state = State::Beside;
        return part();
    }
    if (won) {
        const int wins = std::min(99, ++me.rivals[who->id]);
        me.money += who->stake;
        me.rep += 60 + 50L * who->level;
        news = News::Won;
        if (wins == kEnough) { // they have nothing left to prove, and one thing left to give
            news = News::Beaten;
            int& part = me.mine().parts[size_t(who->gift)];
            if (who == &drivers()[0] && !me.owns(Model::Kifaru)) { // yours once, and she has kept it well
                me.cars.push_back({.model = Model::Kifaru});
                me.cars.back().write({Line::What::Given, 1, 0, "Won back from Wanjiku, three races to none."});
            } else if (part < kTop)
                ++part;
            else
                me.money += 4 * who->stake;
        }
    } else {
        me.money = std::max(0L, me.money - who->stake);
        news = News::Lost;
    }
    state = State::Cruising;
    goal.clear();
    way = Route{};
    plan = 0;
    shy = 25; // let them breathe
    mine = theirs = 1e9f;
}
void Rivalry::forfeit(Career& me) {
    if (on())
        finish(me, false);
}
void Rivalry::cruise(const World& world, const Car& player, Keys& k, float dt) {
    plan -= state == State::Cruising ? dt : 0; // once a race is agreed the road is agreed too
    Car& car = them->car;
    const bool there = !way.p.empty() && them->driver.at > int(way.p.size()) - 14;
    if (state == State::Cruising && (plan <= 0 || there || way.p.size() < 12)) {
        plan = 14;
        const float a = random() * 6.2831853f, r = who->reach * (.25f + .5f * random());
        const Spot s = world.nearest(car.pos.x, car.pos.z, 90),
                   to = world.nearest(who->x + r * std::cos(a), who->z + r * std::sin(a), 500);
        if (s.road >= 0 && to.road >= 0)
            if (const std::vector<Spot> line = world.path(s, to); line.size() > 12) {
                way = Route(world, line, false);
                them->driver.at = -1;
                them->driver.wait = 0;
            }
    }
    if (way.p.size() < 12) {
        k = {.brake = car.speed() > .5f, .hand = car.speed() <= .5f};
        return;
    }
    them->driver.push = .42f;
    them->driver.lane = -way.width(std::max(0, them->driver.at)) * .45f;
    k = them->driver(way, car, dt);
    const float ease = len(player.pos - car.pos) < 70 ? 9.f : 14.f; // slows when you come close, to be caught
    k.gas &= car.speed() < ease;
    k.brake |= car.speed() > ease + 2;
}
void Rivalry::step(const World& world, Car& player, bool afoot, bool free, const std::vector<Mover>& traffic,
                   Career& me, float dt) {
    since += dt;
    shy = std::max(0.f, shy - dt);
    if (state == State::None) {
        wait -= dt;
        if (wait > 0 || !free || afoot)
            return;
        wait = appear(world, player, me) ? 40 : 3;
        return;
    }
    Car& car = them->car;
    car.rainGrip = player.rainGrip;
    Keys k;
    const float gap = len(car.pos - player.pos);
    if (state == State::Racing) {
        const int n = int(way.p.size());
        float off = 0;
        // Where you are along it, unless you have found a way of your own: then as the crow flies, and a bit
        const int was = at;
        at = way.nearest(player.pos, at, &off);
        const float crow = len(way.at(n - 1).p - player.pos);
        if (std::fabs(off) > 30 || len(way.at(at).p - player.pos) > 60) {
            at = was;
            mine = crow * 1.2f;
            if (think <= 0) { // look for the road again, all along it
                float near = 60 * 60;
                for (int i = 0; i < n; i += 8)
                    if (const V3 d = way.at(i).p - player.pos; dot(d, d) < near)
                        near = dot(d, d), at = i;
            }
        } else
            mine = float(n - 1 - at) * World::kStep;
        const V3 f = car.fwd(), side = car.right();
        const float lead = mine - theirs; // metres they are in front
        them->driver.push = who->push * (1 - .07f * std::clamp(lead / 160, -1.f, 1.f));
        k = them->driver(way, car, dt);
        const int here = std::max(0, them->driver.at);
        theirs = float(n - 1 - here) * World::kStep;
        const float room = way.width(here) - 1.2f;
        float want = -std::min(1.4f, room * .4f);
        auto pass = [&](V3 pos, float v) { // round whoever is in front
            const V3 d = pos - car.pos;
            const float z = dot(d, f), x = dot(d, side);
            if (z > 1 && z < 9 + car.speed() * .9f && std::fabs(x) < 2.4f && v < car.speed() + 1) {
                const float there = them->driver.off + x;
                want = std::clamp(there + (there > 0 ? -2.9f : 2.9f), -room, room);
                if (z < 6 && std::fabs(x) < 1.7f && car.speed() > v + 1.5f)
                    k.gas = false;
            }
        };
        // In front, they look in the mirror and lift a little: a race nobody can win from behind is not a race
        if (lead > 10 && car.speed() > 16 && std::fmod(since * 1.6f, 1.f) < .30f * clamp01((lead - 10) / 45))
            k.gas = false;
        for (const Mover& m : traffic)
            if (std::fabs(m.pos.x - car.pos.x) + std::fabs(m.pos.z - car.pos.z) < 90)
                pass(m.pos, dot(m.vel, f));
        pass(player.pos, dot(player.vel, f));
        them->driver.lane = toward(them->driver.lane, want, 4 * dt);
        const V3 end = way.at(n - 1).p;
        away = afoot || gap > kLost * 1.6f ? away + dt : 0;
        if (std::hypot(end.x - player.pos.x, end.z - player.pos.z) < 20 && !afoot)
            finish(me, true);
        else if (std::hypot(end.x - car.pos.x, end.z - car.pos.z) < 20 || away > 8)
            finish(me, false);
    } else {
        if (state == State::Beside) {
            beside(player, traffic, k, dt);
            if (lost > 4 || afoot)
                part();
        } else
            cruise(world, player, k, dt);
        if (think <= 0 && state == State::Cruising) { // nobody offers a race halfway through turning round
            const Spot s = world.nearest(car.pos.x, car.pos.z, 30);
            const V3 f = car.fwd();
            const int here = std::max(0, them->driver.at);
            settled = s.road >= 0 && std::fabs(dot(world.at(s).dir, f)) > .85f && way.p.size() > 12 &&
                      dot(way.at(std::min(here + 14, int(way.p.size()) - 1)).dir, f) > -.3f;
            if (settled) { // nor on the way to where the road runs out
                const Road& r = world.roads[size_t(s.road)];
                const bool up = dot(world.at(s).dir, f) > 0;
                bool out = r.loop || (up ? int(r.p.size()) - s.i : s.i) > 300;
                for (const auto& j : world.junctions)
                    for (const auto& [k, i] : j.on)
                        out |= k == s.road && (up ? i > s.i : i < s.i);
                settled = out;
            }
        }
        if (state == State::Count) { // side by side, waiting for it
            left -= dt;
            if (left <= 0) {
                state = State::Racing;
                them->driver.at = -1;
                them->driver.wait = 0;
            }
        }
    }
    think = think <= 0 ? .5f : think - dt;
    // Stuck, or on its roof: put back on the road, but never where you would see it happen
    // Going round in circles against a wall is being stuck too, so it is ground gained that counts, not speed
    const bool gains = state == State::Racing ? theirs < gained - 3 : car.speed() > 1.2f && car.up().y > .3f;
    if (gains || state == State::Count)
        gained = theirs, stuck = 0;
    else
        stuck += dt;
    if (stuck > 5 && gap > (stuck > 16 ? 25.f : 90.f)) {
        const Spot s = world.nearest(car.pos.x, car.pos.z, 200);
        if (s.road >= 0) {
            const RoadPoint& p = world.at(s);
            const float with =
                dot(way.p.empty() ? car.fwd() : way.at(std::max(0, them->driver.at)).dir, p.dir) < 0 ? -1.f : 1.f;
            car.place(world, p.p - p.right * (with * world.roads[size_t(s.road)].half * .5f), p.dir * with);
            them->hands.reset();
            them->driver.at = -1;
        }
        stuck = 0;
    }
    car.step(world, them->hands(k, car, dt), dt);
    collide(player, car);
    gone = state == State::Cruising && gap > 420 ? gone + dt : 0;
    if (gone > 3 || (state == State::Cruising && !free && gap > 160))
        clear();
}
