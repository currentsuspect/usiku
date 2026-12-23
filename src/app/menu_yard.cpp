// The yard: which car you take out, what it has been through, and what Mama Wanjiru can do about it.
#include "app/menu.hpp"
namespace {
const Ink kPaper{{.93f, .88f, .76f, 1}}, kWritten{{.10f, .09f, .16f, 1}}, kFaded{{.10f, .09f, .16f, .58f}},
    kMargin{{.78f, .20f, .16f, .55f}};
/// What the one who mends it says, before you have asked.
const char* opinion(const Owned& car) {
    const Wear& w = car.wear;
    if (w.all() > .75f)
        return "Mama Wanjiru: \"You drove it all the way here like this?\"";
    if (w.engine > .55f)
        return "Mama Wanjiru: \"I could hear that engine before you turned the corner.\"";
    if (std::fabs(w.bend) > .25f)
        return "Mama Wanjiru: \"It's going sideways like a crab. Let me see that axle.\"";
    if (w.worst() > .45f)
        return "Mama Wanjiru: \"Okay, so what did you hit this time?\"";
    if (repairs(car).empty())
        return "Mama Wanjiru: \"There's nothing wrong with it. Go and drive.\"";
    return "Mama Wanjiru: \"You don't have to do everything today. What should I start with?\"";
}
} // namespace
void Menu::yard(Hud& h, const Game& g) {
    const float k = h.k, x = kLeft * k, row = 50 * k, top = 226 * k;
    Text& t = h.t;
    const Owned& mine = g.me.mine();
    const ModelInfo& what = info(mine.model);
    const std::vector<Repair> jobs = repairs(mine);
    h.sign(x, 106 * k, "The garage", ink::Hot, age);
    t.text(t.small, x, 160 * k, opinion(mine), ink::Paper.fade(h.arrive(0, age)));
    h.paper(x, top - 32 * k + slide * row, 430 * k, 44 * k, age);
    line(h, 0, top, 392, -1, std::string(what.name) + ", " + what.animal,
         std::to_string(g.me.driving + 1) + " of " + std::to_string(g.me.cars.size()), ink::Paper, ink::Dim);
    for (size_t i = 0; i < jobs.size(); ++i) {
        const bool can = jobs[i].cost <= g.me.money;
        line(h, int(i) + 1, top + float(i + 1) * row, 392, -1, jobs[i].name, Hud::money(jobs[i].cost),
             can ? ink::Paper : ink::Dim, can ? ink::Paper : ink::Dim);
    }
    const int last = int(jobs.size()) + 1;
    line(h, last, top + float(last) * row, 392, -1, "Parts and paint", "", ink::Paper, ink::Dim);
    t.text(t.small, x, top + float(last + 1) * row,
           pick == 0      ? what.story
           : pick == last ? "Make it faster, or another colour."
                          : jobs[size_t(pick) - 1].why,
           ink::Dim.fade(h.arrive(last + 1, age)));
    // The book: one page of it, in the hand of whoever wrote it down
    const float in = h.arrive(4, age), w = 296 * k, bx = h.X - 40 * k - w, by = 118 * k, lh = 25 * k;
    const float tall = 470 * k, left = bx + 46 * k;
    t.rect(bx + 5 * k, by + 6 * k, w, tall, Ink{{0, 0, 0, .35f}}.fade(in));
    h.stroke({bx, by, 0}, {bx + w, by, 0}, {bx + w, by + tall, 0}, {bx, by + tall, 0}, kPaper.fade(in),
             Hud::Stuff::Paper, 8);
    for (float y = by + 96 * k; y < by + tall - 8 * k; y += lh)
        t.rect(bx, y, w, k, kWritten.fade(.13f * in));
    t.rect(bx + 34 * k, by, 1.5f * k, tall, kMargin.fade(in));
    t.text(t.mid, left, by + 38 * k, mine.wear.words(), kWritten.fade(in));
    t.text(t.small, bx + w - 18 * k, by + 36 * k, Hud::money(long(mine.km)) + " km", kFaded.fade(in), 1);
    float y = by + 90 * k;
    for (size_t i = mine.book.size(); i-- > 0;) { // the latest on top
        const auto said_ = h.wrapped(t.small, words(mine.book[i]), w - 64 * k);
        if (y + float(said_.size()) * lh > by + tall - 6 * k)
            break;
        t.text(t.small, bx + 27 * k, y, std::to_string(mine.book[i].night), kMargin.fade(in), 1);
        for (const std::string& s : said_) {
            t.text(t.small, left, y, s, kWritten.fade(in));
            y += lh;
        }
    }
}
