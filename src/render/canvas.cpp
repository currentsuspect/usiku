#include "render/canvas.hpp"
namespace {
const char* kShowV = "#version 330 core\nout vec2 u; uniform vec2 uPart; void main(){ vec2 q = vec2((gl_VertexID << 1) "
                     "& 2, gl_VertexID & 2); u = q * uPart; gl_Position = vec4(q * 2.0 - 1.0, 0.0, 1.0); }";
// Without extra samples, edges are smoothed here: find which way an edge runs and blend along it, never across. Then a
// little of the difference to the neighbours is put back, because scaling up softens everything.
const char* kShowF = R"(#version 330 core
in vec2 u; out vec4 o; uniform sampler2D uPic, uFar, uPaper; uniform vec2 uStep, uPart; uniform float uSharp, uSmooth, uRush;
vec3 at(vec2 d) { return texture(uPic, clamp(u + d * uStep, uStep * 0.5, uPart - uStep * 0.5)).rgb; }
float luma(vec3 c) { return dot(c, vec3(0.30, 0.59, 0.11)); }
// How near each point is runs straight across anything flat, so only edges and corners bend it: that is where the pen goes.
float near(vec2 d) { return 1.0 - texture(uFar, clamp(u + d * uStep, uStep * 0.5, uPart - uStep * 0.5)).r; }
float pen() { float c = near(vec2(0.0)); if (c <= 0.0) return 0.0; float w = clamp(c * 60.0, 0.75, 1.6);
    // Two slanting pairs: a straight edge bends both, the corner of a step only one, and so the steps are smoothed out.
    vec4 e = c - vec4(near(vec2(w, w) * 0.7), near(vec2(-w, -w) * 0.7), near(vec2(-w, w) * 0.7), near(vec2(w, -w) * 0.7)); vec2 x = vec2(e.x + e.y, e.z + e.w) / c;
    float thin = max(min(e.x, e.y), min(e.z, e.w)) / c; // a blade of grass is all edge: the pen goes easy on it
    vec2 on = smoothstep(0.035, 0.16, x) + 0.30 * smoothstep(0.05, 0.5, -x); // drawn on the thing itself, only touching what is behind
    return dot(on, vec2(0.5)) * mix(0.30, 1.0, smoothstep(0.0006, 0.006, c)) * smoothstep(0.00012, 0.0005, c) * (1.0 - 0.75 * smoothstep(0.03, 0.15, thin)); }
vec4 inked(vec3 c, float much) { float g = dot(texture(uPaper, gl_FragCoord.xy / 256.0).rg, vec2(0.25, 0.75)) - 0.5;
    // Never black: a line is a deep, stronger shade of whatever it goes round.
    vec3 deep = max(mix(vec3(luma(c)), c, 1.55), 0.0) * vec3(0.36, 0.27, 0.36) + vec3(0.030, 0.012, 0.045); c = mix(c, min(deep, c), pen() * much); return vec4(c * (1.0 + g * 0.11) + g * 0.010, 1.0); }
void main() { vec3 c = at(vec2(0.0));
    if (uRush > 0.01) { // what is far off to the side goes by too fast to be sharp; the car and the way ahead are not
        vec2 q = u / uPart - vec2(0.5, 0.56); float k = uRush * smoothstep(0.24, 0.62, length(q * vec2(1.0, 0.72))) * (1.0 - 0.85 * smoothstep(0.02, 0.26, q.y));
        if (k > 0.02) { vec2 way = q * uPart * k * 0.105; float j = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))); vec3 s = vec3(0.0);
            for (int i = 0; i < 6; ++i) s += texture(uPic, clamp(u - way * ((float(i) + j) / 6.0), uStep * 0.5, uPart - uStep * 0.5)).rgb;
            o = inked(s / 6.0, 1.0 - smoothstep(0.02, 0.4, k)); return; } }
    vec3 a = at(vec2(-0.5, -0.5)), b = at(vec2(0.5, -0.5)), d = at(vec2(-0.5, 0.5)), e = at(vec2(0.5, 0.5)); float la = luma(a), lb = luma(b), ld = luma(d), le = luma(e), lc = luma(c);
    float lo = min(lc, min(min(la, lb), min(ld, le))), hi = max(lc, max(max(la, lb), max(ld, le)));
    if (uSmooth > 0.5 && hi - lo > max(0.035, hi * 0.10)) { vec2 way = vec2(-((la + lb) - (ld + le)), (la + ld) - (lb + le)); float k = 1.0 / (min(abs(way.x), abs(way.y)) + max((la + lb + ld + le) * 0.03, 0.004)); way = clamp(way * k, -5.0, 5.0);
        vec3 close = 0.5 * (at(way * (1.0 / 3.0 - 0.5)) + at(way * (2.0 / 3.0 - 0.5))), wide = close * 0.5 + 0.25 * (at(way * -0.5) + at(way * 0.5)); float lw = luma(wide); o = inked(lw < lo || lw > hi ? close : wide, 1.0); return; }
    vec3 soft = (a + b + d + e) * 0.25; o = inked(clamp(c + (c - soft) * uSharp, min(c, min(min(a, b), min(d, e))), max(c, max(max(a, b), max(d, e)))), 1.0); })";
} // namespace
Canvas::Canvas(int s) : samples(s), show{program(kShowV, kShowF)} {
    glGenVertexArrays(1, &nothing);
    glGenQueries(kAhead, timer);
}
void Canvas::make(int width, int height) {
    if (one) {
        glDeleteFramebuffers(1, &one);
        glDeleteFramebuffers(1, &many);
        glDeleteRenderbuffers(1, &manyColour);
        glDeleteRenderbuffers(1, &manyDepth);
        glDeleteTextures(1, &picture);
        glDeleteTextures(1, &far);
    }
    fullW = width;
    fullH = height;
    glGenRenderbuffers(1, &manyColour);
    glBindRenderbuffer(GL_RENDERBUFFER, manyColour);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, width, height);
    glGenRenderbuffers(1, &manyDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, manyDepth);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT24, width, height);
    glGenFramebuffers(1, &many);
    glBindFramebuffer(GL_FRAMEBUFFER, many);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, manyColour);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, manyDepth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        fprintf(stderr, "graphics: this card refused the drawing sheet\n");
    glActiveTexture(GL_TEXTURE3);
    glGenTextures(1, &picture);
    glBindTexture(GL_TEXTURE_2D, picture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE4);
    glGenTextures(1, &far);
    glBindTexture(GL_TEXTURE_2D, far);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT,
                 nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE0);
    glGenFramebuffers(1, &one);
    glBindFramebuffer(GL_FRAMEBUFFER, one);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, picture, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, far, 0);
}
void Canvas::open(int width, int height) {
    const Uint64 now = SDL_GetTicksNS();
    const float between = last ? float(double(now - last) * 1e-6) : 0;
    last = now;
    if (width != fullW || height != fullH)
        make(width, height);
    const GLuint q = timer[frame % kAhead];
    if (frame >= kAhead) {
        GLuint there = 0;
        glGetQueryObjectuiv(q, GL_QUERY_RESULT_AVAILABLE, &there);
        GLuint64 ns = 0;
        if (there) {
            glGetQueryObjectui64v(q, GL_QUERY_RESULT, &ns);
            gpuMs += (float(double(ns) * 1e-6) - gpuMs) * (gpuMs > 0 ? .1f : 1.f);
            if (!fixed && frame > 40) { // the first pictures also pay for loading
                rule.scale = scale;
                rule.judge(float(double(ns) * 1e-6), between);
                scale = rule.scale;
            }
        }
    }
    glBeginQuery(GL_TIME_ELAPSED, q);
    ++frame;
    w = std::max(16, int(float(width) * scale) & ~1);
    h = std::max(16, int(float(height) * scale) & ~1);
    glBindFramebuffer(GL_FRAMEBUFFER, samples > 1 ? many : one); // with one sample the sheet itself is drawn on
    glViewport(0, 0, w, h);
}
void Canvas::close() {
    if (samples > 1) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, many);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, one);
        glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, fullW, fullH);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glUseProgram(show.id);
    glUniform1i(show["uPic"], 3);
    glUniform1i(show["uFar"], 4);
    glUniform1i(show["uPaper"], 0);
    glUniform2f(show["uStep"], 1 / float(fullW), 1 / float(fullH));
    glUniform2f(show["uPart"], float(w) / float(fullW), float(h) / float(fullH));
    glUniform1f(show["uSharp"], w == fullW ? 0.f : .7f);
    glUniform1f(show["uSmooth"], samples < 2);
    glUniform1f(show["uRush"], rush);
    glBindVertexArray(nothing);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEndQuery(GL_TIME_ELAPSED);
}
