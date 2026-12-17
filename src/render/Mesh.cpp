#include "render/Mesh.h"

#include <cmath>
#include <cstddef>
#include <utility>

namespace {
constexpr float kPi = 3.14159265358979f;
}

unsigned MeshData::push(const glm::mat4& m, const glm::mat3& nm, const glm::vec3& p, const glm::vec3& n, const glm::vec2& uv)
{
    Vertex v;
    v.pos = glm::vec3(m * glm::vec4(p, 1.0f));
    v.normal = glm::normalize(nm * n);
    v.uv = uv;
    vertices.push_back(v);
    return static_cast<unsigned>(vertices.size() - 1);
}

void MeshData::addCube(const glm::mat4& m)
{
    const glm::mat3 nm = glm::mat3(glm::transpose(glm::inverse(m)));
    static const glm::vec3 normals[6] = {
        {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};

    for (const glm::vec3& n : normals) {
        // (t, b, n) is right-handed, so the quad below is counter-clockwise seen from outside.
        glm::vec3 t = (std::abs(n.y) < 0.9f) ? glm::cross(glm::vec3(0, 1, 0), n) : glm::cross(glm::vec3(0, 0, 1), n);
        t = glm::normalize(t);
        const glm::vec3 b = glm::cross(n, t);

        const glm::vec3 c = n * 0.5f;
        unsigned i0 = push(m, nm, c - t * 0.5f - b * 0.5f, n, {0, 0});
        unsigned i1 = push(m, nm, c + t * 0.5f - b * 0.5f, n, {1, 0});
        unsigned i2 = push(m, nm, c + t * 0.5f + b * 0.5f, n, {1, 1});
        unsigned i3 = push(m, nm, c - t * 0.5f + b * 0.5f, n, {0, 1});
        indices.insert(indices.end(), {i0, i1, i2, i0, i2, i3});
    }
}

void MeshData::addCylinder(const glm::mat4& m, int segments, float topScale, bool caps)
{
    const glm::mat3 nm = glm::mat3(glm::transpose(glm::inverse(m)));
    const float rTop = 0.5f * topScale;
    const float slope = 0.5f * (1.0f - topScale);     // radial shrink over the unit height

    // side wall
    const unsigned base = static_cast<unsigned>(vertices.size());
    for (int i = 0; i <= segments; ++i) {
        const float u = static_cast<float>(i) / segments;
        const float a = 2.0f * kPi * u;
        const float cx = std::cos(a), sz = std::sin(a);
        const glm::vec3 n(cx, slope, sz);
        push(m, nm, {0.5f * cx, -0.5f, 0.5f * sz}, n, {u, 0.0f});
        push(m, nm, {rTop * cx, 0.5f, rTop * sz}, n, {u, 1.0f});
    }
    for (int i = 0; i < segments; ++i) {
        const unsigned b0 = base + 2u * i, t0 = b0 + 1, b1 = b0 + 2, t1 = b0 + 3;
        indices.insert(indices.end(), {b0, t1, b1, b0, t0, t1});
    }

    if (!caps) return;

    // top cap
    {
        const unsigned c = push(m, nm, {0, 0.5f, 0}, {0, 1, 0}, {0.5f, 0.5f});
        const unsigned ring = static_cast<unsigned>(vertices.size());
        for (int i = 0; i <= segments; ++i) {
            const float a = 2.0f * kPi * static_cast<float>(i) / segments;
            push(m, nm, {rTop * std::cos(a), 0.5f, rTop * std::sin(a)}, {0, 1, 0},
                 {0.5f + 0.5f * std::cos(a), 0.5f + 0.5f * std::sin(a)});
        }
        for (int i = 0; i < segments; ++i)
            indices.insert(indices.end(), {c, ring + i + 1, ring + i});
    }
    // bottom cap
    {
        const unsigned c = push(m, nm, {0, -0.5f, 0}, {0, -1, 0}, {0.5f, 0.5f});
        const unsigned ring = static_cast<unsigned>(vertices.size());
        for (int i = 0; i <= segments; ++i) {
            const float a = 2.0f * kPi * static_cast<float>(i) / segments;
            push(m, nm, {0.5f * std::cos(a), -0.5f, 0.5f * std::sin(a)}, {0, -1, 0},
                 {0.5f + 0.5f * std::cos(a), 0.5f + 0.5f * std::sin(a)});
        }
        for (int i = 0; i < segments; ++i)
            indices.insert(indices.end(), {c, ring + i, ring + i + 1});
    }
}

void MeshData::addSphere(const glm::mat4& m, int stacks, int slices)
{
    const glm::mat3 nm = glm::mat3(glm::transpose(glm::inverse(m)));
    const unsigned base = static_cast<unsigned>(vertices.size());

    for (int s = 0; s <= stacks; ++s) {
        const float v = static_cast<float>(s) / stacks;
        const float phi = kPi * v;                          // 0 at the top pole
        for (int l = 0; l <= slices; ++l) {
            const float u = static_cast<float>(l) / slices;
            const float th = 2.0f * kPi * u;
            const glm::vec3 n(std::sin(phi) * std::cos(th), std::cos(phi), std::sin(phi) * std::sin(th));
            push(m, nm, n * 0.5f, n, {u, v});
        }
    }
    const unsigned stride = static_cast<unsigned>(slices + 1);
    for (int s = 0; s < stacks; ++s) {
        for (int l = 0; l < slices; ++l) {
            const unsigned a = base + s * stride + l;
            const unsigned b = a + stride;
            indices.insert(indices.end(), {a, a + 1, b, a + 1, b + 1, b});
        }
    }
}

// ------------------------------------------------------------------------------------------ Mesh

Mesh::Mesh(const MeshData& data)
{
    if (data.empty()) return;
    indexCount_ = static_cast<GLsizei>(data.indices.size());

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.vertices.size() * sizeof(Vertex)), data.vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.indices.size() * sizeof(unsigned)), data.indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, pos)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, uv)));

    glBindVertexArray(0);
}

Mesh::~Mesh() { release(); }

Mesh::Mesh(Mesh&& o) noexcept
    : vao_(o.vao_), vbo_(o.vbo_), ebo_(o.ebo_), indexCount_(o.indexCount_)
{
    o.vao_ = o.vbo_ = o.ebo_ = 0;
    o.indexCount_ = 0;
}

Mesh& Mesh::operator=(Mesh&& o) noexcept
{
    if (this != &o) {
        release();
        vao_ = o.vao_; vbo_ = o.vbo_; ebo_ = o.ebo_; indexCount_ = o.indexCount_;
        o.vao_ = o.vbo_ = o.ebo_ = 0;
        o.indexCount_ = 0;
    }
    return *this;
}

void Mesh::release()
{
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    vao_ = vbo_ = ebo_ = 0;
    indexCount_ = 0;
}

void Mesh::draw() const
{
    if (!vao_) return;
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
