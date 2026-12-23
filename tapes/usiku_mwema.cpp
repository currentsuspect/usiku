// "Usiku Mwema", the first tape. A sketch: 78 beats a minute, D flat, a guitar that keeps walking and a tune with room
// for five syllables, u-si-ku mwe-ma. Writes the song to the file it is given, and says what is wrong with it if
// anything is.
#include "band.hpp"

#include <algorithm>
#include <cstdio>
#include <future>
#include <sndfile.h>
#include <string>
using namespace band;
namespace {
constexpr float kBeat = 60 / 78.f, kBar = 4 * kBeat;
constexpr int kBars = 56; // and one last chord
struct Chord {
    float root;
    std::array<float, 4> top;
};
constexpr Chord kWalk[4] = {{30, {58, 61, 65, 68}},  // G flat, with everything on it
                            {32, {54, 60, 65, 70}},  // A flat thirteenth
                            {29, {56, 60, 63, 68}},  // F minor
                            {34, {56, 61, 65, 72}}}; // B flat minor ninth
constexpr Chord kAway[4] = {{39, {54, 58, 61, 65}},  // E flat minor
                            {32, {54, 58, 61, 63}},  // A flat, held back
                            {37, {53, 56, 60, 63}},  // D flat: home
                            {34, {56, 62, 65, 71}}}; // and out again
constexpr Chord kHome = {37, {56, 60, 63, 65}};
/// The parts of the song, by bar.
bool guitarIn(int b) {
    return b >= 4 && b != 28 && b != 29;
}
bool bassIn(int b) {
    return b >= 8 && b < 52;
}
bool beatIn(int b) {
    return (b >= 12 && b < 28) || (b >= 36 && b < 52);
}
bool bridge(int b) {
    return b >= 28 && b < 36;
}
/// Sixteenths lean: every second one comes a little late.
float step(int bar, float sixteenth) {
    const int whole = int(sixteenth);
    return float(bar) * kBar + (sixteenth + (whole % 2 ? .17f : 0.f)) * kBeat / 4;
}
} // namespace
int main(int argc, char** argv) {
    if (argc < 2)
        return puts("usiku_mwema <file.flac>"), 1;
    const float seconds = float(kBars) * kBar + 7;
    asnd::Noise dice(7);
    auto near = [&](float much) { return much * dice(); };
    std::vector<Note> piano, picked, low, tune, second;
    std::array<std::vector<Note>, 4> choir;
    std::vector<Beat> kit;
    for (int b = 0; b <= kBars; ++b) {
        const Chord& c = b == kBars ? kHome : bridge(b) ? kAway[b % 4] : kWalk[b % 4];
        // Piano: rolled on the one, answered just before the three
        for (size_t i = 0; i < 4; ++i) {
            const float roll = .016f * float(i) + near(.003f);
            if (b == kBars) {
                piano.push_back({step(b, 0) + roll * 3, 5, c.top[i], .5f});
                continue;
            }
            piano.push_back({step(b, 0) + roll + .004f, kBeat * 2.2f, c.top[i], .52f + near(.05f)});
            if (i > 0)
                piano.push_back({step(b, 10) + roll * .5f, kBeat * (b % 2 ? .9f : 1.35f), c.top[i], .36f + near(.05f)});
        }
        if (b == kBars) {
            low.push_back({step(b, 0), 4, 37, .7f});
            picked.push_back({step(b, 2), 4, 80, .4f, .2f});
            break;
        }
        // Guitar: the thumb walks, the fingers go round it, and every fourth bar runs down to where it started
        if (guitarIn(b)) {
            static constexpr int kRound[16] = {0, -1, 2, 3, 1, -1, 3, 2, 0, 3, -1, 2, 1, 3, 2, -1};
            static constexpr float kRun[8] = {80, 77, 75, 73, 72, 70, 68, 65};
            const bool run = b % 4 == 3 && !bridge(b);
            for (int s = 0; s < 16; ++s) {
                if (run && s >= 8) {
                    picked.push_back({step(b, float(s)) + near(.004f), .30f, kRun[s - 8], .46f + near(.06f), .24f});
                    continue;
                }
                if (kRound[s] < 0)
                    continue;
                const float up = kRound[s] == 0 ? 0.f : 12.f, much = (s % 4 == 0 ? .50f : .36f) + near(.05f);
                picked.push_back({step(b, float(s)) + near(.004f), kRound[s] == 0 ? .9f : .42f,
                                  c.top[size_t(kRound[s])] + up, much, kRound[s] == 0 ? -.12f : .24f});
            }
        }
        // Bass: under the kick, with a step towards wherever it goes next
        if (bassIn(b)) {
            const Chord& n = b + 1 == kBars ? kHome : bridge(b + 1) ? kAway[(b + 1) % 4] : kWalk[(b + 1) % 4];
            const float up = b % 2 ? 7.f : 12.f, lead = n.root > c.root ? n.root - 1 : n.root + 2;
            low.push_back({step(b, 0), kBeat * (bridge(b) ? 3.2f : 1.55f), c.root, .92f});
            if (!bridge(b)) {
                low.push_back({step(b, 7), kBeat * .22f, c.root + up, .62f});
                low.push_back({step(b, 10), kBeat * 1.0f, c.root, .82f});
            }
            low.push_back({step(b, 14.5f), kBeat * .33f, lead, .60f});
        }
        // Drums: late by a hair, so that it sits back
        const float lazy = .011f;
        if (beatIn(b)) {
            for (float s : {0.f, 7.f, 10.f})
                kit.push_back({step(b, s), Hit::Kick, s == 7 ? .62f : .95f});
            for (float s : {4.f, 12.f})
                kit.push_back({step(b, s) + lazy, Hit::Snare, .60f + near(.04f)});
            if (b % 2)
                kit.push_back({step(b, 15) + lazy, Hit::Snare, .15f});
            for (int s = 0; s < 16; s += 2)
                kit.push_back({step(b, float(s)) + near(.003f), b % 4 == 3 && s == 14 ? Hit::Open : Hit::Hat,
                               (s % 4 ? .52f : .34f) + near(.07f)});
            if (b % 4 == 1)
                kit.push_back({step(b, 11), Hit::Hat, .22f});
        } else if (b >= 8 && b < 52)
            for (float s : {4.f, 12.f})
                kit.push_back({step(b, s) + lazy, Hit::Rim, .42f});
        if (b >= 8 && b < 52)
            for (int s = 0; s < 16; ++s)
                kit.push_back({step(b, float(s)) + near(.004f), Hit::Shaker, (s % 4 == 2 ? .40f : .17f) + near(.05f)});
        if (b == 35)
            for (int s = 8; s < 16; ++s)
                kit.push_back({step(b, float(s)), Hit::Snare, .14f + .05f * float(s - 8)});
        // The bridge is held up by people humming
        if (bridge(b) || b == 52 || b == 53)
            for (size_t i = 0; i < 4; ++i)
                if (bridge(b) || i % 2)
                    choir[i].push_back({step(b, 0), kBar * .97f, c.top[i], .5f});
    }
    // The tune: u-si-ku mwe-ma, twice, and then somewhere to put it down
    struct Sung {
        float beat, lasts, key;
    };
    static constexpr Sung kTune[] = {{.5f, .45f, 68},    {1, .72f, 73},     {1.75f, .45f, 72}, {2.25f, .95f, 70},
                                     {3.25f, 1.6f, 68},  {8.5f, .45f, 68},  {9, .72f, 75},     {9.75f, .45f, 73},
                                     {10.25f, .95f, 72}, {11.25f, .9f, 68}, {12.5f, .45f, 70}, {13, .45f, 72},
                                     {13.5f, 2.1f, 73}};
    for (int from : {16, 24, 36, 40, 44, 48, 52})
        for (const Sung& s : kTune) {
            const float at = float(from) * kBar + s.beat * kBeat + near(.008f);
            tune.push_back({at, s.lasts * kBeat, s.key, from == 52 ? .55f : .8f});
            if (from >= 44 && from < 52) { // a third below, inside the key
                const int k = int(s.key);
                second.push_back({at + .015f, s.lasts * kBeat,
                                  float(k == 68   ? 65
                                        : k == 70 ? 66
                                        : k == 72 ? 68
                                        : k == 73 ? 70
                                                  : 72),
                                  .55f});
            }
        }
    // They play at the same time, each in a room of their own
    auto alone = [&](auto play) {
        return std::async(std::launch::async, [=] {
            Track t(seconds);
            play(t);
            return t;
        });
    };
    auto a1 = alone([&](Track& t) { keys(t, piano); }), a2 = alone([&](Track& t) { guitar(t, picked, .70f); }),
         a3 = alone([&](Track& t) { bass(t, low); }), a4 = alone([&](Track& t) { drums(t, kit); }),
         a5 = alone([&](Track& t) { hum(t, tune, .55f); }), a6 = alone([&](Track& t) { hum(t, second, .4f); }),
         a7 = alone([&](Track& t) { // the choir sings each note of the chord as a line of its own
             for (size_t i = 0; i < 4; ++i)
                 hum(t, choir[i], .15f);
         });
    Track p = a1.get(), g = a2.get(), b = a3.get(), d = a4.get(), v = a5.get(), v2 = a6.get(), ch = a7.get();
    // Everything makes a little room for the kick
    std::vector<float> duck(p.l.size(), 1.f);
    for (const Beat& k : kit)
        if (k.what == Hit::Kick)
            for (size_t i = 0; i < size_t(.26f * kRate) && size_t(k.at * kRate) + i < duck.size(); ++i) {
                float& x = duck[size_t(k.at * kRate) + i];
                x = std::min(x, 1 - .32f * k.hard * std::min(1.f, float(i) / 200) * std::exp(-float(i) / kRate * 11));
            }
    for (size_t i = 0; i < duck.size(); ++i)
        p.l[i] *= duck[i], p.r[i] *= duck[i], b.l[i] *= duck[i], b.r[i] *= duck[i], ch.l[i] *= duck[i],
            ch.r[i] *= duck[i];
    Track send(seconds), all(seconds);
    // How much of each, and how much of that goes to the room
    const struct {
        const char* who;
        const Track& t;
        float much, wet;
    } desk[] = {{"piano", p, .150f, .30f}, {"guitar", g, .62f, .35f}, {"bass", b, .29f, 0},
                {"drums", d, .54f, .10f},  {"tune", v, .30f, .55f},   {"second", v2, .22f, .60f},
                {"choir", ch, .17f, .80f}};
    for (const auto& s : desk) {
        std::vector<double> parts; // of 50 ms; what counts is how loud it is when it speaks up
        for (size_t from = 0; from + 2400 < s.t.l.size(); from += 2400) {
            double e = 0;
            for (size_t i = from; i < from + 2400; ++i)
                e += double(s.t.l[i] * s.t.l[i] + s.t.r[i] * s.t.r[i]);
            parts.push_back(e / 2400);
        }
        std::sort(parts.rbegin(), parts.rend());
        printf("%-7s %6.1f dB when it speaks up\n", s.who,
               10 * std::log10(parts[parts.size() / 20] + 1e-12) + 20 * std::log10(double(s.much)));
        all.add(s.t, s.much), send.add(s.t, s.much * s.wet);
    }
    all.add(room(send, 1.9f, 5200), .8f);
    cassette(all, 1.5f);
    // Is it a song somebody can play? Loud enough, never over the top, and never silent before its end
    float peak = 0;
    double sum = 0;
    int holes = 0;
    std::vector<float> out(all.l.size() * 2);
    const size_t fade = size_t(2.5f * kRate);
    for (size_t i = 0; i < all.l.size(); ++i) {
        const float end = std::min(1.f, float(all.l.size() - i) / float(fade));
        out[i * 2] = all.l[i] * end, out[i * 2 + 1] = all.r[i] * end;
        peak = std::max({peak, std::fabs(out[i * 2]), std::fabs(out[i * 2 + 1])});
        sum += double(out[i * 2] * out[i * 2]);
    }
    for (size_t from = 0; from + 48000 < out.size() - 6 * 96000; from += 48000) {
        float most = 0;
        for (size_t i = from; i < from + 48000; ++i)
            most = std::max(most, std::fabs(out[i]));
        holes += most < .01f;
    }
    const double loud = 10 * std::log10(sum / double(all.l.size()));
    printf("%.0f s, %.1f dB, peak %.2f, %d holes\n", double(seconds), loud, double(peak), holes);
    SF_INFO is{};
    is.samplerate = int(kRate), is.channels = 2, is.format = SF_FORMAT_FLAC | SF_FORMAT_PCM_16;
    SNDFILE* f = sf_open(argv[1], SFM_WRITE, &is);
    if (!f)
        return printf("cannot write %s: %s\n", argv[1], sf_strerror(nullptr)), 1;
    const sf_count_t put = sf_writef_float(f, out.data(), sf_count_t(all.l.size()));
    sf_close(f);
    const bool good =
        std::isfinite(peak) && peak < .99f && loud > -24 && loud < -10 && !holes && size_t(put) == all.l.size();
    puts(good ? "ok" : "FAILED");
    return !good;
}
