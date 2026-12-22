// Writes the painted picture to a file, to look at it flat.
#include "render/art.hpp"

#include <cstdio>
int main(int c, char** v) {
    auto p = paintArt(USIKU_ROOT "/assets/Archivo-Bold.ttf");
    FILE* f = fopen(c > 1 ? v[1] : "art.ppm", "wb");
    fprintf(f, "P6 %d %d 255\n", kArt, kArt);
    for (size_t i = 0; i < p.size(); i += 4)
        fwrite(&p[i], 1, 3, f);
    fclose(f);
}
