#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <memory>

class Shader;

struct PostSettings {
    float exposure = 1.2f;
    float bloomStrength = 0.35f;
    float bloomThreshold = 1.0f;
    float vignette = 0.35f;
    bool  bloom = true;
};

// HDR pipeline:
//   scene -> 4x MSAA RGBA16F framebuffer -> resolve -> bright-pass -> blur (1/2 and 1/4 res)
//   -> composite (bloom + exposure + ACES tone mapping + vignette + grain + gamma) -> screen
class PostProcessing {
public:
    PostProcessing(int width, int height);
    ~PostProcessing();

    PostProcessing(const PostProcessing&) = delete;
    PostProcessing& operator=(const PostProcessing&) = delete;

    void resize(int width, int height);
    void bindSceneTarget();                                   // render the world into this
    void apply(const PostSettings& settings, float time);     // resolve + post-process to the default framebuffer

private:
    struct Target {
        GLuint fbo = 0;
        GLuint tex = 0;
        int w = 0, h = 0;
    };

    void createTargets();
    void destroyTargets();
    static void createColorTarget(Target& t, int w, int h);
    static void destroyTarget(Target& t);
    void drawFullscreen() const;

    int width_, height_;
    int samples_ = 4;

    GLuint msaaFbo_ = 0, msaaColor_ = 0, msaaDepth_ = 0;
    Target resolve_;
    Target half_[2];
    Target quarter_[2];
    GLuint emptyVao_ = 0;

    std::unique_ptr<Shader> bright_, blur_, copy_, composite_;
};
