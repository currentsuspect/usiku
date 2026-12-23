#pragma once
#include "render/gpu.hpp"

#include <array>
#include <cstdio>
#include <string>
#include <vector>
/// How long the graphics card spends on each part of the picture. Only runs when asked to: PARTS=1 with --bench.
class Stopwatch {
public:
    explicit Stopwatch(bool wanted) : on(wanted) {}
    ~Stopwatch() {
        for (size_t i = 0; i + 1 < names.size() && frames; ++i)
            printf("  %-10s %5.2f ms\n", names[i].c_str(), sums[i] / frames);
    }
    void mark(const char* what) { // from here until the next mark is `what`
        if (!on)
            return;
        auto& now = asked[size_t(turn)];
        if (at >= now.size())
            now.push_back(0), glGenQueries(1, &now.back());
        if (at >= names.size())
            names.push_back(what), sums.push_back(0);
        glQueryCounter(now[at++], GL_TIMESTAMP);
    }
    void next() {
        if (!on)
            return;
        turn = (turn + 1) % int(asked.size());
        at = 0;
        const auto& old = asked[size_t(turn)]; // asked for six pictures ago, so nothing waits for it
        GLuint64 before = 0;
        for (size_t i = 0; i < old.size(); ++i) {
            GLuint64 t = 0;
            glGetQueryObjectui64v(old[i], GL_QUERY_RESULT, &t);
            if (i && seen > 60 && t > before && t - before < 1000000000) // the card's clock wraps round now and then
                sums[i - 1] += double(t - before) * 1e-6;
            before = t;
        }
        if (!old.empty() && seen++ > 60)
            ++frames;
    }

private:
    bool on;
    std::array<std::vector<GLuint>, 6> asked;
    std::vector<std::string> names;
    std::vector<double> sums;
    size_t at = 0;
    int turn = 0, seen = 0, frames = 0;
};
