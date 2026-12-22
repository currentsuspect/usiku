#include "render/gpu.hpp"
std::vector<Packed> pack(const std::vector<Vtx>& in) {
    std::vector<Packed> out;
    out.reserve(in.size());
    for (const Vtx& a : in) {
        Packed q;
        q.p = a.p;
        auto ten = [](float x) { return uint32_t(int(std::lround(std::clamp(x, -1.f, 1.f) * 511))) & 1023u; };
        q.n = ten(a.n.x) | ten(a.n.y) << 10 | ten(a.n.z) << 20;
        for (int k = 0; k < 3; ++k)
            q.c[k] = uint8_t(std::sqrt(std::clamp(a.c[k] / 4, 0.f, 1.f)) * 255 + .5f);
        q.c[3] = uint8_t(std::clamp(a.c[3], 0.f, 1.f) * 255 + .5f);
        q.u = a.u;
        q.v = a.v;
        out.push_back(q);
    }
    return out;
}
Mesh uploadPacked(const std::vector<Packed>& v, const std::vector<unsigned>& i) {
    Mesh m;
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1, &m.vb);
    glGenBuffers(1, &m.ib);
    glBindBuffer(GL_ARRAY_BUFFER, m.vb);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size() * sizeof(Packed)), v.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ib);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(i.size() * 4), i.data(), GL_STATIC_DRAW);
    auto at = [](size_t o) { return reinterpret_cast<void*>(o); };
    for (GLuint k = 0; k < 4; ++k)
        glEnableVertexAttribArray(k);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Packed), at(offsetof(Packed, p)));
    glVertexAttribPointer(1, 4, GL_INT_2_10_10_10_REV, GL_TRUE, sizeof(Packed), at(offsetof(Packed, n)));
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Packed), at(offsetof(Packed, c)));
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Packed), at(offsetof(Packed, u)));
    m.n = GLsizei(i.size());
    return m;
}
void release(Mesh& m) {
    if (!m.vao)
        return;
    glDeleteVertexArrays(1, &m.vao);
    glDeleteBuffers(1, &m.vb);
    glDeleteBuffers(1, &m.ib);
    m = {};
}
