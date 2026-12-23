#include "app/tuner.hpp"

#include "app/radio.hpp"
namespace {
const Ink kOnPaper{{.03f, .025f, .04f, 1}}, kQuiet{{.03f, .025f, .04f, .62f}};
std::string minutes(float s) {
    char b[16];
    snprintf(b, sizeof b, "%d:%02d", int(s) / 60, int(s) % 60);
    return b;
}
} // namespace
void Tuner::look(const Radio& r, bool stay) {
    const int was = stay && size_t(pick) < found.size() ? found[size_t(pick)] : r.song;
    found = r.songs.search(words);
    knew = r.songs.all.size();
    pick = 0;
    if (words.empty() || stay)
        if (const auto i = std::find(found.begin(), found.end(), was); i != found.end())
            pick = int(i - found.begin());
}
void Tuner::open(const Radio& r) {
    on = true;
    age = 0;
    words.clear();
    look(r, false);
    slide = float(pick);
    dial = float(r.station + 1);
}
void Tuner::type(const std::string& letters, const Radio& r) {
    if (words.size() + letters.size() > 40 || (words.empty() && letters == " "))
        return;
    words += letters;
    look(r, false);
    slide = 0;
}
void Tuner::key(Key k, Radio& r) {
    const int n = int(found.size());
    auto move = [&](int by) { pick = n ? std::clamp(pick + by, 0, n - 1) : 0; };
    if (k == Key::Up || k == Key::Down)
        move(k == Key::Up ? -1 : 1);
    else if (k == Key::PageUp || k == Key::PageDown)
        move(k == Key::PageUp ? -10 : 10);
    else if (k == Key::Left || k == Key::Right)
        r.turn(k == Key::Left ? -1 : 1);
    else if (k == Key::Enter) {
        if (n)
            r.play(found[size_t(pick)]), close();
    } else if (k == Key::Rub) {
        while (!words.empty() && (static_cast<unsigned char>(words.back()) & 0xC0) == 0x80)
            words.pop_back(); // the tail of a letter that takes several bytes
        if (!words.empty())
            words.pop_back();
        look(r, false);
        slide = float(pick);
    } else if (words.empty())
        close();
    else
        words.clear(), look(r, true), slide = float(pick);
}
void Tuner::draw(Hud& h, const Radio& r, float dt) {
    if (!on)
        return;
    age += dt;
    if (knew != r.songs.all.size())
        look(r, true);
    // Near enough it glides, from far it goes at once: two thousand songs is a long way
    if (std::fabs(slide - float(pick)) > 14)
        slide = float(pick) + (slide < float(pick) ? -14.f : 14.f);
    slide += (float(pick) - slide) * (1 - std::exp(-dt * 20));
    dial += (float(r.station + 1) - dial) * (1 - std::exp(-dt * 18));
    const float k = h.k, x = 76 * k;
    Text& t = h.t;
    h.wall(age, true);
    h.sign(x, 106 * k, "Radio", ink::Hot, age);
    const float foot = h.Y - 34 * k;
    if (r.empty()) {
        const float a = h.arrive(1, age);
        t.text(t.mid, x, 220 * k, r.asking() ? "Listening for stations..." : "Nothing to play yet.",
               ink::Paper.fade(a));
        if (!r.asking()) {
            float y = 258 * k;
            for (const std::string& l : h.wrapped(
                     t.small,
                     "Put your own songs in this folder and start the game again. A folder inside it is a station:",
                     420 * k))
                t.text(t.small, x, y, l, ink::Dim.fade(a)), y += 23 * k;
            t.text(t.small, x, y + 8 * k, h.fit(t.small, r.folder, h.X - x - 60 * k), ink::Hot.fade(a));
        }
        h.keys(x, foot, {{"Esc", "drive on"}}, 0, a);
        return;
    }
    // The dial: off, then every station
    const float row = 40 * k, top = 196 * k, wide = 330 * k;
    const int stops = int(r.songs.stations.size()) + 1, room = int((foot - 130 * k - top) / row) + 1;
    const float over = std::clamp(dial - float(room) / 2, 0.f, float(std::max(0, stops - room)));
    h.paper(x, top - 28 * k + (dial - over) * row, wide + 30 * k, 38 * k, age);
    for (int i = 0; i < stops; ++i) {
        const float y = top + (float(i) - over) * row,
                    edge = smooth(-.7f, -.1f, float(i) - over) *
                           smooth(float(room) - .3f, float(room) - .9f, float(i) - over);
        if (edge <= 0)
            continue;
        const bool me = i == r.station + 1;
        const float in = h.arrive(std::min(i, 14), age) * edge, dx = (1 - h.arrive(std::min(i, 14), age)) * -40 * k;
        const std::string name = i ? r.songs.stations[size_t(i - 1)].name : "Off",
                          many = i ? std::to_string(r.songs.stations[size_t(i - 1)].count) : "";
        t.text(t.small, x + dx, y - 3 * k, h.fit(t.small, name, wide - 60 * k),
               (me       ? kOnPaper
                : i == 1 ? ink::Hot
                         : ink::Paper)
                   .fade(in));
        t.text(t.small, x + wide - 8 * k + dx, y - 3 * k, many, (me ? kQuiet : ink::Dim).fade(in), 1);
    }
    // What is on now
    const float ny = foot - 88 * k, na = h.arrive(8, age);
    if (r.song >= 0) {
        const Song& s = r.songs.all[size_t(r.song)];
        const float long_ = float(s.ms) / 1000;
        t.text(t.small, x, ny, h.fit(t.small, s.title, wide), ink::Paper.fade(na));
        t.text(t.small, x, ny + 22 * k, h.fit(t.small, s.artist, wide - 100 * k), ink::Dim.fade(na));
        t.text(t.small, x + wide, ny + 22 * k, minutes(r.at()) + (s.ms ? " / " + minutes(long_) : ""),
               ink::Dim.fade(na), 1, true);
        h.slats(x, ny + 32 * k, wide, 8 * k, 26, s.ms ? r.at() / long_ : 0, ink::Hot, na);
    } else if (r.on())
        t.text(t.small, x, ny,
               h.fit(t.small,
                     !r.trouble.empty() ? r.trouble
                     : r.awaited() >= 0 ? "Fetching " + r.songs.all[size_t(r.awaited())].title
                                        : "Finding the station...",
                     wide),
               ink::Dim.fade(na));
    // Every song, or those that were looked for
    const float rx = 600 * k + h.Y * .13f, right = h.X - 48 * k, each = 50 * k,
                mid =
                    std::min(h.Y * .53f, 190 * k + slide * each); // it stands still until the choice reaches the middle
    const float sa = h.arrive(3, age);
    h.slab(rx - 4 * k, 62 * k, right - rx, 46 * k, ink::Night.fade(.85f * sa));
    const float blink = .5f + .5f * std::cos(age * 5);
    if (words.empty())
        t.text(t.mid, rx + 24 * k, 95 * k, "Type to search", ink::Dim.fade(sa));
    else
        t.text(t.mid, rx + 24 * k, 95 * k, words, ink::Paper.fade(sa));
    t.rect(rx + 24 * k + (words.empty() ? -5 * k : t.width(t.mid, words) + 3 * k), 72 * k, 2 * k, 27 * k,
           ink::Hot.fade(sa * blink));
    t.text(t.small, right - 22 * k, 91 * k, std::to_string(found.size()) + (found.size() == 1 ? " song" : " songs"),
           ink::Dim.fade(sa), 1);
    if (found.empty())
        t.text(t.mid, rx, 190 * k, "Nothing by that name.", ink::Dim.fade(sa));
    else
        h.paper(rx + 4 * k, mid - 24 * k, right - rx + 4 * k, 50 * k, age);
    const int half = int(h.Y / each) + 1;
    for (int i = std::max(0, int(slide) - half); i < std::min(int(found.size()), int(slide) + half + 1); ++i) {
        const float y = mid + (float(i) - slide) * each,
                    edge = smooth(118 * k, 160 * k, y) * smooth(foot, foot - 50 * k, y);
        if (edge <= 0)
            continue;
        const int which = found[size_t(i)];
        const Song& s = r.songs.all[size_t(which)];
        const bool me = i == pick, now = which == r.song;
        const float in = h.arrive(4 + std::abs(i - pick), age) * edge, w = right - rx - 90 * k;
        t.text(t.small, rx, y - 3 * k, h.fit(t.small, s.title, w),
               (me    ? kOnPaper
                : now ? ink::Hot
                      : ink::Paper)
                   .fade(in));
        const std::string who = s.artist.empty() ? s.album : s.album.empty() ? s.artist : s.artist + ", " + s.album;
        t.text(t.small, rx, y + 17 * k, h.fit(t.small, who, w), (me ? kQuiet : ink::Dim).fade(in));
        if (s.ms || now)
            t.text(t.small, right - 22 * k, y + 7 * k, now ? "On now" : minutes(float(s.ms) / 1000),
                   (me    ? kQuiet
                    : now ? ink::Hot
                          : ink::Dim)
                       .fade(in),
                   1, !now);
    }
    h.keys(x, foot, {{"Left", ""}, {"Right", "station"}}, 0, h.arrive(10, age));
    h.keys(right, foot,
           {{"Up", ""}, {"Down", "songs"}, {"Enter", "play"}, {"Esc", words.empty() ? "drive on" : "all songs"}}, 1,
           h.arrive(10, age)); // under the songs they move through
}
