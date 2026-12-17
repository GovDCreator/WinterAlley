#include "render/Shader.h"

#include "core/Paths.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {

std::string loadSource(const std::string& path, int depth = 0)
{
    if (depth > 8) throw std::runtime_error("Shader #include nesting too deep: " + path);

    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open shader file: " + path);

    const std::string dir = path.substr(0, path.find_last_of("/\\") + 1);

    std::stringstream out;
    std::string line;
    while (std::getline(file, line)) {
        const size_t first = line.find_first_not_of(" \t");
        if (first != std::string::npos && line.compare(first, 8, "#include") == 0) {
            const size_t a = line.find('"', first);
            const size_t b = line.find('"', a + 1);
            if (a == std::string::npos || b == std::string::npos)
                throw std::runtime_error("Malformed #include in " + path);
            out << loadSource(dir + line.substr(a + 1, b - a - 1), depth + 1) << "\n";
        } else {
            out << line << "\n";
        }
    }
    return out.str();
}

GLuint compile(GLenum type, const std::string& source, const std::string& name)
{
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(static_cast<size_t>(len) + 1, 0);
        glGetShaderInfoLog(shader, len, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Shader compile error in " + name + ":\n" + log.data());
    }
    return shader;
}

} // namespace

Shader::Shader(const std::string& vertexFile, const std::string& fragmentFile)
{
    const std::string vsPath = assetPath("shaders/" + vertexFile);
    const std::string fsPath = assetPath("shaders/" + fragmentFile);

    GLuint vs = compile(GL_VERTEX_SHADER, loadSource(vsPath), vertexFile);
    GLuint fs = compile(GL_FRAGMENT_SHADER, loadSource(fsPath), fragmentFile);

    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glLinkProgram(program_);

    GLint ok = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(static_cast<size_t>(len) + 1, 0);
        glGetProgramInfoLog(program_, len, nullptr, log.data());
        glDeleteShader(vs);
        glDeleteShader(fs);
        throw std::runtime_error("Shader link error (" + vertexFile + " + " + fragmentFile + "):\n" + log.data());
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
}

Shader::~Shader()
{
    if (program_) glDeleteProgram(program_);
}

GLint Shader::location(const std::string& name)
{
    auto it = cache_.find(name);
    if (it != cache_.end()) return it->second;
    GLint loc = glGetUniformLocation(program_, name.c_str());
    cache_[name] = loc;           // -1 (optimised away) is cached too; setting it is a silent no-op
    return loc;
}

void Shader::setInt(const std::string& n, int v) { glUniform1i(location(n), v); }
void Shader::setFloat(const std::string& n, float v) { glUniform1f(location(n), v); }
void Shader::setVec2(const std::string& n, const glm::vec2& v) { glUniform2fv(location(n), 1, glm::value_ptr(v)); }
void Shader::setVec3(const std::string& n, const glm::vec3& v) { glUniform3fv(location(n), 1, glm::value_ptr(v)); }
void Shader::setMat4(const std::string& n, const glm::mat4& m) { glUniformMatrix4fv(location(n), 1, GL_FALSE, glm::value_ptr(m)); }

void Shader::setVec3Array(const std::string& n, const glm::vec3* data, int count)
{
    if (count > 0) glUniform3fv(location(n), count, glm::value_ptr(data[0]));
}

void Shader::setFloatArray(const std::string& n, const float* data, int count)
{
    if (count > 0) glUniform1fv(location(n), count, data);
}
