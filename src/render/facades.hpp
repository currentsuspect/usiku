#pragma once
#include <vector>
/// Painted surfaces for buildings, as layers of one texture array. The first group repeats across walls: a layer is 4
/// bays by 4 floors, alpha marks window glass. The second group is lit signs and posters, alpha says how brightly each
/// part shines.
namespace face {
enum Layer {
    Concrete,
    Balconies,
    Curtain,
    Ribbon,
    Coral,
    Shutters,
    ShopsRolled,
    ShopsOpen,
    Deco,
    Kanga,
    Iron,
    Louvres,
    Roof,
    Pavers,
    Thatch,
    Rubble, // walls end here
    NeonTall,
    NeonWide,
    Murals,
    Posters,
    Plaster, // a wall again: plain above, painted and written on at the height of a person
    Sprayed, // the same, after somebody has been by with a can
    Hers,    // what is painted on Mama Wanjiru's garage
    Count
};
constexpr int kSize = 512, kWalls = NeonTall;
} // namespace face
std::vector<unsigned char> paintFacades(const char* fontFile);
