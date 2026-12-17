#include "render/ShadowMap.h"

#include "render/Shader.h"
#include "scene/Scene.h"

#include <glm/gtc/matrix_transform.hpp>

ShadowMap::ShadowMap(int resolution) : size_(resolution)
{
    shader_ = std::make_unique<Shader>("shadow.vert", "shadow.frag");

    glGenTextures(1, &cubeTex_);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubeTex_);
    for (int i = 0; i < 6; ++i)
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_R32F, size_, size_, 0, GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);     // distances must not be blended
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glGenRenderbuffers(1, &depthRb_);
    glBindRenderbuffer(GL_RENDERBUFFER, depthRb_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, size_, size_);

    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRb_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X, cubeTex_, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // start fully lit (distance 1.0 = "nothing in the way") so the very first frame has no black flash
    GLint prevFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 6; ++i) {
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, cubeTex_, 0);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(prevFbo));
}

ShadowMap::~ShadowMap()
{
    if (fbo_) glDeleteFramebuffers(1, &fbo_);
    if (depthRb_) glDeleteRenderbuffers(1, &depthRb_);
    if (cubeTex_) glDeleteTextures(1, &cubeTex_);
}

void ShadowMap::render(const Scene& scene, const glm::vec3& lightPos, const std::function<void(Shader&)>& extraCasters)
{
    GLint prevFbo = 0;
    GLint prevViewport[4];
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
    glGetIntegerv(GL_VIEWPORT, prevViewport);

    struct Face { glm::vec3 dir, up; };
    static const Face faces[6] = {
        {{ 1, 0, 0}, {0, -1, 0}}, {{-1, 0, 0}, {0, -1, 0}},
        {{ 0, 1, 0}, {0, 0, 1}},  {{ 0, -1, 0}, {0, 0, -1}},
        {{ 0, 0, 1}, {0, -1, 0}}, {{ 0, 0, -1}, {0, -1, 0}}};

    const glm::mat4 proj = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, far_);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glViewport(0, 0, size_, size_);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    shader_->use();
    shader_->setVec3("uLightPos", lightPos);
    shader_->setFloat("uFar", far_);

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    for (int i = 0; i < 6; ++i) {
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, cubeTex_, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 view = glm::lookAt(lightPos, lightPos + faces[i].dir, faces[i].up);
        shader_->setMat4("uViewProj", proj * view);
        shader_->setMat4("uModel", glm::mat4(1.0f));
        scene.renderShadowCasters();
        if (extraCasters) extraCasters(*shader_);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(prevFbo));
    glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
}
