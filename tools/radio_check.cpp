// The car radio without a radio: what the other side may say, finding a song, and what is heard from where.
#include "audio/cabin.hpp"
#include "audio/sound.hpp"
#include "game/songs.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <thread>
#include <unistd.h>
namespace {
constexpr float kRate = 48000;
int failed = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
    printf("%-72s %8.2f %8.2f  %s\n", what, a, b, ok ? "ok" : "FAIL");
    failed += !ok;
}
struct Loud {
    double low = 0, high = 0, left = 0, right = 0, peak = 0;
};
/// Two seconds of a bass note and a high one, heard from wherever `set` puts you.
template <class F> Loud heard(F set) {
    Cabin c(kRate);
    c.volume = 1;
    set(c);
    asnd::Svf lo, hi;
    lo.set(300, .7f, kRate), hi.set(3000, .7f, kRate);
    Loud l;
    std::vector<float> in(960), out(960);
    int t = 0;
    for (int k = 0; k < 200; ++k) {
        for (int i = 0; i < 480; ++i, ++t)
            in[size_t(i) * 2] = in[size_t(i) * 2 + 1] = float(.2 * std::sin(2 * 3.14159265 * 80 * t / kRate) +
                                                              .2 * std::sin(2 * 3.14159265 * 6000 * t / kRate));
        c.deck.put(in.data(), 480);
        std::fill(out.begin(), out.end(), 0.f);
        c.render(out.data(), 480);
        for (size_t i = 0; i < 480; ++i) {
            const float a = out[i * 2], b = out[i * 2 + 1], m = (a + b) / 2, q = lo.lp(m), h = hi.hp(m);
            if (!std::isfinite(a) || !std::isfinite(b))
                l.peak = 99;
            l.peak = std::max({l.peak, double(std::fabs(a)), double(std::fabs(b))});
            if (k > 60)
                l.low += double(q * q), l.high += double(h * h), l.left += double(a * a), l.right += double(b * b);
        }
    }
    return l;
}
double db(double a, double b) {
    return 10 * std::log10((a + 1e-9) / (b + 1e-9));
}
void words() {
    Songs s;
    using Said = Songs::Said;
    for (const char* l : {"hello\t1\tTunes", "station\tfor-you\tFor You\t3", "station\tfor-you\tTwice\t3",
                          "station\tbroken", "song\ta\tDéjà Vu\tBeyoncé\tB'Day\t240000\t1360,67500,999999",
                          "song\tb\tThe Night\tÀsa\tBeyond\t1000\t", "song\tc\tNight Night\tZed\tNight\t1000",
                          "song\ta\tAgain\tX\tY\t1", "song\tshort", "", "\t\t\t", "nonsense\t1"})
        check(s.hear(l).what == Said::Nothing,
              l[0] && l[0] != '\t' ? "a line is taken in" : "an empty line is nothing");
    check(s.all.size() == 3 && s.stations.size() == 1, "songs and stations count once, broken ones never",
          double(s.all.size()), double(s.stations.size()));
    check(s.all[0].drops == std::vector<int>{1360, 67500}, "drops outside the song are left out");
    check(s.hear("ready").what == Said::Ready, "ready is ready");
    const auto n = s.hear("next\tfor-you\tb\t/some/where.flac");
    check(n.what == Said::Next && n.song == 1 && n.about == "for-you" && n.file == "/some/where.flac",
          "what comes next");
    check(s.hear("next\tfor-you\tnobody\t/x").song == -1, "a song nobody told of is no song");
    check(s.hear("sorry\tplay\tc\twhy").song == 2, "sorry says about what");
    check(s.search("deja beyonce") == std::vector<int>{0}, "accents and capitals make no difference");
    check(s.search("night").size() == 2 && s.search("night")[0] == 2, "the closest comes first");
    check(s.search("").size() == 3 && s.search("")[0] == 1, "without words it is all of them, by artist");
    s.hear("song\td\tHeart (Zed Mix)\tSomebody\tNight\t1000");
    s.hear("song\te\tAaa Zed Zed\tSomebody\tNight\t1000");
    check(s.search("zed")[0] == 2, "somebody's own songs come before those that only name them");
    check(s.search("night xyz").empty(), "every word has to be there");
}
void folder() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / ("usiku-radio-" + std::to_string(getpid()));
    fs::create_directories(dir / "Late" / "An album");
    fs::create_directories(dir / "Empty");
    auto file = [&](const fs::path& p) { std::ofstream(dir / p) << "x"; };
    for (int i = 0; i < 9; ++i)
        file(fs::path("Late") / ("Act " + std::to_string(i) + " - Song.MP3"));
    file(fs::path("Late") / "An album" / "Deep.flac");
    file("Loose.ogg"), file("cover.jpg");
    Songs s;
    s.folder(dir.string(), 5);
    check(s.stations.size() == 2 && s.stations[0].name == "My songs" && s.stations[1].name == "Late",
          "a folder is a station, and an empty one is not", double(s.stations.size()));
    std::set<int> met;
    for (int i = 0; i < 10; ++i)
        met.insert(s.next(s.stations[1]));
    check(met.size() == 10, "each song once before any comes again", double(met.size()));
    const auto a = s.search("act 3");
    check(a.size() == 1 && s.all[size_t(a[0])].title == "Song" && s.all[size_t(a[0])].artist == "Act 3",
          "a file's name says who and what");
    Songs none;
    none.folder((dir / "nowhere").string(), 5);
    check(none.all.empty(), "no folder is no songs");
    fs::remove_all(dir);
}
void places() {
    const Loud in = heard([](Cabin&) {}), by = heard([](Cabin& c) { c.inside = 0, c.far = 2; }),
               off = heard([](Cabin& c) { c.inside = 0, c.far = 25; }),
               open = heard([](Cabin& c) { c.inside = .8f, c.far = 1.5f; }),
               left = heard([](Cabin& c) { c.inside = 0, c.far = 3, c.pan = -1; }),
               worn = heard([](Cabin& c) { c.worn = 1; }), quiet = heard([](Cabin& c) { c.volume = 0; });
    check(std::fabs(db(in.low, in.high)) < 1, "in the seat it is the song and nothing else", db(in.low, in.high));
    check(db(by.low, by.high) > 25, "through the door only the bass gets out", db(by.low, by.high));
    check(db(in.low, by.low) > 1 && db(in.low, by.low) < 15, "and it is still music beside the car",
          db(in.low, by.low));
    check(db(open.high, by.high) > 15, "an open door lets the top out", db(open.high, by.high));
    check(db(by.low, off.low) > 15, "walk away and it goes", db(by.low, off.low));
    check(db(left.left, left.right) > 8, "it stays where the car is", db(left.left, left.right));
    check(db(worn.high, worn.low) > 3, "a beaten car has a thin radio", db(worn.high, worn.low));
    check(quiet.peak < 1e-4, "off is off", quiet.peak);
    for (const Loud& l : {in, by, off, open, left, worn})
        if (l.peak > 1.2)
            check(false, "nothing blows up", l.peak);
    // Held: it stops without a click, and goes on from the same place
    Cabin c(kRate);
    c.volume = 1;
    std::vector<float> one(size_t(48000) * 2, .5f), out(960);
    c.deck.put(one.data(), 48000);
    float was = 0, jump = 0;
    for (int k = 0; k < 60; ++k) {
        c.play = k < 20 || k >= 40;
        std::fill(out.begin(), out.end(), 0.f);
        c.render(out.data(), 480);
        for (size_t i = 0; i < 480; ++i)
            jump = std::max(jump, std::fabs(out[i * 2] - was)), was = out[i * 2];
    }
    check(jump < .02f, "holding it never clicks", double(jump));
    check(c.deck.played() < 480 * 52, "held music waits", double(c.deck.played()) / 480);
}
/// How loud six seconds of the car and the road are in dB, all of it and only what a small loudspeaker plays.
struct Road {
    double all, shop;
};
Road road(float rpm, float load, float speed, float town, float music, bool running = true) {
    CarSound s(kRate);
    Hear h;
    h.dark = 0, h.village = town, h.music = music, h.running = running ? 1.f : 0.f;
    h.rpm = rpm, h.load = load, h.throttle = load, h.speed = speed;
    asnd::Svf band;
    band.set(950, 1.5f, kRate);
    std::vector<float> b(960);
    double e = 0, m = 0;
    for (int k = 0; k < 800; ++k) {
        s.render(h, b.data(), 480);
        for (size_t i = 0; i < 480 && k >= 200; ++i) {
            const double x = b[i * 2], y = band.bp(b[i * 2]);
            e += x * x, m += y * y;
        }
    }
    return {10 * std::log10(e / 288000 + 1e-12), 10 * std::log10(m / 288000 + 1e-12)};
}
/// A song as the player hands it over, evened out, with the knob where it is when nobody has touched it.
double song(float at, float far) {
    Cabin c(kRate);
    c.volume = turned(at), c.inside = far > 0 ? 0.f : 1.f, c.far = far;
    asnd::Noise n{7};
    float low = 0;
    std::vector<float> in(960), out(960);
    double had = 0, e = 0;
    for (int k = 0; k < 500; ++k) {
        for (size_t i = 0; i < 480; ++i)
            low += .12f * (n() - low), in[i * 2] = in[i * 2 + 1] = low * .97f, had += double(in[i * 2] * in[i * 2]);
        c.deck.put(in.data(), 480);
        std::fill(out.begin(), out.end(), 0.f);
        c.render(out.data(), 480);
        for (size_t i = 0; i < 480 && k >= 100; ++i)
            e += double(out[i * 2] * out[i * 2]);
    }
    // Real songs come out of evened() at about -16 dB
    return 10 * std::log10(e / 192000) - 10 * std::log10(had / 240000) - 16;
}
void balance() {
    const double seat = song(.7f, 0), by = song(.7f, 2), cruise = road(3200, .35f, 27.8f, .8f, 1).all,
                 flat = road(5800, 1, 27.8f, .8f, 1).all;
    check(seat - cruise > 8, "at a hundred you listen to the song, not to the car", seat, cruise);
    check(seat - flat > 3, "and foot down it is still in front", seat, flat);
    check(seat - flat < 12, "but the car is there", seat - flat);
    check(seat - by > 9, "a shut door still keeps most of it in", seat, by);
    const double shop = road(900, 0, 0, 1, 0, false).shop, own = road(900, 0, 0, 1, 1, false).shop,
                 none = road(900, 0, 0, 0, 0, false).shop;
    check(shop - none > 3, "a shop has its radio on", shop, none);
    // The wind blows differently each time, by less than a dB
    check(shop - own > 10 && own - none < 1, "and you do not hear it over your own", own, none);
}
void limit() {
    Limiter l;
    std::vector<float> b(48000 * 2 * 2);
    for (size_t i = 0; i < b.size() / 2; ++i) // half a second each: soft, twice too loud, soft
        b[i * 2] = b[i * 2 + 1] = (i / 24000 == 1 ? 2.f : .5f) * std::sin(float(i) * .0288f);
    const std::vector<float> was = b;
    for (size_t at = 0; at < b.size() / 2; at += 480)
        l.render(b.data() + at * 2, 480);
    float peak = 0, bent = 0, changed = 0;
    for (size_t i = Limiter::kAhead; i < b.size() / 2; ++i) {
        const float x = was[(i - Limiter::kAhead) * 2], y = b[i * 2];
        peak = std::max(peak, std::fabs(y));
        if (i < 23900)
            changed = std::max(changed, std::fabs(y - x));
        if (i > 30000 && i < 47000) // turned down as a whole, not flattened on top
            bent = std::max(bent, std::fabs(y - x * Limiter::kTop / 2));
    }
    check(peak < .93f, "all together stays under full scale", double(peak));
    check(changed < 1e-5f, "what fits is left alone", double(changed));
    check(bent < .03f, "too loud is turned down, not bent", double(bent));
}
void deck() { // two threads, half a minute of music, cut now and then: always in order, never a sample out of place
    Deck d;
    std::atomic<bool> done{false};
    std::thread w([&] {
        float s[256];
        unsigned at = 0;
        for (int k = 0; k < 12000; ++k) {
            for (int i = 0; i < 128; ++i)
                s[i * 2] = s[i * 2 + 1] = float(at + unsigned(i));
            for (int n = 0; n < 128;) {
                const int did = d.put(s + n * 2, 128 - n);
                n += did;
                if (!did)
                    std::this_thread::yield();
            }
            at += 128;
            if (k % 1000 == 999)
                d.cut();
        }
        done = true;
    });
    float s[200], last = -1;
    long got = 0, wrong = 0;
    while (!done || d.waiting() > 0) {
        const int n = d.take(s, 100);
        if (!n)
            std::this_thread::yield();
        for (int i = 0; i < n; ++i, ++got) {
            wrong += s[i * 2] <= last || s[i * 2] != s[i * 2 + 1];
            last = s[i * 2];
        }
        if (d.waiting() == 0 && done)
            break;
    }
    w.join();
    check(wrong == 0 && got > 100000, "the deck keeps its order between two threads", double(got), double(wrong));
}
} // namespace
int main() {
    words();
    folder();
    places();
    balance();
    limit();
    deck();
    puts(failed ? "the radio is broken" : "ok");
    return failed;
}
