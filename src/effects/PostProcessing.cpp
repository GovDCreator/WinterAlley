#include "effects/PostProcessing.h"

#include "render/Shader.h"

#include <algorithm>

PostProcessing::PostProcessing(int width, int height) : width_(width), height_(height)
{
    GLint maxSamples = 4;
    glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
    samples_ = std::max(1, std::min(4, static_cast<int>(maxSamples)));

    bright_    = std::make_unique<Shader>("post.vert", "post_bright.frag");
    blur_      = std::make_unique<Shader>("post.vert", "post_blur.frag");
    copy_      = std::make_unique<Shader>("post.vert", "post_copy.frag");
    composite_ = std::make_unique<Shader>("post.vert", "post_composite.frag");

    glGenVertexArrays(1, &emptyVao_);       // core profile needs a VAO bound even for attribute-less draws
    createTargets();
}

PostProcessing::~PostProcessing()
{
    destroyTargets();
    if (emptyVao_) glDeleteVertexArrays(1, &emptyVao_);
}

void PostProcessing::createColorTarget(Target& t, int w, int h)
{
    t.w = w;
    t.h = h;
    glGenTextures(1, &t.tex);
    glBindTexture(GL_TEXTURE_2D, t.tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &t.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
}

void PostProcessing::destroyTarget(Target& t)
{
    if (t.fbo) glDeleteFramebuffers(1, &t.fbo);
    if (t.tex) glDeleteTextures(1, &t.tex);
    t = Target();
}

void PostProcessing::createTargets()
{
    // multisampled HDR render target
    glGenRenderbuffers(1, &msaaColor_);
    glBindRenderbuffer(GL_RENDERBUFFER, msaaColor_);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples_, GL_RGBA16F, width_, height_);

    glGenRenderbuffers(1, &msaaDepth_);
    glBindRenderbuffer(GL_RENDERBUFFER, msaaDepth_);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples_, GL_DEPTH_COMPONENT24, width_, height_);

    glGenFramebuffers(1, &msaaFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, msaaFbo_);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msaaColor_);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msaaDepth_);

    createColorTarget(resolve_, width_, height_);

    const int hw = std::max(1, width_ / 2), hh = std::max(1, height_ / 2);
    const int qw = std::max(1, width_ / 4), qh = std::max(1, height_ / 4);
    for (int i = 0; i < 2; ++i) {
        createColorTarget(half_[i], hw, hh);
        createColorTarget(quarter_[i], qw, qh);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PostProcessing::destroyTargets()
{
    if (msaaFbo_) glDeleteFramebuffers(1, &msaaFbo_);
    if (msaaColor_) glDeleteRenderbuffers(1, &msaaColor_);
    if (msaaDepth_) glDeleteRenderbuffers(1, &msaaDepth_);
    msaaFbo_ = msaaColor_ = msaaDepth_ = 0;

    destroyTarget(resolve_);
    for (int i = 0; i < 2; ++i) {
        destroyTarget(half_[i]);
        destroyTarget(quarter_[i]);
    }
}

void PostProcessing::resize(int width, int height)
{
    if (width <= 0 || height <= 0) return;
    width_ = width;
    height_ = height;
    destroyTargets();
    createTargets();
}

void PostProcessing::bindSceneTarget()
{
    glBindFramebuffer(GL_FRAMEBUFFER, msaaFbo_);
    glViewport(0, 0, width_, height_);
}

void PostProcessing::drawFullscreen() const
{
    glBindVertexArray(emptyVao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
}

void PostProcessing::apply(const PostSettings& s, float time)
{
    // 1. resolve MSAA into a plain texture
    glBindFramebuffer(GL_READ_FRAMEBUFFER, msaaFbo_);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolve_.fbo);
    glBlitFramebuffer(0, 0, width_, height_, 0, 0, width_, height_, GL_COLOR_BUFFER_BIT, GL_NEAREST);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    if (s.bloom) {
        // 2. bright pass into the half-resolution target
        glBindFramebuffer(GL_FRAMEBUFFER, half_[0].fbo);
        glViewport(0, 0, half_[0].w, half_[0].h);
        bright_->use();
        bright_->setInt("uScene", 0);
        bright_->setFloat("uThreshold", s.bloomThreshold);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, resolve_.tex);
        drawFullscreen();

        // 3. blur the half-res glow (tight)
        blur_->use();
        blur_->setInt("uImage", 0);
        for (int i = 0; i < 2; ++i) {
            glBindFramebuffer(GL_FRAMEBUFFER, half_[1].fbo);
            glViewport(0, 0, half_[1].w, half_[1].h);
            blur_->setVec2("uDir", glm::vec2(1.0f, 0.0f));
            glBindTexture(GL_TEXTURE_2D, half_[0].tex);
            drawFullscreen();

            glBindFramebuffer(GL_FRAMEBUFFER, half_[0].fbo);
            blur_->setVec2("uDir", glm::vec2(0.0f, 1.0f));
            glBindTexture(GL_TEXTURE_2D, half_[1].tex);
            drawFullscreen();
        }

        // 4. downsample to quarter resolution and blur again (wide glow)
        glBindFramebuffer(GL_FRAMEBUFFER, quarter_[0].fbo);
        glViewport(0, 0, quarter_[0].w, quarter_[0].h);
        copy_->use();
        copy_->setInt("uImage", 0);
        glBindTexture(GL_TEXTURE_2D, half_[0].tex);
        drawFullscreen();

        blur_->use();
        for (int i = 0; i < 4; ++i) {
            glBindFramebuffer(GL_FRAMEBUFFER, quarter_[1].fbo);
            blur_->setVec2("uDir", glm::vec2(1.0f, 0.0f));
            glBindTexture(GL_TEXTURE_2D, quarter_[0].tex);
            drawFullscreen();

            glBindFramebuffer(GL_FRAMEBUFFER, quarter_[0].fbo);
            blur_->setVec2("uDir", glm::vec2(0.0f, 1.0f));
            glBindTexture(GL_TEXTURE_2D, quarter_[1].tex);
            drawFullscreen();
        }
    }

    // 5. composite to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width_, height_);
    composite_->use();
    composite_->setInt("uScene", 0);
    composite_->setInt("uBloom0", 1);
    composite_->setInt("uBloom1", 2);
    composite_->setInt("uBloomOn", s.bloom ? 1 : 0);
    composite_->setFloat("uBloomStrength", s.bloomStrength);
    composite_->setFloat("uExposure", s.exposure);
    composite_->setFloat("uVignette", s.vignette);
    composite_->setFloat("uTime", time);
    composite_->setVec2("uResolution", glm::vec2(static_cast<float>(width_), static_cast<float>(height_)));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, resolve_.tex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, half_[0].tex);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, quarter_[0].tex);
    drawFullscreen();

    glActiveTexture(GL_TEXTURE0);
}
