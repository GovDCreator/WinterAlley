#include "effects/ParticleBuffer.h"

#include <algorithm>
#include <cstddef>

ParticleBuffer::ParticleBuffer(size_t capacity) : capacity_(capacity)
{
    static const float quad[8] = {-1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f};

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &quadVbo_);
    glGenBuffers(1, &instanceVbo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, quadVbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);

    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(capacity_ * sizeof(ParticleGPU)), nullptr, GL_STREAM_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(ParticleGPU), reinterpret_cast<void*>(offsetof(ParticleGPU, posSize)));
    glVertexAttribDivisor(1, 1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(ParticleGPU), reinterpret_cast<void*>(offsetof(ParticleGPU, data)));
    glVertexAttribDivisor(2, 1);

    glBindVertexArray(0);
}

ParticleBuffer::~ParticleBuffer()
{
    if (instanceVbo_) glDeleteBuffers(1, &instanceVbo_);
    if (quadVbo_) glDeleteBuffers(1, &quadVbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
}

void ParticleBuffer::draw(const std::vector<ParticleGPU>& instances)
{
    const size_t n = std::min(instances.size(), capacity_);
    if (n == 0) return;

    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo_);
    glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(n * sizeof(ParticleGPU)), instances.data());

    glBindVertexArray(vao_);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(n));
    glBindVertexArray(0);
}
