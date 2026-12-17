#pragma once
#include <glad/glad.h>

#include <cstdint>
#include <vector>

// 2D RGBA8 texture with mipmaps, repeat wrapping and (if available) anisotropic filtering.
class Texture {
public:
    Texture() = default;
    // srgb = true for colour data (albedo), false for data maps (normal / roughness).
    Texture(int width, int height, const std::vector<std::uint8_t>& rgba, bool srgb);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& o) noexcept;
    Texture& operator=(Texture&& o) noexcept;

    void bind(unsigned unit) const;
    GLuint id() const { return id_; }

private:
    GLuint id_ = 0;
};
