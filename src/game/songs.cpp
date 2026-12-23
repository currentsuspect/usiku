#include "game/songs.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <random>
#include <tuple>
namespace fs = std::filesystem;
namespace {
std::vector<std::string> split(const std::string& s, char by) {
    std::vector<std::string> out(1);
    for (char c : s)
        if (c == by)
            out.emplace_back();
        else
            out.back() += c;
    return out;
}
bool isSong(const fs::path& p) {
    const std::string e = Songs::plain(p.extension().string());
    for (const char* k : {".flac", ".mp3", ".ogg", ".opus", ".wav", ".aiff", ".aif"})
        if (e == k)
            return true;
    return false;
}
Song named(const fs::path& p) { // "Somebody - Something.flac"
    Song s;
    s.file = p.string();
    s.id = "file:" + s.file;
    s.title = p.stem().string();
    if (const size_t dash = s.title.find(" - "); dash != std::string::npos) {
        s.artist = s.title.substr(0, dash);
        s.title = s.title.substr(dash + 3);
    }
    return s;
}
} // namespace
std::string Songs::plain(const std::string& s) {
    // The letters of U+00C0 to U+00FF without what stands over them; * where there is no such letter
    static constexpr char kBare[] = "aaaaaaaceeeeiiiidnooooo*ouuuuyts"
                                    "aaaaaaaceeeeiiiidnooooo*ouuuuyty";
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c == 0xC3 && i + 1 < s.size()) {
            const auto d = static_cast<unsigned char>(s[++i]);
            if (d >= 0x80 && d < 0xC0 && kBare[d - 0x80] != '*')
                out += kBare[d - 0x80];
        } else if (c == 0xE2 && i + 2 < s.size()) { // curly quotes and long dashes
            const auto d = static_cast<unsigned char>(s[i + 2]);
            i += 2;
            if (d == 0x98 || d == 0x99)
                out += '\'';
            else if (d >= 0x90 && d <= 0x95)
                out += '-';
        } else
            out += c >= 'A' && c <= 'Z' ? char(c + 32) : char(c);
    }
    return out;
}
void Songs::add(Song s) {
    if (s.id.empty() || known.contains(s.id))
        return;
    known[s.id] = int(all.size());
    all.push_back(std::move(s));
}
int Songs::find(const std::string& id) const {
    const auto i = known.find(id);
    return i == known.end() ? -1 : i->second;
}
int Songs::station(const std::string& id) const {
    for (size_t i = 0; i < stations.size(); ++i)
        if (stations[i].id == id)
            return int(i);
    return -1;
}
Songs::Heard Songs::hear(const std::string& line) {
    const std::vector<std::string> w = split(line, '\t');
    if (w[0] == "station" && w.size() >= 4) {
        if (!w[1].empty() && station(w[1]) < 0)
            stations.push_back({w[1], w[2], std::max(0, atoi(w[3].c_str())), {}, 0});
    } else if (w[0] == "song" && w.size() >= 6) {
        Song s{w[1], w[2], w[3], w[4], std::max(0, atoi(w[5].c_str())), {}, ""};
        if (w.size() > 6 && !w[6].empty())
            for (const std::string& d : split(w[6], ','))
                if (const int at = atoi(d.c_str()); at > 0 && at < s.ms)
                    s.drops.push_back(at);
        add(std::move(s));
    } else if (w[0] == "ready")
        return {Said::Ready, "", "", -1};
    else if (w[0] == "next" && w.size() >= 4)
        return {Said::Next, w[1], w[3], find(w[2])};
    else if (w[0] == "play" && w.size() >= 3)
        return {Said::Play, w[1], w[2], find(w[1])};
    else if (w[0] == "hit" && w.size() >= 4)
        return {Said::Hit, w[1], w[3], find(w[2])};
    else if (w[0] == "sorry")
        return {w.size() > 1 && w[1] == "hit" ? Said::NoHit : Said::Sorry, w.size() > 2 ? w[2] : "", "",
                w.size() > 2 ? find(w[2]) : -1};
    return {};
}
int Songs::drop(int song, int at, int lead) const {
    const Song& s = all[size_t(song)];
    for (int d : s.drops)
        if (d >= at + lead && (!s.ms || d + 15000 < s.ms))
            return d;
    return -1;
}
void Songs::folder(const std::string& path, unsigned seed) {
    std::error_code no;
    std::vector<fs::path> files, places{path};
    for (fs::directory_iterator i(path, no), end; !no && i != end; i.increment(no))
        if (std::error_code e; i->is_directory(e))
            places.push_back(i->path());
    std::sort(places.begin() + 1, places.end());
    std::mt19937 dice(seed);
    for (size_t n = 0; n < places.size(); ++n) {
        files.clear();
        std::error_code e;
        auto take = [&](const fs::directory_entry& f) {
            if (std::error_code q; f.is_regular_file(q) && isSong(f.path()))
                files.push_back(f.path());
        };
        if (n == 0)
            for (fs::directory_iterator i(places[n], e), end; !e && i != end; i.increment(e))
                take(*i);
        else // albums inside a station are part of it
            for (fs::recursive_directory_iterator i(places[n], fs::directory_options::skip_permission_denied, e), end;
                 !e && i != end; i.increment(e))
                take(*i);
        if (files.empty())
            continue;
        std::sort(files.begin(), files.end()); // folders come in any order; the shuffle should not depend on it
        Station s{"folder:" + (n ? places[n].filename().string() : ""),
                  n ? places[n].filename().string() : "My songs",
                  int(files.size()),
                  {},
                  0};
        for (const fs::path& f : files) {
            add(named(f));
            s.own.push_back(find("file:" + f.string()));
        }
        std::shuffle(s.own.begin(), s.own.end(), dice);
        stations.push_back(std::move(s));
    }
}
int Songs::tape(const std::string& id, const std::string& title, const std::string& from, const std::string& file) {
    const std::string whole = "file:tape:" + id; // nobody outside is told about it
    if (const int had = find(whole); had >= 0)
        return had;
    add({whole, title, from, "Tapes", 0, {}, file});
    int s = station(kTapes);
    if (s < 0) {
        s = int(stations.size());
        stations.push_back({kTapes, "Tapes", 0, {}, 0});
    }
    Station& t = stations[size_t(s)];
    t.own.push_back(int(all.size()) - 1), ++t.count;
    return t.own.back();
}
int Songs::next(Station& s) {
    return s.own.empty() ? -1 : s.own[s.at++ % s.own.size()];
}
std::vector<int> Songs::search(const std::string& words) const {
    while (keys.size() < all.size()) {
        const Song& s = all[keys.size()];
        keys.push_back({plain(s.title), plain(s.artist), plain(s.album)});
    }
    std::vector<std::string> want;
    for (std::string& w : split(plain(words), ' '))
        if (!w.empty())
            want.push_back(std::move(w));
    std::vector<std::pair<int, int>> found; // how close, which
    for (size_t i = 0; i < all.size(); ++i) {
        const Key& k = keys[i];
        int close = 0;
        for (const std::string& w : want) {
            auto in = [&](const std::string& where, int worth) { // the start of a word says more than its middle
                const size_t p = where.find(w);
                return p == std::string::npos ? 0 : p == 0 ? worth + 2 : where[p - 1] == ' ' ? worth + 1 : worth;
            };
            const int best = std::max({in(k.title, 7), in(k.artist, 6), in(k.album, 1)});
            if (!best) {
                close = -1;
                break;
            }
            close += best;
        }
        if (const std::string whole = plain(words); close >= 0 && !whole.empty()) // somebody's name, or a title, begun
            close += k.title.rfind(whole, 0) == 0 ? 60 : k.artist.rfind(whole, 0) == 0 ? 50 : 0;
        if (close >= 0)
            found.push_back({close, int(i)});
    }
    std::sort(found.begin(), found.end(), [&](auto& a, auto& b) {
        const Key &p = keys[size_t(a.second)], &q = keys[size_t(b.second)];
        if (a.first != b.first)
            return a.first > b.first;
        return std::tie(p.artist, p.title, a.second) < std::tie(q.artist, q.title, b.second);
    });
    std::vector<int> out;
    out.reserve(found.size());
    for (auto& f : found)
        out.push_back(f.second);
    return out;
}
