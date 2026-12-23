#include "app/radio.hpp"

#include <chrono>
#include <cmath>
#include <csignal>
#include <sndfile.h>
#include <utility>
namespace {
constexpr int kRate = 48000;
float swell(float a, float b, float x) {
    const float t = std::clamp((x - a) / (b - a), 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
/// How much to turn a song up or down so that all of them are as loud as each other: listened to in a dozen places.
/// The lowest bass is left out of it, since an ear hardly counts it.
float evened(SNDFILE* f, const SF_INFO& is) {
    constexpr int kPlaces = 12;
    const int n = is.samplerate / 3, ch = is.channels;
    std::vector<float> b(size_t(n * ch));
    float loud[kPlaces]{}, most = 0;
    asnd::Svf hp;
    hp.set(120, .7f, float(is.samplerate));
    for (int p = 0; p < kPlaces; ++p) {
        if (sf_seek(f, is.frames * (2 * p + 1) / (2 * kPlaces), SEEK_SET) < 0)
            break;
        const sf_count_t got = sf_readf_float(f, b.data(), n);
        double e = 0;
        for (sf_count_t i = 0; i < got; ++i) {
            const float x = hp.hp((b[size_t(i * ch)] + b[size_t(i * ch + ch - 1)]) * .5f);
            e += double(x * x);
        }
        loud[p] = got > 0 ? float(e / double(got)) : 0;
        most = std::max(most, loud[p]);
    }
    sf_seek(f, 0, SEEK_SET);
    float sum = 0;
    int counted = 0;
    for (float l : loud)
        if (l > most * .1f) // quiet passages are meant to be quiet
            sum += l, ++counted;
    return counted && most > 1e-7f ? std::clamp(.135f / std::sqrt(sum / float(counted)), .15f, 2.5f) : 1.f;
}
} // namespace
std::string Radio::findHelper() {
    if (const char* own = SDL_getenv("USIKU_RADIO"))
        return own;
    const char* home = SDL_GetUserFolder(SDL_FOLDER_HOME);
    const std::string p = home ? std::string(home) + ".local/bin/usiku-radio" : "";
    return !p.empty() && SDL_GetPathInfo(p.c_str(), nullptr) ? p : "";
}
Radio::Radio(Cabin& c, const std::string& dir, const std::string& program) : folder(dir), cabin(c) {
    if (!folder.empty())
        songs.folder(folder, unsigned(SDL_GetTicksNS() ^ SDL_GetPerformanceCounter()));
    if (!program.empty()) {
#ifdef SIGPIPE
        signal(SIGPIPE, SIG_IGN); // the other program may leave first
#endif
        const char* args[] = {program.c_str(), nullptr};
        helper = SDL_CreateProcess(args, true);
        if (!helper)
            fprintf(stderr, "no radio link: %s\n", SDL_GetError());
    }
    unpacker = std::thread([this] { unpack(); });
}
Radio::~Radio() {
    leave(false);
    quit = hurry = true;
    wake.notify_all();
    unpacker.join();
    if (helper) {
        say("bye");
        for (int i = 0; i < 25 && !SDL_WaitProcess(helper, false, nullptr); ++i)
            SDL_Delay(10);
        SDL_KillProcess(helper, true);
        SDL_DestroyProcess(helper);
    }
}
void Radio::say(const std::string& s) {
    if (SDL_IOStream* to = helper ? SDL_GetProcessInput(helper) : nullptr) {
        const std::string l = s + "\n";
        SDL_WriteIO(to, l.data(), l.size());
        SDL_FlushIO(to);
    }
}
void Radio::hear() {
    SDL_IOStream* from = helper ? SDL_GetProcessOutput(helper) : nullptr;
    if (!from)
        return;
    char b[16384];
    for (int turns = 0; turns < 4; ++turns) { // a long list arrives over several pictures, not in one
        const size_t n = SDL_ReadIO(from, b, sizeof b);
        if (!n) {
            if (SDL_GetIOStatus(from) == SDL_IO_STATUS_EOF && SDL_WaitProcess(helper, false, nullptr)) {
                SDL_DestroyProcess(helper); // it went away: the folder is still there
                helper = nullptr;
                asked.clear(), fetching = -1;
            }
            return;
        }
        for (size_t i = 0; i < n; ++i) {
            if (b[i] != '\n') {
                line += b[i];
                continue;
            }
            const Songs::Heard h = songs.hear(line);
            line.clear();
            using Said = Songs::Said;
            if (h.what == Said::Ready)
                told = true;
            else if ((h.what == Said::Next || h.what == Said::Play) && h.song >= 0) {
                songs.all[size_t(h.song)].file = h.file;
                if (h.what == Said::Next) {
                    asked.erase(h.about);
                    if (on() && h.about == songs.stations[size_t(station)].id && fetching < 0 && !coming)
                        give({h.song, h.file, 0});
                    else
                        kept[h.about] = {h.song, h.file, 0};
                } else if (h.song == fetching)
                    fetching = -1, give({h.song, h.file, 0});
            } else if (h.what == Said::Sorry) {
                if (asked.erase(h.about)) // it said no: wait before asking again, never in a hurry
                    retry = 6, trouble = "Nothing comes through.";
                if (h.song >= 0 && h.song == fetching)
                    fetching = -1, retry = 1, trouble = "That one does not come through.";
            }
        }
    }
}
void Radio::give(Job j) {
    trouble.clear();
    j.number = ++number;
    coming = true;
    {
        const std::lock_guard l(m);
        next = std::move(j);
        if (song < 0)
            hurry = true;
    }
    wake.notify_all();
}
void Radio::silence() {
    coming = false;
    fetching = -1;
    live = 0;
    song = -1;
    {
        const std::lock_guard l(m);
        next.reset();
        hurry = true;
    }
    wake.notify_all();
}
void Radio::ask() {
    Station& s = songs.stations[size_t(station)];
    if (!s.own.empty()) {
        const int n = songs.next(s);
        give({n, songs.all[size_t(n)].file, 0});
    } else if (const auto k = kept.find(s.id); k != kept.end()) {
        give(k->second);
        kept.erase(k);
    } else if (helper && asked.insert(s.id).second)
        say("next\t" + s.id);
}
void Radio::leave(bool mine) {
    if (song < 0 || !on())
        return;
    const Song& s = songs.all[size_t(song)];
    const int ms = int(at() * 1000);
    // Turning the dial says nothing against a song, unless most of it was heard: then it was a play like any other
    if (s.id.rfind("file:", 0) != 0 && (mine || ms * 2 > s.ms))
        say("heard\t" + songs.stations[size_t(station)].id + '\t' + s.id + '\t' + std::to_string(ms));
    if (before.empty() || before.back() != song)
        before.push_back(song);
    if (before.size() > 50)
        before.erase(before.begin());
    song = -1, live = 0;
}
float Radio::at() const {
    return song < 0 ? 0 : std::max(0.f, float(int(cabin.deck.played() - began)) / kRate);
}
void Radio::tune(const std::string& id) {
    off = id == "off";
    hoped = off ? "" : id;
}
void Radio::turn(int way) {
    const int n = int(songs.stations.size());
    touched = 0;
    if (!n)
        return;
    leave(false);
    silence();
    station = (station + 1 + way + n + 1) % (n + 1) - 1; // off lies between the last and the first
    off = station < 0;
    hoped.clear();
    trouble.clear();
    patience = .35f; // a dial passes over stations before it stops at one
    retry = 0;
}
void Radio::skip() {
    touched = 0;
    if (song < 0 || !on())
        return;
    leave(true);
    if (coming) { // the one after it is here already
        {
            const std::lock_guard l(m);
            hurry = true;
        }
        wake.notify_all();
    } else
        silence();
}
void Radio::back() {
    touched = 0;
    int to = song;
    if (song >= 0 && at() < 4 && !before.empty()) {
        to = before.back();
        before.pop_back();
        song = -1; // and this one does not go on the pile
    }
    if (to >= 0)
        play(to);
}
void Radio::play(int which) {
    touched = 0;
    if (which < 0 || size_t(which) >= songs.all.size() || songs.stations.empty())
        return;
    if (!on())
        station = 0, off = false;
    if (which != song)
        leave(false);
    silence();
    const Song& s = songs.all[size_t(which)];
    if (!s.file.empty() && SDL_GetPathInfo(s.file.c_str(), nullptr))
        give({which, s.file, 0});
    else
        fetching = which, say("play\t" + s.id);
}
void Radio::step(float dt) {
    since += dt, touched += dt;
    retry = std::max(0.f, retry - dt);
    hear();
    if (!on() && !off && !songs.stations.empty()) { // the station of last time, once it is known
        const int was = songs.station(hoped);
        if (was >= 0 || !asking())
            station = std::max(0, was), hoped.clear();
    }
    std::vector<News> all;
    {
        const std::lock_guard l(m);
        all.swap(news);
    }
    for (const News& n : all) {
        if (n.what == News::Began && n.number == number) {
            leave(true); // the one before ran out by itself
            song = n.song, live = n.number, began = n.frame, since = 0;
            coming = ran = false;
            if (Song& now = songs.all[size_t(song)]; !now.ms)
                now.ms = n.ms;
        } else if (n.what == News::Ran && n.number == live)
            ran = true;
        else if (n.what == News::Cut && n.number == live) // it was meant for the song before this one
            song = -1, live = 0;
        else if (n.what == News::Broke && n.number == number) {
            if (Song& s = songs.all[size_t(n.song)]; s.id.rfind("file:", 0) != 0)
                s.file.clear(); // it can be fetched again
            coming = false, retry = std::max(retry, .5f), trouble = "That one does not play.";
        }
    }
    patience = std::max(0.f, patience - dt);
    if (on() && !coming && fetching < 0 && patience <= 0 && retry <= 0) {
        const int ms = song < 0 ? 0 : songs.all[size_t(song)].ms;
        if (song < 0 || ran || (ms && float(ms) / 1000 - at() < 25)) // lined up while the last one ends
            ask();
    }
    // Near a hidden tape the music comes and goes, more so the closer it is
    flicker += dt;
    const float torn = tape * swell(.1f, .8f, std::sin(flicker * 7.3f) * std::sin(flicker * 2.1f + 1));
    cabin.hunting.store(!on() || empty() ? 0 : song < 0 ? 1 : .75f * torn, std::memory_order_relaxed);
}
void Radio::unpack() {
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
    while (!quit) {
        Job j;
        {
            std::unique_lock l(m);
            wake.wait(l, [&] { return quit || next || hurry; });
            if (quit)
                return;
            if (hurry.exchange(false))
                cabin.deck.cut();
            if (!next)
                continue;
            j = std::move(*next);
            next.reset();
        }
        one(j);
    }
}
void Radio::one(const Job& j) {
    SF_INFO is{};
    auto report = [&](News::What w) {
        const std::lock_guard l(m);
        news.push_back(
            {w, j.song, cabin.deck.written(), j.number, is.samplerate ? int(is.frames * 1000 / is.samplerate) : 0});
    };
    SNDFILE* f = sf_open(j.file.c_str(), SFM_READ, &is);
    if (!f || is.channels < 1 || is.channels > 8 || is.samplerate < 8000 || is.frames < 1) {
        fprintf(stderr, "radio: %s: %s\n", j.file.c_str(), sf_strerror(f));
        if (f)
            sf_close(f);
        report(News::Broke);
        return;
    }
    const float gain = is.seekable ? evened(f, is) : 1;
    const SDL_AudioSpec from{SDL_AUDIO_F32, is.channels, is.samplerate}, to{SDL_AUDIO_F32, 2, kRate};
    SDL_AudioStream* s = SDL_CreateAudioStream(&from, &to);
    SDL_SetAudioStreamGain(s, gain);
    std::vector<float> in(size_t(4096 * is.channels)), out(8192);
    report(News::Began);
    for (bool more = true; !hurry && !quit;) {
        const int got = SDL_GetAudioStreamData(s, out.data(), int(out.size() * sizeof(float)));
        if (got <= 0) {
            if (!more)
                break;
            const sf_count_t n = sf_readf_float(f, in.data(), 4096);
            if (n > 0)
                SDL_PutAudioStreamData(s, in.data(), int(size_t(n) * size_t(is.channels) * sizeof(float)));
            else
                SDL_FlushAudioStream(s), more = false;
            continue;
        }
        const int frames = got / int(2 * sizeof(float));
        for (int done_ = 0; done_ < frames && !hurry && !quit;) {
            done_ += cabin.deck.put(out.data() + done_ * 2, frames - done_);
            if (done_ < frames) { // full: more than a second lies ready, so there is time to sleep
                std::unique_lock l(m);
                wake.wait_for(l, std::chrono::milliseconds(120), [&] { return quit || hurry; });
            }
        }
    }
    SDL_DestroyAudioStream(s);
    sf_close(f);
    if (!quit)
        report(hurry ? News::Cut : News::Ran);
}
