// The last thing of the first night: a page in a school notebook, written while you look at it.
#include "app/hud.hpp"
void Hud::notes(const Game& g) {
    if (g.first.beat != Night::Beat::Page)
        return;
    const float age = g.first.age, in = smooth(0, .5f, age), wide = 640 * k, row = 29 * k, pad = 84 * k;
    const auto all = page(g.me);
    std::vector<std::vector<std::string>> lines;
    size_t rows = 0;
    for (const std::string& s : all)
        lines.push_back(wrapped(t.words, s, wide - pad - 40 * k)), rows += lines.back().size();
    const float tall = row * (float(rows) + float(all.size()) + 2.4f), x = (X - wide) / 2,
                y = (Y - tall) / 2 - 14 * k + (1 - in) * 60 * k;
    t.rect(0, 0, X, Y, ink::Night.fade(.72f * in));
    const Ink page{{.90f, .87f, .78f, 1}}, rule{{.36f, .52f, .66f, .34f}}, margin{{.80f, .25f, .30f, .55f}},
        pen{{.10f, .13f, .34f, 1}};
    slab(x + 9 * k, y + 11 * k, wide, tall, ink::Night.fade(.6f * in), 31);
    stroke({x, y + 5 * k, 0}, {x + wide, y - 4 * k, 0}, {x + wide + 5 * k, y + tall, 0},
           {x + 4 * k, y + tall + 6 * k, 0}, page.fade(in), Stuff::Paper, 32);
    for (float l = y + 2.2f * row; l < y + tall - 8 * k; l += row)
        t.rect(x + 14 * k, l + 7 * k, wide - 26 * k, 1.2f * k, rule.fade(in));
    t.rect(x + pad - 18 * k, y + 8 * k, 1.6f * k, tall - 12 * k, margin.fade(in));
    for (int i = 0; i < 3; ++i) // where it was torn out of the wire
        disc({x + 26 * k, y + tall * (.2f + .3f * float(i)), 0}, 7 * k, ink::Night.fade(.8f * in));
    t.text(t.mid, x + pad, y + 1.45f * row, "The first night", pen.fade(in));
    // One line after another, as fast as somebody writes who wants to go to bed
    float at = age - .7f, line = y + 3.2f * row;
    bool done = true;
    for (const auto& say : lines) {
        for (const std::string& l : say) {
            const float takes = float(l.size()) / 42;
            if (at > 0) {
                size_t n = std::min(l.size(), size_t(at * 42));
                while (n < l.size() && (static_cast<unsigned char>(l[n]) & 0xC0) == 0x80)
                    ++n;
                t.text(t.words, x + pad, line, l.substr(0, n), pen.fade(in));
            }
            done &= at > takes;
            at -= takes, line += row;
        }
        at -= .35f, line += row;
    }
    keys(X - 48 * k, Y - 30 * k, {{"F", done ? "go to bed" : "skip"}}, 1, smooth(1, 1.6f, age));
}
