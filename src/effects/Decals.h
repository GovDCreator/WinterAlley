#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <vector>

// Bullet holes: small quads laid on the surface that was hit (ring buffer, oldest ones are replaced).
class Decals {
public:
    Decals();
    ~Decals();

    Decals(const Decals&) = delete;
    Decals& operator=(const Decals&) = delete;

    void add(const glm::vec3& position, const glm::vec3& normal);
    void draw();
    void clear() { count_ = 0; head_ = 0; }

private:
    struct DecalVertex { glm::vec3 pos; glm::vec2 uv; float seed; };

    static constexpr int kMax = 160;

    GLuint vao_ = 0, vbo_ = 0;
    std::vector<DecalVertex> verts_;      // kMax * 6 vertices, filled as a ring
    int count_ = 0;
    int head_ = 0;
    unsigned counter_ = 0;
};
