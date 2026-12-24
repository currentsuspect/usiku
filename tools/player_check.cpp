// The radio itself, with music: a pretend link on the other side, real files, and an impatient listener. The
// loudspeaker is this program, which listens faster than time passes. Nothing is played aloud.
#include "app/deck.hpp"
#include "app/moments.hpp"
#include "app/radio.hpp"

#include <cmath>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <set>
#include <sndfile.h>
#include <unistd.h>
namespace {
namespace fs = std::filesystem;
int failed = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
    printf("%-72s %8.2f %8.2f  %s\n", what, a, b, ok ? "ok" : "FAIL");
    failed += !ok;
}
void tone(const fs::path& p, int format, int rate, int channels, float seconds, float size) {
    SF_INFO is{};
    is.samplerate = rate, is.channels = channels, is.format = format;
    SNDFILE* f = sf_open(p.c_str(), SFM_WRITE, &is);
    if (!f) {
        printf("cannot write %s: %s\n", p.c_str(), sf_strerror(nullptr));
        exit(1);
    }
    std::vector<float> b(size_t(int(seconds * float(rate)) * channels));
    for (size_t i = 0; i < b.size(); ++i)
        b[i] = size * float(std::sin(double(i / size_t(channels)) * 6.2831853 * 440 / rate));
    sf_write_float(f, b.data(), sf_count_t(b.size()));
    sf_close(f);
}
/// Half a minute that is soft until `drop` and loud from there.
void build(const fs::path& p, int format, int rate, float drop) {
    SF_INFO is{};
    is.samplerate = rate, is.channels = 2, is.format = format;
    SNDFILE* f = sf_open(p.c_str(), SFM_WRITE, &is);
    std::vector<float> b(size_t(rate) * 60);
    for (size_t i = 0; i < b.size(); ++i) {
        const float t = float(i / 2) / float(rate);
        b[i] = (t < drop ? .03f : .5f) * std::sin(t * 6.2831853f * 330);
    }
    sf_write_float(f, b.data(), sf_count_t(b.size()));
    sf_close(f);
}
/// The other side of the wire, in the words of docs/RADIO.md. $FAKE is where its songs are.
int link() {
    const std::string dir = getenv("FAKE");
    std::cout << "hello\t1\tPretend\n"
                 "station\tc\tThird\t2\nstation\ta\tFirst\t4\nstation\tb\tSecond\t4\nstation\tno\tNever\t1\n"
                 "song\td0\tNow\tAct\tAlbum\t30000\t900,9000\nsong\td1\tKept\tAct\tAlbum\t30000\t12000\n";
    for (int i = 0; i < 8; ++i)
        std::cout << "song\ts" << i << "\tSong " << i << "\tAct\tAlbum\t3000\t\n";
    std::cout << "song\tbad\tBroken\tAct\tAlbum\t3000\t\nsong\tlost\tLost\tAct\tAlbum\t3000\t\n"
                 "song\tfall\tFall\tAct\tAlbum\t3000\t\nready\n"
              << std::flush;
    int at[2]{};
    FILE* log = fopen((dir + "/said").c_str(), "a");
    for (std::string l; std::getline(std::cin, l);) {
        fprintf(log, "%s\n", l.c_str());
        fflush(log);
        if (l == "bye")
            break;
        if (l == "next\ta" || l == "next\tb") {
            const int s = l.back() - 'a', n = s * 4 + at[s]++ % 4;
            std::cout << "next\t" << l.back() << "\ts" << n << '\t' << dir << "/s" << n << (n % 2 ? ".flac" : ".wav")
                      << '\n';
        } else if (l == "next\tc")
            std::cout << "next\tc\td0\t" << dir << "/d0.flac\n";
        else if (l == "hit\tc")
            std::cout << "hit\tc\td1\t" << dir << "/d1.wav\n";
        else if (l == "play\tbad")
            std::cout << "play\tbad\t" << dir << "/said\n"; // a file, but no music
        else if (l == "play\tfall")
            exit(0); // and here it falls over
        else if (l.rfind("play\ts", 0) == 0)
            std::cout << "play\t" << l.substr(5) << '\t' << dir << '/' << l.substr(5) << ".wav\n";
        else if (l.rfind("heard", 0) != 0)
            std::cout << "sorry\t" << l << "\tno\n";
        std::cout << std::flush;
    }
    return 0;
}
int count(const fs::path& file, const std::string& what);
struct Listener {
    Cabin cabin{48000};
    Radio radio;
    std::vector<float> b = std::vector<float>(9600);
    double sum = 0, peak = 0;
    long n = 0;
    float clock = 0;
    Listener(const std::string& folder, const std::string& helper) : radio(cabin, folder, helper) { cabin.volume = 1; }
    /// Listens for up to so many seconds of music, or until `done`. A second passes in a fraction of one.
    /// It listens far faster than the player expects, so it waits for the music to be there: a real loudspeaker never
    /// has to. And it leaves the other program `rest` milliseconds to answer for every tenth of a second of silence.
    template <class F> bool until(float seconds, F done, unsigned rest = 25) {
        for (float s = 0; s < seconds; s += .1f) {
            radio.step(.1f);
            if (done())
                return true;
            for (int i = 0; i < 400 && radio.song >= 0 && cabin.deck.waiting() < 4800; ++i) { // or it is the end of it
                SDL_Delay(1);
                radio.step(0);
                if (done())
                    return true;
            }
            std::fill(b.begin(), b.end(), 0.f);
            cabin.render(b.data(), 4800);
            if (radio.song >= 0 && radio.at() > .3f)
                for (float x : b)
                    sum += double(x * x), peak = std::max(peak, double(std::fabs(x))), ++n;
            clock += .1f;
            SDL_Delay(radio.song < 0 ? rest : 1);
        }
        return false;
    }
    double loud() {
        const double l = 10 * std::log10(sum / double(std::max(1l, n)) + 1e-12);
        sum = 0, n = 0;
        return l;
    }
};
/// The same at the pace of a real loudspeaker, for what has to happen on time.
struct Clocked : Listener {
    using Listener::Listener;
    float before = 0, click = 0;
    int silent = 0;
    /// Listens until it gets loud, and says how long that took; -1 when it did not within `most` seconds.
    double drop(double most) {
        const Uint64 start = SDL_GetTicksNS();
        std::vector<float> out(480);
        for (int n = 0;; ++n) {
            const double due = n * .005, now = double(SDL_GetTicksNS() - start) * 1e-9;
            if (due > most)
                return -1;
            if (due > now)
                SDL_DelayNS(Uint64((due - now) * 1e9));
            if (n % 3 == 0)
                radio.step(.015f);
            std::fill(out.begin(), out.end(), 0.f);
            cabin.render(out.data(), 240);
            float top = 0;
            for (size_t i = 0; i < 240; ++i) {
                top = std::max(top, std::fabs(out[i * 2]));
                if (out[i * 2] != 0 && before != 0 && top < .1f)
                    click = std::max(click, std::fabs(out[i * 2] - before));
                before = out[i * 2];
            }
            silent += top < .002f;
            if (top > .1f)
                return due;
        }
    }
};
void moments() {
    Moments m;
    using Now = Moments::Now;
    const float dt = 1 / 60.f;
    auto run = [&](Now n, float seconds) { // how often it said something
        int said = 0;
        for (float t = 0; t < seconds; t += dt)
            said += m.step(n, dt).in > 0;
        return said;
    };
    int said = 0;
    float in = 0;
    for (float c = 3.6f; c > 0; c -= dt)
        if (const auto b = m.step({c, false, true, true}, dt); b.in > 0)
            ++said, in = b.in;
    check(said == 1 && in > 3.5f, "a race says once when it begins", said, double(in));
    run({0, false, true, true}, 5);
    check(m.step({3.6f, false, true, true}, dt).in > 0, "and again when it is run again");
    run({0, false, true, false}, 1);
    check(run({0, true, true, false}, 20) == 1, "so does a chase");
    run({0, false, true, false}, 30);
    check(run({0, true, true, false}, 20) == 0, "but not one after another");
    run({0, false, true, false}, 250);
    check(run({0, true, false, false}, 5) == 0, "nor on foot, where there is no radio");
}
/// Drops that land when they are wanted.
void hits(const fs::path& dir, const std::string& self) {
    build(dir / "d0.flac", SF_FORMAT_FLAC | SF_FORMAT_PCM_16, 44100, 9);
    build(dir / "d1.wav", SF_FORMAT_WAV | SF_FORMAT_PCM_16, 48000, 12);
    Clocked l("", self);
    Radio& r = l.radio;
    r.tune("c");
    const int now = 0, kept = 1;
    for (int i = 0; i < 40 && r.at() < .4f; ++i)
        l.drop(.2);
    check(r.song == now, "a song plays, still far from its drop", double(r.at()));
    l.silent = 0, l.click = 0;
    check(!r.hit(6, true), "a chase leaves a song alone that is about to hit by itself");
    check(r.hit(3.6f, false), "a race does not wait");
    double t = l.drop(5);
    check(std::fabs(t - 3.6) < .06, "and it hits on go", t);
    check(r.song == now && std::fabs(r.at() - 9) < .1, "in the song that was on", double(r.at()));
    check(l.silent == 0, "without a hole", l.silent);
    check(l.click < .012f, "or a click", double(l.click)); // the softest part moves by .003 from one to the next
    l.drop(.05); // the drop is behind it: now the one that was kept has to do it
    for (int i = 0; i < 1200 && count(dir / "said", "hit\tc") == 0; ++i)
        r.step(.02f), SDL_Delay(1);
    for (int i = 0; i < 50; ++i)
        r.step(.001f), SDL_Delay(2);
    check(r.hit(3.2f, true), "a chase takes the one that was kept");
    std::vector<float> b(480);
    float loud = 1;
    t = 0;
    for (const Uint64 s = SDL_GetTicksNS(); loud > .1f && t < 2; t = double(SDL_GetTicksNS() - s) * 1e-9) {
        std::fill(b.begin(), b.end(), 0.f);
        r.step(.005f), l.cabin.render(b.data(), 240), SDL_DelayNS(5000000);
        loud = *std::max_element(b.begin(), b.end());
    }
    const double u = l.drop(5);
    check(std::fabs(t + u - 3.2) < .08 && r.song == kept, "and that one hits on time too", t + u);
    for (int i = 0; i < 12; ++i) { // skipped at any moment of the change, it goes on
        r.hit(3, false), SDL_Delay(unsigned(i) * 2), r.step(.001f), r.skip();
        const Uint64 from = SDL_GetTicks();
        while (r.song < 0 && SDL_GetTicks() - from < 3000)
            r.step(.01f), SDL_Delay(2);
    }
    check(l.until(8, [&] { return r.song >= 0; }), "skipping in the middle of it does no harm");
    check(!r.hit(60, false), "what cannot be done is left alone");
    r.turn(-1);
    l.drop(.2);
    check(r.song != kept, "and the dial still turns");
}
int count(const fs::path& file, const std::string& what) {
    FILE* f = fopen(file.c_str(), "r");
    char l[300];
    int n = 0;
    while (f && fgets(l, sizeof l, f))
        n += std::string(l).rfind(what, 0) == 0;
    if (f)
        fclose(f);
    return n;
}
} // namespace
/// The end of the first night: the radio goes off with the engine, and what it does after that is not your doing.
void lateAt(const std::string& own, const std::string& self) {
    Listener l(own, self);
    const World w;
    Game g(w);
    g.drive();
    TapeDeck deck;
    l.radio.tune("b");
    auto goes = [&](float seconds) {
        for (float t = 0; t < seconds; t += .1f) {
            deck.step(g, l.radio);
            l.until(.1f, [] { return false; });
        }
    };
    goes(3);
    check(l.radio.tuned() == "b" && l.radio.song >= 0, "your own station plays on the way home");
    g.first = {Night::Beat::Still, 0};
    goes(1);
    check(!l.radio.on() && l.radio.song < 0 && l.cabin.hunting < .01f, "with the engine off it is off");
    g.first.age = Night::kStir + Night::kDark + .3f;
    goes(.3f);
    check(l.cabin.hunting > .7f, "noise on the line, though nobody touched it", l.cabin.hunting);
    g.first.age = Night::kStir + Night::kDark + 4;
    goes(1.5f);
    check(l.radio.alone() && l.radio.song >= 0 && l.radio.songs.all[size_t(l.radio.song)].title == "Usiku Mwema",
          "then the one song it has no business playing");
    check(l.cabin.hunting < .3f, "clear enough to know it", l.cabin.hunting);
    g.first.ended = g.first.age;
    goes(.5f);
    check(!l.radio.on() && l.radio.song < 0 && l.cabin.hunting < .01f, "and it stops at once");
    g.first = {Night::Beat::Page, 0};
    goes(1);
    check(!l.radio.on(), "it stays quiet while you write");
    g.first = {};
    goes(2);
    check(l.radio.tuned() == "b" && l.radio.song >= 0, "and in the morning it is an ordinary radio again");
}
int main(int, char** argv) {
    if (getenv("FAKE"))
        return link();
    const fs::path dir = fs::temp_directory_path() / ("usiku-player-" + std::to_string(getpid())), own = dir / "own";
    fs::create_directories(own);
    constexpr int kWav = SF_FORMAT_WAV | SF_FORMAT_PCM_16, kFlac = SF_FORMAT_FLAC | SF_FORMAT_PCM_16;
    for (int i = 0; i < 8; ++i) // every other one another kind of file, another rate, louder, softer, one ear or two
        tone(dir / ("s" + std::to_string(i) + (i % 2 ? ".flac" : ".wav")), i % 2 ? kFlac : kWav, i % 3 ? 44100 : 48000,
             i % 3 == 1 ? 1 : 2, 3, i % 2 ? .08f : .7f);
    tone(own / "Me - Mine.wav", kWav, 44100, 2, 2, .3f);
    const std::string self = fs::canonical(argv[0]).string();
    setenv("FAKE", dir.c_str(), 1);
    {
        Listener l("", self);
        Radio& r = l.radio;
        r.tune("b");
        check(l.until(8, [&] { return r.song >= 0; }) && r.songs.stations[size_t(r.station)].id == "b",
              "it comes on at the station of last time", double(l.clock));
        // Songs follow each other without a gap, whatever kind of file they are, all as loud as each other
        std::set<int> met;
        double lo = 0, hi = -99;
        for (int i = 0; i < 4; ++i) {
            const int was = r.song;
            met.insert(was);
            l.until(6, [&] { return r.song != was; });
            const double d = l.loud();
            lo = std::min(lo, d), hi = std::max(hi, d);
        }
        check(met.size() == 4, "one song leads to the next", double(met.size()));
        check(hi - lo < 1.5 && lo > -30, "loud ones and soft ones come out alike", lo, hi);
        check(l.until(3, [&] { return count(dir / "said", "heard\tb\ts") >= 3; }), "what was heard is told",
              count(dir / "said", "heard\tb\ts"));
        // The dial
        r.turn(-1);
        check(l.until(8, [&] { return r.song >= 0 && r.song < 4; }), "turn the dial and the other station plays");
        const int first = r.song;
        l.until(1, [] { return false; });
        r.skip();
        check(l.until(8, [&] { return r.song >= 0 && r.song != first; }), "skip, and the next one plays");
        r.back();
        check(l.until(8, [&] { return r.song == first; }), "back, and the last one does");
        r.play(r.songs.find("s6"));
        check(l.until(8, [&] { return r.song == r.songs.find("s6"); }), "ask for a song by name and it plays");
        check(l.until(8, [&] { return r.song >= 0 && r.song != r.songs.find("s6"); }), "then the station goes on");
        // A cassette: that one song, nothing after it, and nobody outside hears of it
        const auto end = [] { return false; };
        const int tape = r.songs.tape("t", "Taped", "Found", (dir / "s0.wav").string());
        check(r.songs.tape("t", "Taped", "Found", "") == tape && r.songs.stations.back().count == 1, "found once");
        const std::string dial = r.tuned();
        const int told = count(dir / "said", "heard\t");
        r.lone(tape, .5f);
        check(r.alone() && r.tuned() == dial, "a tape goes in, and the station is remembered");
        l.sum = 0, l.peak = 0;
        check(!l.until(.3f, [&] { return r.song >= 0; }) && l.peak < .001, "the player takes a moment");
        check(l.until(3, [&] { return r.song == tape; }), "then it plays");
        check(!r.hit(3, false), "nothing cuts into it");
        check(l.until(8, [&] { return !r.alone(); }) && !r.on(), "when it is over the radio is quiet");
        l.until(3, end);
        check(r.song < 0 && r.tuned() == dial, "and stays quiet", r.song);
        r.resume();
        check(l.until(8, [&] { return r.song >= 0; }) && r.tuned() == dial, "until it is wanted again");
        check(count(dir / "said", "heard\tt") == 0 && count(dir / "said", "heard\t") <= told + 2, "nobody is told");
        r.lone(tape, .2f), l.until(3, [&] { return r.song == tape; }), l.until(1, end);
        r.back();
        check(l.until(5, [&] { return r.song == tape; }) && r.at() < .5f, "back winds it to the start", double(r.at()));
        r.turn(1);
        check(!r.alone() && l.until(8, [&] { return r.song >= 0; }) && r.tuned() == dial, "the dial takes it out");
        r.lone(tape, .2f), l.until(3, [&] { return r.song == tape; });
        r.play(r.songs.find("s6"));
        check(l.until(8, [&] { return r.song == r.songs.find("s6"); }) && r.tuned() == dial, "so does another song");
        r.turn(-1);
        while (r.tuned() != dial)
            r.turn(-1);
        l.until(8, [&] { return r.song >= 0; });
        // Trouble
        r.play(r.songs.find("bad"));
        check(l.until(10, [&] { return r.song >= 0 && r.song != r.songs.find("bad"); }),
              "a broken file is passed over");
        r.play(r.songs.find("lost"));
        check(l.until(10, [&] { return r.song >= 0; }), "so is one that cannot be found");
        r.turn(1), r.turn(1);
        const int asked = count(dir / "said", "next\tno");
        l.until(20, [] { return false; });
        check(r.song < 0 && !r.trouble.empty(), "a dead station says so");
        check(count(dir / "said", "next\tno") - asked <= 5, "and is not pestered",
              count(dir / "said", "next\tno") - asked);
        r.turn(1); // the tapes, which came last
        check(r.tuned() == Songs::kTapes, "the tapes are a station of their own");
        r.turn(1);
        check(!r.on() && r.tuned() == "off", "after the last station comes off");
        l.until(1, [] { return false; });
        l.sum = 0, l.peak = 0;
        r.turn(1);
        // Somebody who cannot leave it alone
        unsigned dice = 5;
        for (int i = 0; i < 400; ++i) {
            dice = dice * 1103515245u + 12345u;
            switch ((dice >> 16) % 6) {
            case 0:
                r.turn(dice >> 20 & 1 ? 1 : -1);
                break;
            case 1:
                r.back();
                break;
            case 2:
                r.play(int((dice >> 20) % 7));
                break;
            default:
                r.skip();
            }
            l.until(float((dice >> 24) % 5) * .1f, [] { return false; }, 4);
        }
        while (r.songs.station("a") != r.station)
            r.turn(1);
        check(l.until(12, [&] { return r.song >= 0; }), "four hundred impatient knobs later it still plays");
        const int was = r.song;
        check(l.until(8, [&] { return r.song >= 0 && r.song != was; }), "and goes on by itself");
        // The other program falls over in the middle of a song
        r.play(r.songs.find("fall"));
        l.until(1, [] { return false; });
        r.skip(), r.turn(1), r.turn(-1);
        l.until(2, [] { return false; });
        check(true, "the other program may leave at any time");
    }
    check(count(dir / "said", "bye") == 0, "nobody says goodbye to somebody who has left");
    moments();
    hits(dir, self);
    lateAt(own.string(), self);
    {
        Listener l(own.string(), "/nowhere/at/all");
        check(l.until(8, [&] { return l.radio.song >= 0; }) && l.radio.songs.all[size_t(l.radio.song)].title == "Mine",
              "a folder of your own is enough");
        check(l.until(6, [&] { return l.radio.songs.all[0].ms > 0 && l.radio.at() > .5f; }),
              "and it learns how long a song is", l.radio.songs.all[0].ms);
    }
    {
        Listener l(own.string(), self);
        l.radio.tune("off");
        l.until(1, [] { return false; });
        check(!l.radio.on(), "off last time is off this time");
    }
    check(count(dir / "said", "bye") == 3, "and it does say goodbye");
    fs::remove_all(dir);
    puts(failed ? "the player is broken" : "ok");
    return failed;
}
