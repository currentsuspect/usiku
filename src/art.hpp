#pragma once
#include <vector>
/// One 2048x2048 picture holding everything painted: the car's two sides, its top, and the shop signs.
///   rows    0- 511  left side,  nose at the left  (4.4 m by 1.1 m)
///   rows  512-1023  right side, nose at the right, so words read properly on both
///   rows 1024-1919  from above, nose at the left  (4.4 m by 1.925 m)
///   rows 1920-2047  signs, 8 across
/// Alpha: how glossy the paint is.
constexpr int kArt = 2048;
std::vector<unsigned char> paintArt(const char* fontFile);
