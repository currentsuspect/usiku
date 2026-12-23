// The radio near a hidden tape, and the tape itself once it is in your hand.
#include "app/hud.hpp"
#include "app/icons.hpp"
void Hud::cassette(float x, float y, float w, float turn, const Ink& body, float a) { // x, y: its middle
    const float h = w * .62f, u = w / 100, left = x - w / 2, top = y - h / 2;
    auto box = [&](float x0, float y0, float bw, float bh, const Ink& c) {
        t.rect(left + x0 * u, top + y0 * u, bw * u, bh * u, c.fade(a));
    };
    box(1.5f, 2.5f, 100, 62, ink::Night.fade(.5f));
    box(0, 0, 100, 62, body);
    box(0, 0, 100, 2, ink::Paper.fade(.35f));
    box(7, 6, 86, 36, ink::Paper);
    box(7, 6, 86, 5, ink::Night);
    box(22, 19, 56, 18, ink::Night);
    box(26, 52, 48, 10, ink::Night.fade(.35f));
    for (float cx : {33.f, 67.f}) {
        const V3 c{left + cx * u, top + 28 * u, 0};
        disc(c, 7 * u, ink::Paper.fade(a));
        for (int i = 0; i < 3; ++i) { // the spokes, so it can be seen to run
            const float q = turn + 2.094f * float(i);
            line(c, c + V3{std::cos(q), std::sin(q), 0} * (6.4f * u), 1.5f * u, ink::Night.fade(a));
        }
        disc(c, 2.2f * u, ink::Night.fade(a));
    }
    for (float cx : {5.f, 95.f})
        for (float cy : {5.f, 57.f})
            disc({left + cx * u, top + cy * u, 0}, 1.3f * u, ink::Night.fade(.6f * a));
}
void Hud::tapes(const Game& g, float dt) {
    const Tapes& all = g.tapes;
    reel += dt * 3.2f;
    // While the radio crackles: how strongly, and what is known about it
    lit += ((all.near && !g.rivalry.on() ? 1.f : 0.f) - lit) * (1 - std::exp(-dt * 6));
    if (all.near)
        clue = all.near->clue;
    if (lit > .02f) {
        constexpr int N = 12;
        const float x = 44 * k, y = 122 * k;
        if (const float day = g.sky.day(); day > .5f)
            fall(0, 230 * k, .50f * lit * day);
        else
            shade(x + 120 * k, y + 4 * k, 260 * k, 46 * k, .62f * lit);
        cassette(x + 17 * k, y - 4 * k, 34 * k, reel, ink::Rose, lit);
        for (int i = 0; i < N; ++i) { // it never holds quite still, like any needle
            const float level = all.signal * (1 + .10f * std::sin(reel * 5.1f + float(i))) * float(N);
            t.rect(std::floor(x + (46 + 9 * float(i)) * k), y - 2 * k - float(i) * k, std::floor(6 * k),
                   (6 + float(i)) * k, (float(i) + .5f < level ? ink::Rose : ink::Faint).fade(lit));
        }
        t.text(t.small, x, y + 28 * k, clue, ink::Paper.fade(lit), 0);
    }
    if (all.toldAgo < 6 && all.told) {
        const float a = smooth(0, .4f, all.toldAgo) * smooth(6, 5.2f, all.toldAgo), y = Y * .42f;
        shade(X / 2, y, 380 * k, 46 * k, .74f * a);
        t.text(t.small, X / 2, y - 6 * k, "\"I heard a radio playing out there. " + std::string(all.told->clue) + "\"",
               ink::Paper.fade(a), .5f);
        t.text(t.small, X / 2, y + 18 * k, "A tape is on your map", ink::Rose.fade(a), .5f);
    }
    if (all.since > 5.2f || !all.got)
        return;
    // In your hand: it swings up from below, settles, and is put away
    const float in = 1 - std::exp(-all.since * 7) * std::cos(all.since * 11), out = smooth(4.5f, 5.2f, all.since),
                a = std::min(1.f, all.since * 6) * (1 - out), x = X / 2,
                y = Y * .60f + (1 - in) * 130 * k + out * 40 * k;
    shade(x, y + 26 * k, 380 * k, 150 * k, .86f * a);
    cassette(x, y - 26 * k, 150 * k, reel * 2, ink::Rose, a);
    t.text(t.title, x, y + 74 * k, all.got->title, ink::Paper.fade(a), .5f);
    const int have = all.found(g.me, all.got->region), of = all.count(all.got->region);
    std::string under = std::string(all.got->region) + ", " + std::to_string(have) + " of " + std::to_string(of);
    if (all.found(g.me) == all.count())
        under = "Every last one. All " + std::to_string(all.count());
    else if (have == of)
        under = std::string("All of ") + all.got->region;
    t.text(t.small, x, y + 102 * k, under + "    KES " + money(all.paid), (have == of ? ink::Hot : ink::Rose).fade(a),
           .5f);
}
