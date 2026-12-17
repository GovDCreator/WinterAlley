#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

// Compiles and links a vertex + fragment shader pair from assets/shaders.
// Supports `#include "file.glsl"` (relative to the including file).
class Shader {
public:
    Shader(const std::string& vertexFile, const std::string& fragmentFile);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const { glUseProgram(program_); }
    GLuint id() const { return program_; }

    void setInt(const std::string& name, int v);
    void setFloat(const std::string& name, float v);
    void setVec2(const std::string& name, const glm::vec2& v);
    void setVec3(const std::string& name, const glm::vec3& v);
    void setMat4(const std::string& name, const glm::mat4& m);
    void setVec3Array(const std::string& name, const glm::vec3* data, int count);
    void setFloatArray(const std::string& name, const float* data, int count);

private:
    GLint location(const std::string& name);

    GLuint program_ = 0;
    std::unordered_map<std::string, GLint> cache_;
};
