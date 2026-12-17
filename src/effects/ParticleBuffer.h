#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <vector>

// Per-instance data uploaded for every particle (matches particle.vert):
//   posSize = xyz world position, w = radius in metres
//   data    = x life 0..1, y temperature, z rotation, w random seed
struct ParticleGPU {
    glm::vec4 posSize;
    glm::vec4 data;
};

// One shared unit quad + a streaming instance buffer. draw() renders every particle in a single
// instanced call, so thousands of snowflakes cost one draw call.
class ParticleBuffer {
public:
    explicit ParticleBuffer(size_t capacity);
    ~ParticleBuffer();

    ParticleBuffer(const ParticleBuffer&) = delete;
    ParticleBuffer& operator=(const ParticleBuffer&) = delete;

    void draw(const std::vector<ParticleGPU>& instances);

private:
    GLuint vao_ = 0, quadVbo_ = 0, instanceVbo_ = 0;
    size_t capacity_ = 0;
};
