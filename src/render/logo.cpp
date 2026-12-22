#include "render/logo.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iterator>
std::vector<unsigned char> paintMark(const std::string& svgFile, int size) {
    std::vector<unsigned char> out(size_t(size * size), 0);
    std::ifstream f(svgFile);
    const std::string all((std::istreambuf_iterator<char>(f)), {});
    size_t at = all.find(" d=\"");
    if (at == std::string::npos)
        return out;
    struct P {
        float x, y;
    };
    std::vector<std::pair<P, P>> edges;
    const char* c = all.c_str() + at + 4;
    char mode = 0;
    P now{0, 0}, first{0, 0};
    const float scale = float(size) / 1000, shift = float(size) * .034f; // the mark is 932 wide and 1000 high
    auto number = [&] {
        while (*c == ' ' || *c == ',')
            ++c;
        char* end = nullptr;
        const float v = strtof(c, &end);
        c = end == c ? c + 1 : end;
        return v;
    };
    auto point = [&] {
        const float x = number(), y = number();
        return P{x * scale + shift, y * scale};
    };
    auto line = [&](P to) {
        edges.push_back({now, to});
        now = to;
    };
    while (*c && *c != '"') {
        if ((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z'))
            mode = *c++;
        else if (*c == ' ' || *c == ',' || *c == '\n') {
            ++c;
            continue;
        }
        if (mode == 'M') {
            now = first = point();
            mode = 'L';
        } else if (mode == 'L')
            line(point());
        else if (mode == 'C') {
            const P a = now, b = point(), d = point(), e = point();
            for (int k = 1; k <= 12; ++k) {
                const float t = float(k) / 12, u = 1 - t;
                line({u * u * u * a.x + 3 * u * u * t * b.x + 3 * u * t * t * d.x + t * t * t * e.x,
                      u * u * u * a.y + 3 * u * u * t * b.y + 3 * u * t * t * d.y + t * t * t * e.y});
            }
        } else if (mode == 'Z' || mode == 'z') {
            line(first);
            mode = 0;
        } else
            break;
    }
    constexpr int kRows = 8; // sample rows per pixel; across, coverage is exact
    std::vector<std::pair<float, int>> hits;
    std::vector<float> cover(static_cast<size_t>(size));
    for (int y = 0; y < size; ++y) {
        std::fill(cover.begin(), cover.end(), 0.f);
        for (int s = 0; s < kRows; ++s) {
            const float yy = float(y) + (float(s) + .5f) / kRows;
            hits.clear();
            for (auto& [a, b] : edges)
                if ((a.y <= yy) != (b.y <= yy))
                    hits.push_back({a.x + (b.x - a.x) * (yy - a.y) / (b.y - a.y), a.y < b.y ? 1 : -1});
            std::sort(hits.begin(), hits.end());
            int inside = 0;
            for (size_t k = 0; k + 1 < hits.size(); ++k) {
                inside += hits[k].second;
                if (!inside)
                    continue;
                const float l = std::clamp(hits[k].first, 0.f, float(size)),
                            r = std::clamp(hits[k + 1].first, 0.f, float(size));
                for (int x = int(l); x < size && float(x) < r; ++x)
                    cover[size_t(x)] += std::max(0.f, std::min(r, float(x) + 1) - std::max(l, float(x))) / kRows;
            }
        }
        for (int x = 0; x < size; ++x)
            out[size_t(y * size + x)] = (unsigned char)(std::min(1.f, cover[size_t(x)]) * 255 + .5f);
    }
    return out;
}
