// The radio near a hidden tape. Finding it is news: hud_boards.cpp.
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
void Hud::tapes(const Game& g) {
    const Tapes& all = g.tapes;
    reel += step * 3.2f;
    if (!all.near || g.rivalry.on())
        return;
    // While the radio crackles: how strongly, and what is known about it
    constexpr int N = 18;
    const auto lines = wrapped(t.small, all.near->clue, 256 * k);
    const Box b = board(Side::Left, "tape", 256 * k, (54 + 21 * float(lines.size())) * k, ink::Rose);
    cassette(b.x + 20 * k, b.y + 26 * k, 40 * k, reel, ink::Rose, b.a);
    for (int i = 0; i < N; ++i) { // it never holds quite still, like any needle
        const float level = all.signal * (1 + .10f * std::sin(reel * 5.1f + float(i))) * float(N),
                    h = (5 + float(i)) * k;
        slab(b.x + (52 + 11 * float(i)) * k, b.y + 37 * k - h, 7.5f * k, h,
             (float(i) + .5f < level ? ink::Rose : ink::Faint).fade(b.a));
    }
    for (size_t i = 0; i < lines.size(); ++i)
        t.text(t.small, b.x, b.y + (61 + 21 * float(i)) * k, lines[i], ink::Paper.fade(b.a));
}
void Hud::deck(const Game& g) {
    using Beat = Night::Beat;
    const float in = g.first.beat == Beat::Tape ? g.first.age : 0; // seconds since it was pushed in
    if (g.first.beat != Beat::Deck && (g.first.beat != Beat::Tape || in > 3.4f))
        return;
    const bool out = g.foot.out(), waits = in <= 0;
    const auto lines = wrapped(t.small,
                               !waits ? "Usiku Mwema"
                               : out  ? "The car has a player for these. Take it back and see if it still works."
                                      : "The player is under the radio. Push the tape in and drive wherever you like.",
                               256 * k);
    const float text = 24 + 22 * float(lines.size()) + (waits && !out ? 40 : 0);
    const Box b = board(Side::Left, "job", 256 * k, (112 + text) * k, ink::Rose, smooth(3.4f, 2.8f, in));
    // The mouth of the player, and the cassette above it, in it, or on its way
    const float cx = b.x + b.w / 2, lip = b.y + 66 * k, w = 84 * k, tall = w * .62f, gone = smooth(.02f, .26f, in),
                y = lip - tall * .5f - 6 * k + gone * tall * .84f +
                    (waits && !out ? 2.5f * std::sin(reel * 1.1f) * k : 0);
    cassette(cx, y, w, in > .75f ? reel * 1.4f : 0, ink::Rose, b.a);
    const Ink face{{.115f, .10f, .15f, 1}};
    const float left = cx - w * .78f, wide = w * 1.56f;
    t.rect(left, lip, wide, 46 * k, face.fade(b.a)); // solid: what is inside is inside
    t.rect(left, lip, wide, 3 * k, (gone > .9f ? ink::Rose : ink::Faint).fade(b.a));
    t.rect(cx - w * .60f, lip + 5 * k, w * 1.20f, 3 * k, ink::Night.fade(b.a));
    for (int i = 0; i < 4; ++i) // its buttons
        t.rect(left + (10 + 13 * float(i)) * k, lip + 28 * k, 10 * k, 8 * k,
               (i == 1 && gone > .9f ? ink::Rose : ink::Faint).fade(b.a));
    disc({left + wide - 16 * k, lip + 32 * k, 0}, 3 * k, (gone > .9f ? ink::Hot : ink::Faint).fade(b.a));
    float ty = b.y + 112 * k;
    for (const std::string& l : lines)
        t.text(t.small, b.x, ty += 22 * k, l, ink::Paper.fade(b.a));
    if (waits && !out)
        keys(b.x, ty + 36 * k, {{"T", "put the tape in"}}, 0, b.a);
}
