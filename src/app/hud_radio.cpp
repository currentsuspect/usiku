// What is on: a sign that comes when a song begins or a knob is touched, and goes again.
#include "app/hud.hpp"
#include "app/icons.hpp"
#include "app/radio.hpp"
std::string Hud::fit(const Font& f, const std::string& s, float width) const {
    if (t.width(f, s) <= width)
        return s;
    std::string out = s;
    while (!out.empty() && t.width(f, out + "...") > width) {
        while (out.size() > 1 && (static_cast<unsigned char>(out.back()) & 0xC0) == 0x80)
            out.pop_back(); // a letter goes whole
        out.pop_back();
    }
    while (!out.empty() && out.back() == ' ')
        out.pop_back();
    return out + "...";
}
void OnAir::show(const Radio& r, float loud, int set, float knob, bool afoot) {
    const bool lit = r.song >= 0;
    const Song* s = lit ? &r.songs.all[size_t(r.song)] : nullptr;
    station = r.on() ? r.songs.stations[size_t(r.station)].name : "Radio off";
    title = s ? s->title : "", artist = s ? s->artist : "";
    note = !r.on()              ? ""
           : !r.trouble.empty() ? r.trouble
           : r.awaited() >= 0   ? "Fetching " + r.songs.all[size_t(r.awaited())].title
                                : "Finding the station...";
    level = loud;
    volume = knob < 1.6f ? set : -1;
    age = std::min({lit ? r.since : r.touched, r.touched, knob + kShown - 2.2f}) +
          (afoot ? 99.f : 0.f); // it is a thing in the car
}
void Hud::playing() {
    const OnAir& r = onAir;
    needle += (r.level - needle) * (1 - std::exp(-step * (r.level > needle ? 40.f : 9.f)));
    if (r.age > OnAir::kShown)
        return;
    const float a = smooth(OnAir::kShown, OnAir::kShown - .5f, r.age), wide = 250 * k;
    const bool song = !r.title.empty();
    const Box b = board(Side::Right, "radio", wide, (song ? 84 : 58) * k, ink::Rose, a);
    t.text(t.small, b.x, b.y + 22 * k, fit(t.small, r.station, wide - 90 * k), ink::Rose.fade(b.a));
    if (r.volume >= 0)
        t.text(t.small, b.x + wide, b.y + 22 * k, r.volume ? "Volume " + std::to_string(r.volume) : "Silent",
               ink::Dim.fade(b.a), 1);
    else // a needle for each slat, and none of them quite agree
        for (int i = 0; i < 12; ++i) {
            const float wave = .62f + .38f * std::sin(reel * (4.1f + .37f * float(i * 5 % 7)) + float(i) * 1.7f),
                        tall = (2 + 15 * clamp01(needle * 3.4f * wave)) * k;
            slab(b.x + wide - (float(12 - i) * 6.4f) * k, b.y + 23 * k - tall, 4 * k, tall, ink::Hot.fade(b.a));
        }
    if (song) {
        t.text(t.small, b.x, b.y + 48 * k, fit(t.small, r.title, wide), ink::Paper.fade(b.a));
        t.text(t.small, b.x, b.y + 71 * k, fit(t.small, r.artist, wide), ink::Dim.fade(b.a));
    } else
        t.text(t.small, b.x, b.y + 46 * k, fit(t.small, r.note, wide), ink::Dim.fade(b.a));
}
