#pragma once
#include "render/shapes.hpp"
#include "sim/car.hpp"
/// The player's car, built from curves. Its own space: x right, z backwards, middle at the centre of mass.
Shape carBody();
Shape nyukiBody(); // nyuki.cpp, with its wheel
Shape nyukiWheel(const CarSpec& s);
Shape chirikuBody(); // chiriku.cpp, with its wheel
Shape chirikuWheel(const CarSpec& s);
Shape carWheel(const CarSpec& s, bool fast); // fast: the spokes as an eye sees them at speed
