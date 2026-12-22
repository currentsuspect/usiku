#pragma once
#include <string>
#include <vector>
/// The Aestra mark as a square of coverage values, drawn from the outline in assets/aestra-mark.svg.
std::vector<unsigned char> paintMark(const std::string& svgFile, int size);
