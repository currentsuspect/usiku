#pragma once
#include "render/gpu.hpp"
/// The sheet the 3D picture is drawn on before it goes to the screen. It can be smaller than the screen, and it decides
/// for itself how small: it times the graphics card and keeps every frame inside the budget. Words and the map are
/// drawn on the screen afterwards, so they are always sharp.
class Canvas {
public:
    Canvas(int samples, float budgetMs);
    void open(int width, int height); // start drawing; sets the viewport
    void close();                     // smooth it, and put it on the screen
    int width() const { return w; }
    int height() const { return h; }
    float scale = 1, gpuMs = 0;
    bool fixed = false; // keep the scale as it is, for pictures

private:
    int samples, fullW = 0, fullH = 0, w = 0, h = 0;
    float budget;
    GLuint many = 0, manyColour = 0, manyDepth = 0, one = 0, picture = 0, nothing = 0;
    static constexpr int kAhead = 4; // answers from the card come a few frames late
    GLuint timer[kAhead] = {};
    int frame = 0, calm = 0;
    Prog show;
    void make(int width, int height);
    void judge(float ms);
};
