#include "audio/cabin.hpp"

#include <algorithm>
#include <numeric>
#include <utility>

int Deck::put(const float* s, int frames, bool all) {
    const unsigned w = in.load(std::memory_order_relaxed), r = out.load(std::memory_order_acquire);
    const int n = std::clamp(int((all ? kFrames : kFrames - kSpare) - (w - r)), 0, frames);
    for (int i = 0; i < n; ++i) {
        const size_t at = size_t((w + unsigned(i)) % kFrames) * 2;
        b[at] = s[i * 2], b[at + 1] = s[i * 2 + 1];
    }
    in.store(w + unsigned(n), std::memory_order_release);
    return n;
}
int Deck::take(float* s, int frames) {
    unsigned r = out.load(std::memory_order_relaxed);
    const unsigned f = from.load(std::memory_order_acquire);
    if (jumped = int(f - r) > 0; jumped)
        r = f;
    const int n = std::min(frames, int(in.load(std::memory_order_acquire) - r));
    for (int i = 0; i < n; ++i) {
        const size_t at = size_t((r + unsigned(i)) % kFrames) * 2;
        s[i * 2] = b[at], s[i * 2 + 1] = b[at + 1];
    }
    out.store(r + unsigned(n), std::memory_order_release);
    return n;
}
Cabin::Cabin(float rate) : R(rate) {
    for (auto* s : {&vol, &in, &side, &away})
        s->time(.07f, R);
    wear.time(.5f, R);
    hunt.time(.05f, R);
    hold.time(.012f, R);
    in.y = 1;
    thud.set(95, .9f, R);
    band.set(1900, .5f, R);
    for (auto& t : tin)
        t.set(170, .7f, R);
}
void Cabin::render(float* out, int frames) {
    const float tVol = volume, tIn = inside, tFar = far, tPan = pan, tWorn = worn, tHunt = hunting;
    const bool on = play;
    float block[512];
    while (frames > 0) {
        const int n_ = std::min(frames, 256);
        // Let go of the music only once it is quiet, so that holding it never clicks
        const int have = on || hold.y > .002f ? deck.take(block, n_) : 0;
        if (have > 0 && deck.jumped) // two songs meet in the middle of a wave: no click
            for (size_t c = 0; c < 2; ++c)
                step[c] = was[c] - block[c];
        for (int i = 0; i < have; ++i)
            for (size_t c = 0; c < 2; ++c) {
                was[c] = block[size_t(i) * 2 + c] += step[c];
                step[c] *= .99f;
            }
        // How much of the top gets out: nothing much through a shut door, less from far off
        const float open = in.y, cut = 260 * std::pow(60.f, open) / (1 + away.y * .03f * (1 - open));
        for (auto& d : door)
            d.set(std::min(cut, 19000.f), .7f, R);
        for (int i = 0; i < n_; ++i) {
            const float go = hold(on && have > 0 ? 1.f : 0.f), v = vol(tVol), o = in(tIn), a = away(tFar),
                        p = side(tPan), w = wear(tWorn), h = hunt(tHunt);
            float l = i < have ? block[i * 2] : 0, r = i < have ? block[i * 2 + 1] : 0;
            l *= go * (1 - .92f * h), r *= go * (1 - .92f * h);
            meter += (std::fabs(l + r) * .5f - meter) * (std::fabs(l + r) * .5f > meter ? .01f : .00025f);
            if (w > .01f) { // a cone that has been through a few crashes: thin, and it buzzes when pushed
                const float tl = tin[0].hp(l), tr = tin[1].hp(r);
                l += w * (std::tanh(tl * 3.2f) * .45f - l) * .75f;
                r += w * (std::tanh(tr * 3.2f) * .45f * (1 - .6f * w) - r) * .75f;
            }
            if (h > .002f) { // between stations: hiss, spits, and somebody far away whistling past
                wait -= 1 / R;
                if (wait < 0)
                    wait = .04f + .16f * n.unit(), to = 500 + 2600 * n.unit();
                drift += (to - drift) * 4 / R;
                const float spit = crackle.unit() > .9994f ? 1.f : 0.f;
                const float s = band.bp(n() * .55f + spit * 5) * .14f + tune(drift, R) * .010f;
                l += s * h, r += s * h;
            }
            if (o < .995f) { // outside: one thing in one place, and mostly the drum of the panels
                const float dl = door[0].lp(l), dr = door[1].lp(r), m = (dl + dr) * .5f, drum = thud.bp(m),
                            near = 1 / (1 + a * a / 40), shut = (m * .5f + drum * .3f) * near;
                l = shut * (1 - .7f * p) + o * o * (dl - shut * (1 - .7f * p));
                r = shut * (1 + .7f * p) + o * o * (dr - shut * (1 + .7f * p));
            }
            out[i * 2] += l * v, out[i * 2 + 1] += r * v;
        }
        out += n_ * 2;
        frames -= n_;
    }
    level.store(meter, std::memory_order_relaxed);
}
void Limiter::render(float* x, int frames) {
    if (std::exchange(fresh, false))
        want.fill(1), mean.fill(1);
    for (int i = 0; i < frames; ++i, x += 2) {
        const size_t n = size_t(at);
        const float peak = std::max(std::fabs(x[0]), std::fabs(x[1]));
        want[n] = peak > kTop ? kTop / peak : 1;
        // The least that anything on its way needs, let go of slowly; then the mean of that over the same stretch,
        // which arrives exactly when the loud moment does
        const float least = *std::min_element(want.begin(), want.end());
        held = std::min(least, held + (1 - held) * .00012f);
        sum += held - mean[n];
        mean[n] = held;
        if (at = (at + 1) % kAhead; !at) // so that nothing adds up over an evening
            sum = std::accumulate(mean.begin(), mean.end(), 0.f);
        const float g = std::min(1.f, sum / kAhead);
        for (size_t c = 0; c < 2; ++c)
            x[c] = std::clamp(std::exchange(late[n * 2 + c], x[c]) * g, -1.f, 1.f);
    }
}
