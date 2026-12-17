#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <functional>
#include <memory>

class Scene;
class Shader;

// Omnidirectional shadow map for one point light (the barrel fire).
// The scene is drawn six times from the light, one per cube-map face, storing the distance to the nearest
// surface in a single-channel float cube map. Lit shaders compare against it (assets/shaders/shadow.glsl).
class ShadowMap {
public:
    explicit ShadowMap(int resolution = 1024);
    ~ShadowMap();

    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    // Renders the shadow casters as seen from lightPos. Restores the previous framebuffer and viewport.
    // `extraCasters` draws the moving things (characters, car) with the shadow shader's uModel set per part.
    void render(const Scene& scene, const glm::vec3& lightPos, const std::function<void(Shader&)>& extraCasters);

    GLuint texture() const { return cubeTex_; }
    float farPlane() const { return far_; }

private:
    int size_;
    float far_ = 45.0f;
    GLuint fbo_ = 0, cubeTex_ = 0, depthRb_ = 0;
    std::unique_ptr<Shader> shader_;
};
