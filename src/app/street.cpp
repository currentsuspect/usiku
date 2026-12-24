#include "app/street.hpp"

#include <cstring>
#include <utility>
void Street::tell(Game& g, Scene& scene, Speaker* speaker, V3 ear, V3 right, float dt) {
    alarm.age += dt;
    shake = std::max(0.f, shake - dt * 5);
    kick = std::max(0.f, kick - dt * 6);
    for (Flash& f : flash)
        f.age += dt;
    Folk& folk = g.foot.folk;
    Effects& fx = scene.effects;
    auto play = [&](Sfx s, V3 at, float size) {
        if (!speaker)
            return;
        const V3 d = at - ear;
        const float l = len(d);
        speaker->foley.play(s, size, l > .5f ? std::clamp(dot(d, right) / l, -1.f, 1.f) * .8f : 0, l);
    };
    auto from = [&](V3 at, float& pan) {
        const V3 d = at - ear;
        const float l = len(d);
        pan = l > .5f ? std::clamp(dot(d, right) / l, -1.f, 1.f) * .8f : 0;
        return l;
    };
    auto hit = [&](Stuff on, V3 at, float hard, float wait = 0) {
        float pan;
        const float gap = from(at, pan);
        if (speaker)
            speaker->impacts.hit(on, hard, pan, gap, wait);
    };
    for (const News& n : folk.news) {
        const bool mine = n.who == 0, soft = n.on != Surface::Tarmac && n.on != Surface::Paving;
        const float tint = n.on == Surface::Salt ? 1.f : soft ? .55f : .8f;
        const Sfx tread = n.on == Surface::Sand || n.on == Surface::Salt ? Sfx::StepSand
                          : n.on == Surface::Grass                       ? Sfx::StepGrass
                          : soft                                         ? Sfx::StepSoft
                                                                         : Sfx::StepHard;
        switch (n.what) {
        case News::Latch:
            if (mine && g.foot.door == Foot::Door::Leaving) // nobody gets out before it is on
                play(Sfx::Handbrake, n.at, 1);
            play(Sfx::Latch, n.at, 1);
            break;
        case News::Shut:
            play(Sfx::Door, n.at, n.size);
            break;
        case News::Seat:
            play(Sfx::Seat, n.at, 1);
            break;
        case News::Step:
            play(tread, n.at, n.size * (mine ? .8f : .6f));
            if (soft && n.size > .8f)
                fx.dust(n.at, {}, 1, tint, .10f);
            break;
        case News::Wade:
            play(Sfx::Splash, n.at, .35f);
            fx.dust(n.at + V3{0, .2f, 0}, {}, 2, 1.5f, .08f);
            break;
        case News::Jump:
            play(tread, n.at, .7f);
            break;
        case News::Land:
            play(tread, n.at, .7f + .6f * n.size);
            fx.dust(n.at, {}, 3, tint, .12f);
            break;
        case News::Swing:
            play(Sfx::Swing, n.at, n.size);
            break;
        case News::Hit: {
            const bool heavy = n.size > .82f;
            hit(Stuff::Flesh, n.at, (heavy ? .55f : .3f) + .45f * n.size);
            hit(Stuff::Soft, n.at, .2f + .3f * n.size, .012f); // cloth
            play(Sfx::Grunt, n.at, .4f + .5f * n.size);
            fx.star(n.at, heavy ? Effects::Star::Heavy : Effects::Star::Hit);
            fx.dust(n.at, n.to, 2, .9f, .09f);
            shake = std::max(shake, mine ? .9f : .35f + .4f * n.size);
            break;
        }
        case News::Blocked:
            hit(Stuff::Flesh, n.at, .30f);
            fx.star(n.at, Effects::Star::Block);
            shake = std::max(shake, .35f);
            break;
        case News::Parried:
            hit(Stuff::Flesh, n.at, .5f);
            hit(Stuff::Wood, n.at, .25f); // bone on bone
            fx.star(n.at, Effects::Star::Parry);
            if (mine)
                slow = std::max(slow, .24f);
            shake = std::max(shake, .5f);
            break;
        case News::Down:
            hit(Stuff::Flesh, n.at, .8f);
            hit(Stuff::Soft, n.at, .7f, .02f);
            hit(Stuff::Flesh, n.at, .4f, .13f);
            fx.dust(n.at, n.to * .4f, 6, tint, .20f);
            break;
        case News::Shot: {
            fx.trace(n.at, n.to);
            if (n.size < .5f)
                break;
            const bool shotgun = size_t(n.who) < folk.all.size() && folk.all[size_t(n.who)].arm == Arm::Shotgun;
            play(shotgun ? Sfx::Shotgun : Sfx::Pistol, n.at, 1);
            play(Sfx::Shell, n.at, .8f);
            flash[next++ % flash.size()] = {n.at, 0, shotgun ? 1.5f : 1.f};
            fx.dust(n.at, norm(n.to - n.at) * 1.6f, shotgun ? 4 : 2, 1, .07f);
            alarm = {n.at, 0};
            if (mine) {
                kick = shotgun ? 1.f : .45f;
                shake = std::max(shake, shotgun ? .8f : .3f);
            }
            break;
        }
        case News::Struck:
            hit(Stuff::Stone, n.at, .7f);
            hit(Stuff::Gravel, n.at, .4f, .03f);
            fx.dust(n.at, n.to * -1.1f, 2, tint, .10f);
            fx.chips(n.at, n.to, 3);
            break;
        case News::Zip:
            play(Sfx::Zip, n.at, .8f);
            break;
        case News::Dry:
            play(Sfx::Dry, n.at, 1);
            break;
        case News::Reload:
            play(Sfx::Reload, n.at, mine ? 1.f : .7f);
            break;
        }
    }
    folk.news.clear();
    for (size_t i = 0; i < scene.dodge.leapt.size() && i < 3; ++i)
        play(Sfx::Grunt, scene.dodge.leapt[i], .55f);
    scene.dodge.leapt.clear();
    int heard = 0;
    Loose::Kind last = Loose::Kind::Count;
    for (const Loose::Knock& n : g.loose.news) {
        if (n.hard < .06f || (n.kind == last && heard > 1) || ++heard > 5) // a whole stall going over is one noise
            continue;
        last = n.kind;
        hit(Loose::stuff(n.kind), n.at, n.hard);
        if (n.car && n.hard > .15f) // and what the bumper says to that
            hit(Stuff::Panel, n.at, n.hard * .35f);
        if (n.hard > .35f)
            fx.dust(n.at, {}, 2, .9f, .12f);
    }
    g.loose.news.clear();
    knocks(g, fx, speaker, ear, right, dt);
    little(g, fx, speaker, ear, right, dt);
    // The closer the tape, the harder the radio tries
    if (g.tapes.near && g.mode == Game::Mode::Drive && (crackle -= dt) < 0) {
        crackle = mix(1.9f, .30f, g.tapes.signal * g.tapes.signal);
        if (speaker)
            speaker->foley.play(Sfx::Static, .22f + .6f * g.tapes.signal);
    }
    if (g.tapes.got && g.tapes.since < heldFor && speaker) {
        speaker->foley.play(Sfx::Reload, .6f);
        speaker->foley.play(Sfx::Done);
    }
    heldFor = g.tapes.since;
    // The keys: taken out, and landing in your hand
    const bool giving = g.talk.on() && g.talk.host.say == Say::Give && g.talk.chat.id == "keys";
    const float now = giving ? g.talk.host.sayAge : 0;
    if (speaker && jingled < 1.2f && now >= 1.2f)
        speaker->foley.play(Sfx::Keys, .45f, .2f);
    if (speaker && jingled < kCaught && now >= kCaught)
        speaker->foley.play(Sfx::Keys);
    jingled = now;
    if (std::exchange(dared, g.dares.last.since) > g.dares.last.since && speaker)
        speaker->foley.play(g.dares.last.now > g.dares.last.had ? Sfx::Done : Sfx::Accept);
    if (std::exchange(glimpsed, g.dares.closeSince) > g.dares.closeSince && speaker)
        speaker->foley.play(Sfx::Pass, .8f);
}
/// Cars running into things: each new blow once, and two cars in one crash as one.
void Street::knocks(const Game& g, Effects& fx, Speaker* speaker, V3 ear, V3 right, float dt) {
    if (const float sick = g.me.mine().wear.engine; sick > .5f && !g.foot.out()) { // it lets everybody know
        cough += dt * (2 + 9 * (sick - .5f)) * (.6f + g.car.rpm / 5000);
        if (cough > 1) {
            cough = 0;
            const float side = .5f * std::sin(g.time * 37);
            fx.dust(g.car.pos + g.car.fwd() * (g.car.s.longHalf * .72f) + g.car.up() * .48f + g.car.right() * side,
                    g.car.vel * .55f, 1, .30f, .16f);
        }
    }
    std::vector<V3> done;
    auto listen = [&](const Car& c) {
        const auto [seen, fresh] = blows.try_emplace(&c, c.blow.count);
        const bool news = !fresh && seen->second != c.blow.count;
        seen->second = c.blow.count;
        if (!news)
            return;
        for (V3 p : done)
            if (len(p - c.blow.at) < 5)
                return;
        done.push_back(c.blow.at);
        const V3 d = c.blow.at - ear;
        const float l = len(d), gap = &c == &g.car ? std::min(l, 2.f) : l;
        if (gap < 90 && c.blow.hard > .08f) { // the same moment, drawn: a burst, torn metal, and what was on the wall
            const float hard = clamp01(c.blow.hard);
            fx.star(c.blow.at, Effects::Star::Crash, hard);
            fx.chips(c.blow.at, c.vel * .12f, 3 + int(hard * 16));
            fx.dust(c.blow.at, {}, 1 + int(hard * 5), .8f, .20f + .25f * hard);
        }
        if (speaker && gap < 160)
            speaker->impacts.crash(c.blow.on, c.blow.hard, clamp01(l) * dot(d, right) / std::max(l, .5f), gap,
                                   smooth(14, 42, c.blow.speed));
    };
    if (blows.size() > 40) // cars that are long gone
        blows.clear();
    listen(g.car);
    for (const auto& c : g.police.cops)
        listen(c->car);
    if (g.race)
        for (const auto& r : g.race->rivals)
            listen(r->car);
    // Poles, trees and corners close by are heard as they go past, and nothing says speed like it
    passed -= dt;
    const V3 to = g.car.pos, way = g.car.fwd(), step = to - wasAt;
    if (speaker && !g.foot.out() && passed < 0 && g.car.speed() > 13 && len(step) < 6 && len(step) > .01f) {
        std::vector<Solid> near;
        g.world.solids(to, 7, near);
        float best = 7, side = 0;
        for (const Solid& s : near) {
            const V3 d = s.o - to;
            const float ahead = dot(d, way), aside = dot(d, g.car.right()),
                        gap = std::fabs(aside) - (s.round ? s.w : std::min(s.w, s.d));
            if (ahead <= 0 && ahead + dot(step, way) > 0 && gap < best)
                best = std::max(.8f, gap), side = aside > 0 ? 1.f : -1.f;
        }
        if (side != 0) {
            passed = .07f;
            speaker->foley.play(Sfx::Pass, smooth(11, 45, g.car.speed()) * 1.5f / best + .05f, side * .9f, 3);
        }
    }
    wasAt = to;
    // The springs run out of room: felt in the seat
    bottomed -= dt;
    float most = 0;
    for (const Wheel& w : g.car.w)
        most = std::max(most, w.load);
    if (speaker && !g.foot.out() && bottomed < 0 && most > kHeavy) {
        bottomed = .16f;
        speaker->impacts.hit(Stuff::Thud, std::clamp((most - kHeavy) / 14000 + .08f, 0.f, .6f), 0, 1);
    }
}
void Street::show(const Game& g, Moment& now, float dt) {
    now.folk = &g.foot.folk;
    now.ahead = g.leftoverAfoot();
    now.dt = dt;
    now.leaf = Foot::angle(g.foot.leaf);
    now.leafSide = g.foot.side;
    now.rock = rock.roll, now.lift = rock.lift;
    now.swing = g.foot.out() || g.foot.leaf > 0 ? std::max(.001f, g.foot.swing) : 0; // seen until the door is shut
    now.props = g.foot.props;
    now.middle = g.at();
    now.alarm = alarm;
    for (const Flash& f : flash)
        if (f.age < .06f) {
            const float k = 1 - f.age / .06f;
            now.flashes.push_back({f.p, {1.6f * k, .95f * k, .42f * k}, 2.6f * f.size, f.p.y - 1.4f});
        }
    now.lit = g.first.beat != Night::Beat::Still && g.first.beat != Night::Beat::Page;
    now.dark = g.first.seized() && g.first.ended <= 0 ? &g.world.bay : nullptr;
    if (g.first.stirs()) { // the dial, through the glass, and as much of the floor as it reaches
        const float on = g.first.age - Night::kStir - Night::kDark,
                    c = smooth(0, .3f, on) * (.75f + .25f * std::sin(on * 23) * std::sin(on * 9.1f + 1));
        // The lamps stutter before they hold, and once more every few seconds
        now.lit = on > 1.1f ? std::fmod(on, 3.7f) > .12f : hash2(int(on * 14), 5) > .55f;
        const V3 at = g.car.pos + g.car.fwd() * .88f + g.car.up() * .62f;
        now.beacons.push_back({at, V3{1.5f, .74f, .20f} * c, 1.1f, -1});
        now.flashes.push_back({at, {1.5f * c, .72f * c, .22f * c}, 3.2f, at.y - .8f});
    }
    dares(g, now);
    const int stars = g.dares.stars(g.me);
    if (stars >= Dares::kWheels)
        now.rim = kGlows[g.me.neon] * .32f;
    now.blue = stars >= Dares::kFire;
    if (g.me.neon && stars >= Dares::kNeon && !g.foot.out()) {
        const V3 c = kGlows[g.me.neon] * 1.5f, at = g.car.pos - g.car.up() * .30f;
        now.flashes.push_back({at, {c.x, c.y, c.z}, 1.5f, at.y - .15f});
    }
    if (g.mode != Game::Mode::Drive)
        return;
    if (const Tape* t = g.tapes.near; t && len(t->at - now.middle) < 110) {
        now.props.push_back({Prop::Tape, t->at, t->turn, 9});
        now.beacons.push_back(
            {t->at + V3{0, .75f, 0}, V3{.95f, .20f, .42f} * (.55f + .25f * std::sin(now.time * 3)), .5f});
    }
    // Whoever has work, or is waiting for what you carry
    std::vector<const Place*> taken;
    if (!g.talk.chat.rolling &&
        (g.talk.on() || g.talk.over < .6f || g.first.watching())) { // the one you are with, whoever they are
        const V3 at = g.talk.them, to = now.middle - at;
        now.waiting.push_back({at, std::atan2(-to.x, -to.z), g.first.watching() ? 1 : g.talk.chat.look, &g.talk.host});
        for (const Place& p : g.spots)
            if (len(p.door - at) < .5f)
                taken.push_back(&p);
    }
    auto wait = [&](const Place* p, int look) {
        if (!p || len(p->door - now.middle) > 160 || (p->id == std::string("garage") && g.world.bay.on)) // see home
            return;
        for (const Place* q : taken)
            if (q == p)
                return;
        taken.push_back(p);
        const V3 to = now.middle - p->door;
        const float face = len(to) < 7 && g.foot.out() ? std::atan2(-to.x, -to.z) : p->face;
        now.waiting.push_back({p->door, face, look});
    };
    const Task* t = g.work.task();
    if (t && t->what == Task::Bring) {
        int look = 60 + int(strlen(t->place));
        for (const Job& j : jobs())
            if (!strcmp(j.from, t->place))
                look = j.look;
        wait(g.work.goal(), look);
    }
    if (g.work.last && g.work.end == Work::End::Done && g.work.since < 5) // the one who has just been handed it
        wait(g.work.place(g.work.last->tasks.back().place), g.work.last->look);
    for (const Job& j : jobs())
        if (g.work.open(j, g.me))
            wait(g.work.place(j.from), j.look);
    home(g, now);
    // A light over whoever or whatever comes next
    auto mark = [&](V3 p, V3 colour, bool sent = false) { // `sent`: this is where you were told to go
        const float far = len(p - now.middle);
        if (far < (sent ? 420 : 220))
            now.beacons.push_back({p + V3{0, 2.35f + .07f * std::sin(now.time * 3), 0}, colour * smooth(1.5f, 5, far),
                                   .55f, sent ? smooth(2, 9, far) * (.80f + .20f * std::sin(now.time * 2)) : 0});
    };
    if (g.work.now) {
        if (t->what == Task::Fetch)
            mark(g.work.crate() + V3{0, -1.3f, 0}, {1, .46f, .14f}, true);
        else if (t->what == Task::Bring && g.work.goal())
            mark(g.work.goal()->door, {1, .46f, .14f}, true);
    } else
        for (const Job& j : jobs())
            if (g.work.open(j, g.me) && !g.me.jobs.contains(j.id))
                mark(g.work.stands(j), {.16f, .75f, .72f});
}
