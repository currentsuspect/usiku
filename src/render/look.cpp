#include "render/figure.hpp"

#include <array>
Look lookOf(int n) {
    const V3 dark{.088f, .046f, .029f}, mid{.155f, .084f, .051f}, light{.225f, .128f, .078f}, ink{.012f, .010f, .010f},
        grey{.32f, .31f, .30f};
    switch (n) {
    case 0: // the player: a varsity jacket in deep teal, cream sleeves, an orange beanie you can find in any crowd
        return {Look::Beanie,
                Look::Jacket,
                mid,
                {.018f, .115f, .125f},
                {.62f, .55f, .42f},
                {.030f, .030f, .042f},
                {.60f, .57f, .52f},
                {.68f, .20f, .035f},
                1.02f,
                1.03f};
    case 1: // Mama Wanjiru: not far off sixty, glasses, grey coming in and pinned up, a cardigan whatever the weather
        return {Look::Bun,
                Look::Cardigan,
                {.150f, .080f, .050f},
                {.52f, .27f, .10f},
                {.66f, .60f, .50f},
                {.085f, .095f, .20f},
                {.16f, .06f, .05f},
                {.050f, .043f, .041f},
                .94f,
                1.08f,
                true,
                true};
    case 2: // Otieno, white shirt, apron
        return {Look::Fade,
                Look::Vest,
                dark,
                {.30f, .16f, .07f},
                {.62f, .60f, .55f},
                {.05f, .05f, .06f},
                {.03f, .03f, .03f},
                ink,
                1.04f,
                .96f};
    case 3: // Dr. Achieng
        return {Look::Braids,
                Look::Coat,
                mid,
                {.62f, .63f, .62f},
                {.05f, .30f, .32f},
                {.06f, .10f, .16f},
                {.55f, .55f, .55f},
                ink,
                .99f,
                .95f,
                true};
    case 4: // Mzee Kamau
        return {Look::Grey,
                Look::Coat,
                dark,
                {.20f, .14f, .08f},
                {.42f, .10f, .07f},
                {.10f, .09f, .08f},
                {.04f, .03f, .02f},
                grey,
                .96f,
                .97f};
    case 5: // Halima
        return {Look::Wrap,
                Look::Dress,
                mid,
                {.22f, .06f, .17f},
                {.66f, .44f, .12f},
                {.22f, .06f, .17f},
                {.10f, .06f, .04f},
                {.30f, .09f, .24f},
                .98f,
                .95f,
                true};
    case 6: // Captain Baraka
        return {Look::Cap,
                Look::Jacket,
                dark,
                {.045f, .065f, .16f},
                {.045f, .065f, .16f},
                {.50f, .47f, .40f},
                {.05f, .04f, .03f},
                {.60f, .58f, .54f},
                1.0f,
                1.12f};
    case 7: // Nyambura
        return {Look::Braids,
                Look::Dress,
                dark,
                {.50f, .08f, .05f},
                {.10f, .30f, .42f},
                {.50f, .08f, .05f},
                {.10f, .06f, .04f},
                ink,
                1.0f,
                .94f};
    case 8: // Wanjiku: as loud as the matatu she learned in, and her uncle's money pouch across her chest
        return {Look::Crest,
                Look::Jacket,
                {.200f, .098f, .056f},
                {.60f, .050f, .20f},
                {.115f, .040f, .22f},
                {.035f, .035f, .055f},
                {.66f, .62f, .52f},
                {.022f, .014f, .012f},
                1.01f,
                .90f,
                true,
                false,
                true,
                true};
    default:
        break;
    }
    // Everyone else is put together from a number, and is the same person every night
    auto pick = [&](int k, int of) {
        unsigned h = unsigned(n) * 2654435761u + unsigned(k) * 40503u;
        h ^= h >> 15;
        h *= 2246822519u;
        return int((h >> 9) % unsigned(of));
    };
    const V3 cloth[] = {{.42f, .07f, .045f}, {.05f, .20f, .23f}, {.50f, .32f, .06f},
                        {.16f, .07f, .21f},  {.44f, .40f, .33f}, {.07f, .15f, .07f},
                        {.48f, .17f, .04f},  {.05f, .07f, .16f}, {.10f, .10f, .11f}},
             below[] = {{.035f, .045f, .085f}, {.055f, .050f, .045f}, {.13f, .095f, .055f}, {.03f, .03f, .035f}},
             skins[] = {dark, mid, light, dark};
    Look l;
    l.hair = std::array{
        Look::Fade, Look::Cap, Look::Beanie, Look::Braids, Look::Afro, Look::Fade, Look::Bald}[size_t(pick(1, 7))];
    l.top = std::array{Look::Shirt, Look::Jacket, Look::Hood, Look::Hood, Look::Vest, Look::Shirt}[size_t(pick(2, 6))];
    l.skin = skins[size_t(pick(3, 4))];
    l.main = cloth[size_t(pick(4, 9))];
    l.trim = cloth[size_t(pick(5, 9))];
    l.legs = below[size_t(pick(6, 4))];
    l.shoes = pick(7, 2) ? V3{.5f, .48f, .45f} : V3{.05f, .04f, .04f};
    l.hairs = l.hair == Look::Cap || l.hair == Look::Beanie ? cloth[size_t(pick(8, 9))] : ink;
    l.tall = .95f + .10f * float(pick(9, 10)) / 9;
    l.wide = .92f + .22f * float(pick(10, 10)) / 9;
    return l;
}
Look passer(float seed) {
    const int n = 100 + int(seed * 977);
    Look l = lookOf(n);
    if (n % 3 == 0) {
        l.top = Look::Dress;
        l.woman = true;
        l.legs = l.main;
        l.hair = n % 2 ? Look::Wrap : Look::Braids;
        l.hairs = n % 2 ? l.trim : V3{.012f, .010f, .010f};
    }
    return l;
}
