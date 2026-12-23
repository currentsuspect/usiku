#include "game/talk.hpp"
namespace {
float beat(char c) {
    return c == '.' || c == '?' || c == '!' ? .34f : c == ',' || c == ':' ? .17f : 0;
}
constexpr float kLetter = 1 / 30.f;
} // namespace
size_t Talk::heard(const std::string& s, float seconds) {
    float t = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) == 0x80)
            continue; // a letter comes whole
        t += kLetter + (i ? beat(s[i - 1]) : 0);
        if (t > seconds)
            return i;
    }
    return s.size();
}
float Talk::lasts(const std::string& s) {
    float t = 0;
    for (size_t i = 0; i < s.size(); ++i)
        t += kLetter + (i ? beat(s[i - 1]) : 0);
    return t;
}
float Talk::voice() const {
    if (!on() || said())
        return 0;
    const std::string& s = words();
    const size_t n = shown();
    if (n > 0 && beat(s[n - 1]) > 0)
        return 0; // drawing breath
    const float syllable = std::fabs(std::sin(age * 11.3f + float(at))) * (.65f + .35f * std::sin(age * 4.1f));
    return clamp01(.15f + .85f * syllable);
}
void Talk::begin(Chat c, V3 where) {
    if (c.all.empty())
        return;
    chat = std::move(c);
    them = where;
    going = true;
    left = false;
    idle = Say::None;
    end = End::None;
    kept.clear();
    no = false;
    been = 0;
    ++cuts;
    to(0);
}
void Talk::stop(End why) {
    if (!going)
        return;
    going = false;
    end = why;
    left = why == End::Walked;
    over = 0;
}
void Talk::to(int next) {
    if (next < 0 || size_t(next) >= chat.all.size())
        return stop(End::Said);
    at = next;
    answer = -1;
    age = 0;
    pick = 0;
    ++cuts;
}
void Talk::key(Key k) {
    if (!going)
        return;
    if (k == Key::Leave)
        return stop(End::Walked);
    if (k != Key::Go) {
        if (const int n = int(now().replies.size()); asks())
            pick = (pick + (k == Key::Down ? 1 : n - 1)) % n;
        return;
    }
    if (!said()) { // heard enough: the rest of it at once
        age = lasts(words()) + .01f;
        return;
    }
    if (mine()) {
        const Reply r = now().replies[size_t(answer)];
        if (r.to < 0)
            return stop(r.yes ? End::Yes : End::Said);
        return to(r.to);
    }
    if (now().replies.empty())
        return to(now().to < 0 ? -1 : at + std::max(1, now().to));
    answer = pick;
    age = 0;
    ++cuts;
    for (const Reply& r : now().replies)
        no = no || (r.yes && !now().replies[size_t(answer)].yes);
    if (const Reply& r = now().replies[size_t(answer)]; !r.keeps.empty())
        kept.push_back(r.keeps);
}
void Talk::say(int which) {
    if (!asks() || which < 0 || size_t(which) >= now().replies.size())
        return;
    pick = which;
    key(Key::Go);
}
void Talk::step(float dt) {
    over += dt;
    host.speaks(!on() ? idle : mine() ? Say::Listen : now().how, mine() ? 0 : voice(), dt);
    if (!going)
        return;
    age += dt;
    been += dt;
    quiet = asks() ? quiet + dt : 0;
    // Nobody is hurried into an answer; everything else goes on by itself once it has been read
    if (!asks() && age > lasts(words()) + (mine() ? .45f : 1.1f + .012f * float(words().size())))
        key(Key::Go);
}
