#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <vector>

struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec2 uv;
};

// CPU-side geometry builder. Every add*() call bakes a transform into the vertices, so a whole
// material's worth of props (hundreds of bricks, windows, pipes...) ends up in ONE mesh / draw call.
struct MeshData {
    std::vector<Vertex>   vertices;
    std::vector<unsigned> indices;

    // unit cube centred on the origin (edge length 1)
    void addCube(const glm::mat4& m);
    // cylinder along +Y, radius 0.5, height 1, centred on the origin.
    // topScale < 1 makes a cone / tapered cylinder.
    void addCylinder(const glm::mat4& m, int segments = 20, float topScale = 1.0f, bool caps = true);
    // sphere of radius 0.5
    void addSphere(const glm::mat4& m, int stacks = 8, int slices = 14);

    bool empty() const { return indices.empty(); }

private:
    unsigned push(const glm::mat4& m, const glm::mat3& nm, const glm::vec3& p, const glm::vec3& n, const glm::vec2& uv);
};

// GPU mesh (VAO + VBO + EBO). Vertex layout: location 0 = pos, 1 = normal, 2 = uv.
class Mesh {
public:
    Mesh() = default;
    explicit Mesh(const MeshData& data);
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& o) noexcept;
    Mesh& operator=(Mesh&& o) noexcept;

    void draw() const;
    bool empty() const { return indexCount_ == 0; }

private:
    void release();

    GLuint vao_ = 0, vbo_ = 0, ebo_ = 0;
    GLsizei indexCount_ = 0;
};
