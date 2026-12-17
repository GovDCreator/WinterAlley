#include "render/Renderer.h"

#include "effects/Decals.h"
#include "effects/FireSystem.h"
#include "effects/ImpactSystem.h"
#include "effects/FogSystem.h"
#include "effects/SnowSystem.h"
#include "game/Game.h"
#include "scene/Scene.h"
#include "weapon/Weapon.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <vector>

Renderer::Renderer(int width, int height) : postProcessing_(width, height), shadowMap_(1024)
{
    sceneShader_ = std::make_unique<Shader>("scene.vert", "scene.frag");
    skyShader_   = std::make_unique<Shader>("sky.vert", "sky.frag");
    snowShader_  = std::make_unique<Shader>("particle.vert", "snow.frag");
    fireShader_  = std::make_unique<Shader>("particle.vert", "fire.frag");
    decalShader_ = std::make_unique<Shader>("decal.vert", "decal.frag");

    glGenVertexArrays(1, &emptyVao_);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);        // the scene is two-sided (barrel interior, thin geometry)
}

Renderer::~Renderer()
{
    if (emptyVao_) glDeleteVertexArrays(1, &emptyVao_);
}

void Renderer::resize(int width, int height)
{
    postProcessing_.resize(width, height);
}

void Renderer::beginFrame(const FrameContext& ctx, const FogSystem& fog)
{
    ctx_ = ctx;
    fog_ = &fog;

    // Light 0 is always the barrel fire (the only one with shadows). From the rest keep the most important
    // ones for this camera position: strong and close beats weak and far.
    std::vector<PointLight> chosen;
    if (!ctx_.lights.empty()) {
        chosen.push_back(ctx_.lights.front());
        std::vector<PointLight> others(ctx_.lights.begin() + 1, ctx_.lights.end());
        const glm::vec3 cam = ctx_.camPos;
        std::sort(others.begin(), others.end(), [&](const PointLight& a, const PointLight& b) {
            const float da = glm::length(a.position - cam), db = glm::length(b.position - cam);
            return a.intensity / (1.0f + da * da) > b.intensity / (1.0f + db * db);
        });
        for (size_t i = 0; i < others.size() && chosen.size() < static_cast<size_t>(kMaxLights); ++i)
            chosen.push_back(others[i]);
    }
    lightCount_ = static_cast<int>(chosen.size());
    for (int i = 0; i < lightCount_; ++i) {
        lightPos_[i]   = chosen[static_cast<size_t>(i)].position;
        lightColor_[i] = chosen[static_cast<size_t>(i)].radiance();
        lightRange_[i] = chosen[static_cast<size_t>(i)].range;
    }

    postProcessing_.bindSceneTarget();
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glClearColor(fog.color.r, fog.color.g, fog.color.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::setCommon(Shader& s)
{
    s.use();
    s.setInt("uNumLights", lightCount_);
    s.setVec3Array("uLightPos", lightPos_, lightCount_);
    s.setVec3Array("uLightColor", lightColor_, lightCount_);
    s.setFloatArray("uLightRange", lightRange_, lightCount_);
    s.setVec3("uCamPos", ctx_.camPos);
    s.setFloat("uTime", ctx_.time);
    fog_->applyToShader(s);

    // shadow cube map of the barrel light on texture unit 4
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_CUBE_MAP, shadowMap_.texture());
    glActiveTexture(GL_TEXTURE0);
    s.setInt("uShadowMap", 4);
    s.setInt("uShadowOn", (shadows && lightCount_ > 0) ? 1 : 0);
    s.setFloat("uShadowFar", shadowMap_.farPlane());
}

void Renderer::renderShadows(const Scene& scene, const Game& game)
{
    // light 0 is always the barrel fire; the map follows its flickering position, so shadows dance with it
    if (shadows && lightCount_ > 0)
        shadowMap_.render(scene, lightPos_[0], [&](Shader& shadowShader) { game.drawShadowCasters(shadowShader); });
}

void Renderer::renderCharacters(const Game& game, float time)
{
    setCommon(*sceneShader_);
    sceneShader_->setMat4("uViewProj", ctx_.proj * ctx_.view);
    sceneShader_->setVec3("uMoonDir", glm::normalize(moonDir));
    sceneShader_->setVec3("uMoonColor", moonColor);
    sceneShader_->setVec3("uAmbientSky", ambientSky * ambientStrength);
    sceneShader_->setVec3("uAmbientGround", ambientGround * ambientStrength);
    sceneShader_->setVec3("uFirePos", ctx_.firePos);
    sceneShader_->setInt("uAlbedo", 0);
    sceneShader_->setInt("uNormalMap", 1);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    game.draw(*sceneShader_, time);
}

void Renderer::renderSky()
{
    setCommon(*skyShader_);
    skyShader_->setMat4("uInvViewProj", glm::inverse(ctx_.proj * ctx_.view));
    skyShader_->setVec3("uMoonDir", glm::normalize(moonDir));
    skyShader_->setVec3("uSkyZenith", skyZenith);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glBindVertexArray(emptyVao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void Renderer::renderEnvironment(const Scene& scene)
{
    setCommon(*sceneShader_);
    sceneShader_->setMat4("uViewProj", ctx_.proj * ctx_.view);
    sceneShader_->setMat4("uModel", glm::mat4(1.0f));          // the alley is baked in world space
    sceneShader_->setVec3("uMoonDir", glm::normalize(moonDir));
    sceneShader_->setVec3("uMoonColor", moonColor);
    sceneShader_->setVec3("uAmbientSky", ambientSky * ambientStrength);
    sceneShader_->setVec3("uAmbientGround", ambientGround * ambientStrength);
    sceneShader_->setVec3("uFirePos", ctx_.firePos);
    sceneShader_->setInt("uAlbedo", 0);
    sceneShader_->setInt("uNormalMap", 1);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    scene.render(*sceneShader_, ctx_.flicker);
}

void Renderer::renderSnow(SnowSystem& snow)
{
    setCommon(*snowShader_);
    snowShader_->setMat4("uView", ctx_.view);
    snowShader_->setMat4("uProj", ctx_.proj);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    snow.render(*snowShader_);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Renderer::renderFire(FireSystem& fire)
{
    setCommon(*fireShader_);
    fireShader_->setMat4("uView", ctx_.view);
    fireShader_->setMat4("uProj", ctx_.proj);

    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    fire.render(*fireShader_);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Renderer::renderDecals(Decals& decals)
{
    setCommon(*decalShader_);
    decalShader_->setMat4("uViewProj", ctx_.proj * ctx_.view);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    decals.draw();
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Renderer::renderImpacts(ImpactSystem& impacts)
{
    setCommon(*fireShader_);
    fireShader_->setMat4("uView", ctx_.view);
    fireShader_->setMat4("uProj", ctx_.proj);

    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    impacts.render(*fireShader_);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Renderer::renderViewmodel(const Weapon& weapon)
{
    // The gun is drawn after everything else with a fresh depth buffer and its own projection,
    // so it never pokes into walls. Its lighting is still the real point lights (fire, muzzle flash).
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    const float aspect = ctx_.proj[1][1] / ctx_.proj[0][0];
    const glm::mat4 viewmodelProj = glm::perspective(glm::radians(58.0f), aspect, 0.01f, 5.0f);

    setCommon(*sceneShader_);
    sceneShader_->setMat4("uViewProj", viewmodelProj * ctx_.view);
    sceneShader_->setVec3("uMoonDir", glm::normalize(moonDir));
    sceneShader_->setVec3("uMoonColor", glm::vec3(0.0f));
    sceneShader_->setVec3("uAmbientSky", viewmodelAmbient * ambientStrength);
    sceneShader_->setVec3("uAmbientGround", viewmodelAmbient * (0.5f * ambientStrength));
    sceneShader_->setVec3("uFirePos", ctx_.firePos);

    weapon.draw(*sceneShader_, glm::inverse(ctx_.view));
}

void Renderer::endFrame()
{
    postProcessing_.apply(post, ctx_.time);
}
