#include "effects/Decals.h"

#include <cmath>
#include <cstddef>

Decals::Decals()
{
    verts_.resize(static_cast<size_t>(kMax) * 6);

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts_.size() * sizeof(DecalVertex)), nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(DecalVertex), reinterpret_cast<void*>(offsetof(DecalVertex, pos)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(DecalVertex), reinterpret_cast<void*>(offsetof(DecalVertex, uv)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(DecalVertex), reinterpret_cast<void*>(offsetof(DecalVertex, seed)));
    glBindVertexArray(0);
}

Decals::~Decals()
{
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
}

void Decals::add(const glm::vec3& position, const glm::vec3& normal)
{
    const glm::vec3 n = glm::normalize(normal);
    const glm::vec3 helper = (std::fabs(n.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
    glm::vec3 t = glm::normalize(glm::cross(n, helper));
    glm::vec3 b = glm::cross(n, t);

    // pseudo-random size and spin per decal (deterministic, no RNG state needed)
    ++counter_;
    const float h1 = std::fmod(std::sin(static_cast<float>(counter_) * 12.9898f) * 43758.5453f, 1.0f);
    const float h2 = std::fmod(std::sin(static_cast<float>(counter_) * 78.233f) * 12345.6789f, 1.0f);
    const float size = 0.05f + 0.025f * std::fabs(h1);
    const float ang = 6.2831853f * std::fabs(h2);
    const glm::vec3 t2 = t * std::cos(ang) + b * std::sin(ang);
    const glm::vec3 b2 = -t * std::sin(ang) + b * std::cos(ang);

    const glm::vec3 c = position + n * 0.004f;
    const glm::vec3 p00 = c - t2 * size - b2 * size;
    const glm::vec3 p10 = c + t2 * size - b2 * size;
    const glm::vec3 p11 = c + t2 * size + b2 * size;
    const glm::vec3 p01 = c - t2 * size + b2 * size;
    const float seed = std::fabs(h1);

    DecalVertex quad[6] = {
        {p00, {0, 0}, seed}, {p10, {1, 0}, seed}, {p11, {1, 1}, seed},
        {p00, {0, 0}, seed}, {p11, {1, 1}, seed}, {p01, {0, 1}, seed}};

    const size_t base = static_cast<size_t>(head_) * 6;
    for (int i = 0; i < 6; ++i) verts_[base + static_cast<size_t>(i)] = quad[i];

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferSubData(GL_ARRAY_BUFFER, static_cast<GLintptr>(base * sizeof(DecalVertex)), 6 * sizeof(DecalVertex), &verts_[base]);

    head_ = (head_ + 1) % kMax;
    if (count_ < kMax) ++count_;
}

void Decals::draw()
{
    if (count_ == 0) return;
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, count_ * 6);
    glBindVertexArray(0);
}
