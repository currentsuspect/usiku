#include "game/career.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
const PartInfo& info(Part p) {
    static const PartInfo all[kParts] = {
        {"engine", "Engine", "More pull from low down", 9000},
        {"turbo", "Turbo", "More power up high", 8000},
        {"gearbox", "Gearbox", "Closer gears, and it locks the rear harder", 6000},
        {"tyres", "Tyres", "Grip, everywhere, always", 7000},
        {"suspension", "Suspension", "Sits flatter, answers sooner", 5000},
        {"brakes", "Brakes", "Stop later than they do", 4500},
        {"weight", "Weight", "Out with the spare seats", 7500},
    };
    return all[size_t(p)];
}
long Career::repFor(int level) {
    const long n = level - 1;
    return 400 * n * n + 600 * n; // each level asks for more than the last
}
int Career::level() const {
    int l = 1;
    while (rep >= repFor(l + 1))
        ++l;
    return l;
}
long Career::price(Part p) const {
    const int have = parts[size_t(p)];
    return have >= kTop ? 0 : long(std::round(float(info(p).base) * std::pow(2.3f, float(have)) / 500)) * 500;
}
bool Career::buy(Part p) {
    const long cost = price(p);
    if (!cost || money < cost)
        return false;
    money -= cost;
    ++parts[size_t(p)];
    return true;
}
CarSpec Career::spec() const {
    auto k = [&](Part p) { return float(parts[size_t(p)]) / float(kTop); };
    CarSpec s;
    s.torque *= 1 + .38f * k(Part::Engine) + .30f * k(Part::Turbo);
    s.redline += 500 * k(Part::Turbo);
    s.engineI *= 1 - .22f * k(Part::Engine);
    s.final *= 1 - .07f * k(Part::Turbo); // the extra revs and power go into top speed, not into spinning wheels
    s.lsd += .16f * k(Part::Gearbox);
    for (int g = 2; g < 7; ++g)
        s.gears[g] = mix(s.gears[g], s.gears[g] * (1 + .05f * float(g - 2)), k(Part::Gearbox));
    s.muF *= 1 + .20f * k(Part::Tyres);
    s.muR *= 1 + .22f * k(Part::Tyres);
    const float firm = k(Part::Suspension);
    s.kF *= 1 + .30f * firm;
    s.kR *= 1 + .30f * firm;
    s.cF *= 1 + .28f * firm;
    s.cR *= 1 + .28f * firm;
    s.barF *= 1 + .35f * firm;
    s.barR *= 1 + .35f * firm;
    s.brake *= 1 + .30f * k(Part::Brakes);
    const float light = 1 - .15f * k(Part::Weight);
    s.mass *= light;
    s.ix *= light;
    s.iy *= light;
    s.iz *= light;
    return s;
}
float Career::rating() const {
    static const float worth[kParts] = {26, 22, 12, 30, 12, 12, 22};
    float r = 100;
    for (int p = 0; p < kParts; ++p)
        r += worth[p] * float(parts[size_t(p)]) / float(kTop) * 1.5f;
    return r;
}
bool Career::finish(const std::string& event, const Result& r) {
    Result& b = results[event];
    const bool first = b.place == 0;
    const bool better = first || r.place < b.place || (r.time > 0 && r.time < b.time) || r.score > b.score;
    b.place = first ? r.place : std::min(b.place, r.place);
    b.time = first || (r.time > 0 && r.time < b.time) ? r.time : b.time;
    b.score = std::max(b.score, r.score);
    return better;
}
bool Career::save(const std::string& file) const {
    const std::string fresh = file + ".new";
    {
        std::ofstream f(fresh, std::ios::trunc);
        f << "usiku 1\nmoney " << money << "\nrep " << rep << "\nkm " << km << "\nsky " << sky << "\nhue " << hue
          << "\nquality " << quality << "\nvolume " << volume << "\nautomatic " << automatic << "\nfullscreen "
          << fullscreen << '\n';
        for (int p = 0; p < kParts; ++p)
            f << "part " << info(Part(p)).key << ' ' << parts[size_t(p)] << '\n';
        for (auto& [id, r] : results)
            f << "result " << id << ' ' << r.place << ' ' << r.time << ' ' << r.score << '\n';
        for (auto& [id, n] : jobs)
            f << "job " << id << ' ' << n << '\n';
        for (auto& [id, n] : tapes)
            f << "tape " << id << ' ' << n << '\n';
        for (auto& [id, n] : dares)
            f << "dare " << id << ' ' << n << '\n';
        for (auto& [id, n] : rivals)
            f << "rival " << id << ' ' << n << '\n';
        f << "neon " << neon << "\npistol " << pistol << "\nshotgun " << shotgun << '\n';
        f.flush();
        if (!f)
            return false;
    }
    std::error_code e;
    std::filesystem::rename(fresh, file, e);
    return !e;
}
bool Career::load(const std::string& file) {
    std::ifstream f(file);
    std::string line, word;
    if (!std::getline(f, line) || line.rfind("usiku ", 0) != 0)
        return false;
    Career c;
    while (std::getline(f, line)) {
        std::istringstream in(line);
        in >> word;
        if (word == "money")
            in >> c.money;
        else if (word == "rep")
            in >> c.rep;
        else if (word == "km")
            in >> c.km;
        else if (word == "hue")
            in >> c.hue;
        else if (word == "sky")
            in >> c.sky;
        else if (word == "quality")
            in >> c.quality;
        else if (word == "volume")
            in >> c.volume;
        else if (word == "automatic")
            in >> c.automatic;
        else if (word == "fullscreen")
            in >> c.fullscreen;
        else if (word == "neon")
            in >> c.neon;
        else if (word == "pistol")
            in >> c.pistol;
        else if (word == "shotgun")
            in >> c.shotgun;
        else if (word == "job") {
            std::string id;
            int n = 0;
            if (in >> id >> n)
                c.jobs[id] = std::max(0, n);
        } else if (word == "tape") {
            std::string id;
            int n = 0;
            if (in >> id >> n && n > 0)
                c.tapes[id] = std::min(n, 2);
        } else if (word == "dare") {
            std::string id;
            int n = 0;
            if (in >> id >> n && n > 0)
                c.dares[id] = std::min(n, 9999);
        } else if (word == "rival") {
            std::string id;
            int n = 0;
            if (in >> id >> n && n > 0)
                c.rivals[id] = std::min(n, 99);
        } else if (word == "part") {
            std::string key;
            int n = 0;
            in >> key >> n;
            for (int p = 0; p < kParts; ++p)
                if (key == info(Part(p)).key)
                    c.parts[size_t(p)] = std::clamp(n, 0, kTop);
        } else if (word == "result") {
            std::string id;
            Result r;
            if (in >> id >> r.place >> r.time >> r.score)
                c.results[id] = r;
        } // words from a newer version are left alone
    }
    c.money = std::max(0L, c.money);
    c.rep = std::max(0L, c.rep);
    c.sky = std::isfinite(c.sky) && c.sky > 0 ? std::fmod(c.sky, 1e6f) : 0;
    c.neon = std::clamp(c.neon, 0, 4);
    c.pistol = std::clamp(c.pistol, 0, 999);
    c.shotgun = std::clamp(c.shotgun, 0, 999);
    c.quality = std::clamp(c.quality, 0, 2);
    c.volume = std::clamp(c.volume, 0, 10);
    *this = c;
    return true;
}
