#pragma once
#include "render/gl.hpp"
#include "render/shapes.hpp"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
/// Thin helpers over OpenGL: programs, meshes, and buffers refilled every frame.
inline GLuint program(const std::string& vs, const std::string& fs) {
    const GLuint p = glCreateProgram();
    for (int k = 0; k < 2; ++k) {
        const GLuint s = glCreateShader(k ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        const char* t = (k ? fs : vs).c_str();
        glShaderSource(s, 1, &t, nullptr);
        glCompileShader(s);
        GLint ok;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char b[3000];
            glGetShaderInfoLog(s, 3000, nullptr, b);
            fprintf(stderr, "shader:\n%s\n", b);
            std::exit(2);
        }
        glAttachShader(p, s);
    }
    glLinkProgram(p);
    GLint ok;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char b[3000];
        glGetProgramInfoLog(p, 3000, nullptr, b);
        fprintf(stderr, "link:\n%s\n", b);
        std::exit(2);
    }
    return p;
}
struct Prog {
    GLuint id = 0;
    std::map<std::string, GLint> at;
    GLint operator[](const char* n) {
        auto it = at.find(n);
        if (it == at.end())
            it = at.emplace(n, glGetUniformLocation(id, n)).first;
        return it->second;
    }
};
struct Mesh {
    GLuint vao = 0, vb = 0, ib = 0;
    GLsizei n = 0;
};
inline Mesh upload(const Shape& s) {
    Mesh m;
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1, &m.vb);
    glGenBuffers(1, &m.ib);
    glBindBuffer(GL_ARRAY_BUFFER, m.vb);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(s.v.size() * sizeof(Vtx)), s.v.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ib);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(s.i.size() * 4), s.i.data(), GL_STATIC_DRAW);
    const int size[] = {3, 3, 4, 2};
    size_t off = 0;
    for (GLuint k = 0; k < 4; ++k) {
        glEnableVertexAttribArray(k);
        glVertexAttribPointer(k, size[k], GL_FLOAT, GL_FALSE, sizeof(Vtx), reinterpret_cast<void*>(off));
        off += size_t(size[k]) * 4;
    }
    m.n = GLsizei(s.i.size());
    return m;
}
/// World geometry in 28 bytes a corner instead of 48. Colours are stored as square roots so dark ones stay smooth;
/// the world shader undoes it.
struct Packed {
    V3 p;
    uint32_t n;
    uint8_t c[4];
    float u, v;
};
std::vector<Packed> pack(const std::vector<Vtx>& v);
Mesh uploadPacked(const std::vector<Packed>& v, const std::vector<unsigned>& i);
void release(Mesh& m);
struct FxV {
    V3 p;
    float c[4];
    float u, v;
};
struct HudV {
    float x, y, u, v, c[4];
    float q[4] = {0, 0, 0, 0}; // how far along and down the stroke this is, and how long and tall it is; design units
    float m[2] = {0, 0};       // what it is made of (see Hud::Stuff), and which one of many
};
template <class V> struct Stream {
    GLuint vao = 0, vb = 0;
    std::vector<V> v;
    size_t cap = 0;
    void make(size_t n, std::initializer_list<int> sizes) {
        cap = n;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vb);
        glBindBuffer(GL_ARRAY_BUFFER, vb);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(n * sizeof(V)), nullptr, GL_STREAM_DRAW);
        size_t off = 0;
        GLuint k = 0;
        for (int s : sizes) {
            glEnableVertexAttribArray(k);
            glVertexAttribPointer(k++, s, GL_FLOAT, GL_FALSE, sizeof(V), reinterpret_cast<void*>(off));
            off += size_t(s) * 4;
        }
    }
    void draw() {
        if (v.empty())
            return;
        const size_t n = std::min(cap, v.size());
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vb);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(cap * sizeof(V)), nullptr, GL_STREAM_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0, GLsizeiptr(n * sizeof(V)), v.data());
        glDrawArrays(GL_TRIANGLES, 0, GLsizei(n));
    }
};
