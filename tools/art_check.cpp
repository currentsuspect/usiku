// Writes everything the game paints to pictures: the car's art, and the building fronts laid out in rows of five.
#include "render/art.hpp"
#include "render/facades.hpp"

#include <chrono>
#include <cstdio>
#include <string>
static void save(const std::string& name, int w, int h, const std::vector<unsigned char>& px) {
    FILE* f = fopen(name.c_str(), "wb");
    if (!f)
        return;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (size_t i = 0; i < size_t(w) * size_t(h); ++i)
        fwrite(&px[i * 4], 1, 3, f);
    fclose(f);
}
int main(int argc, char** argv) {
    const std::string to = argc > 1 ? argv[1] : ".", font = std::string(USIKU_ROOT) + "/assets/Archivo-Bold.ttf";
    using C = std::chrono::steady_clock;
    const auto a = C::now();
    save(to + "/art.ppm", kArt, kArt, paintArt(font.c_str()));
    const auto b = C::now();
    const auto px = paintFacades(font.c_str());
    const auto c = C::now();
    constexpr int S = face::kSize, across = 5, down = (face::Count + across - 1) / across;
    std::vector<unsigned char> sheet(size_t(S) * across * S * down * 4);
    for (int l = 0; l < face::Count; ++l)
        for (int y = 0; y < S; ++y)
            std::copy_n(&px[(size_t(l * S + y) * S) * 4], S * 4,
                        &sheet[(size_t((l / across) * S + y) * S * across + size_t(l % across) * S) * 4]);
    save(to + "/facades.ppm", S * across, S * down, sheet);
    printf("car art %.0f ms, building fronts %.0f ms\n", std::chrono::duration<double, std::milli>(b - a).count(),
           std::chrono::duration<double, std::milli>(c - b).count());
}
