#include "app/street.hpp"

#include <cstring>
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
    for (const News& n : folk.news) {
        const bool mine = n.who == 0, soft = n.on != Surface::Tarmac && n.on != Surface::Paving;
        const float tint = n.on == Surface::Salt ? 1.f : soft ? .55f : .8f;
        switch (n.what) {
        case News::Step:
            play(soft ? Sfx::StepSoft : Sfx::StepHard, n.at, n.size * (mine ? .8f : .6f));
            if (soft && n.size > .8f)
                fx.dust(n.at, {}, 1, tint, .10f);
            break;
        case News::Wade:
            play(Sfx::Splash, n.at, .35f);
            fx.dust(n.at + V3{0, .2f, 0}, {}, 2, 1.5f, .08f);
            break;
        case News::Jump:
            play(Sfx::StepSoft, n.at, .7f);
            break;
        case News::Land:
            play(soft ? Sfx::StepSoft : Sfx::StepHard, n.at, .7f + .6f * n.size);
            fx.dust(n.at, {}, 3, tint, .12f);
            break;
        case News::Swing:
            play(Sfx::Swing, n.at, n.size);
            break;
        case News::Hit: {
            const bool heavy = n.size > .82f;
            play(heavy ? Sfx::Kick : Sfx::Punch, n.at, .7f + .5f * n.size);
            play(Sfx::Grunt, n.at, .4f + .5f * n.size);
            fx.star(n.at, heavy ? Effects::Star::Heavy : Effects::Star::Hit);
            fx.dust(n.at, n.to, 2, .9f, .09f);
            shake = std::max(shake, mine ? .9f : .35f + .4f * n.size);
            break;
        }
        case News::Blocked:
            play(Sfx::Punch, n.at, .45f);
            fx.star(n.at, Effects::Star::Block);
            shake = std::max(shake, .35f);
            break;
        case News::Parried:
            play(Sfx::Punch, n.at, .5f);
            play(Sfx::Hit, n.at, .5f);
            fx.star(n.at, Effects::Star::Parry);
            if (mine)
                slow = std::max(slow, .24f);
            shake = std::max(shake, .5f);
            break;
        case News::Down:
            play(Sfx::Fall, n.at, 1);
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
            play(Sfx::Hit, n.at, .7f);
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
    for (const Loose::Knock& n : g.loose.news) {
        if (n.hard < .06f || ++heard > 5) // a whole stall going over is one noise, not thirty
            continue;
        const bool hollow = n.kind == Loose::Kind::Bin || n.kind == Loose::Kind::Can || n.kind == Loose::Kind::Tyre;
        play(hollow ? Sfx::Bong : Sfx::Clatter, n.at, .25f + .75f * n.hard);
        if (n.hard > .35f)
            fx.dust(n.at, {}, 2, .9f, .12f);
    }
    g.loose.news.clear();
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
}
void Street::show(const Game& g, Moment& now, float dt) {
    now.folk = &g.foot.folk;
    now.ahead = g.leftoverAfoot();
    now.dt = dt;
    now.swing = g.foot.out() ? g.foot.swing : 0;
    now.props = g.foot.props;
    now.middle = g.at();
    now.alarm = alarm;
    for (const Flash& f : flash)
        if (f.age < .06f) {
            const float k = 1 - f.age / .06f;
            now.flashes.push_back({f.p, {1.6f * k, .95f * k, .42f * k}, 2.6f * f.size, f.p.y - 1.4f});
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
    auto wait = [&](const Place* p, int look, bool talks) {
        if (!p || len(p->door - now.middle) > 160)
            return;
        for (const Place* q : taken)
            if (q == p)
                return;
        taken.push_back(p);
        const V3 to = now.middle - p->door;
        const float face = len(to) < 7 && g.foot.out() ? std::atan2(-to.x, -to.z) : p->face;
        now.waiting.push_back({p->door, face, look, talks});
    };
    const Task* t = g.work.task();
    if (g.work.offer)
        wait(g.work.place(g.work.offer->from), g.work.offer->look, true);
    if (t && t->what == Task::Bring) {
        int look = 60 + int(strlen(t->place));
        for (const Job& j : jobs())
            if (!strcmp(j.from, t->place))
                look = j.look;
        wait(g.work.goal(), look, false);
    }
    if (g.work.last && g.work.end == Work::End::Done && g.work.since < 5) // the one who has just been handed it
        wait(g.work.place(g.work.last->tasks.back().place), g.work.last->look, true);
    for (const Job& j : jobs())
        if (g.work.open(j, g.me))
            wait(g.work.place(j.from), j.look, false);
    // A light over whoever or whatever comes next
    auto mark = [&](V3 p, V3 colour) {
        const float far = len(p - now.middle);
        if (far < 220)
            now.beacons.push_back(
                {p + V3{0, 2.35f + .07f * std::sin(now.time * 3), 0}, colour * smooth(1.5f, 5, far), .55f});
    };
    if (g.work.now) {
        if (t->what == Task::Fetch)
            mark(g.work.crate() + V3{0, -1.3f, 0}, {1, .46f, .14f});
        else if (t->what == Task::Bring && g.work.goal())
            mark(g.work.goal()->door, {1, .46f, .14f});
    } else
        for (const Job& j : jobs())
            if (g.work.open(j, g.me) && !g.me.jobs.contains(j.id))
                mark(g.work.stands(j), {.16f, .75f, .72f});
}
