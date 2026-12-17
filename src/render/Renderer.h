#pragma once
#include "effects/PostProcessing.h"
#include "render/Light.h"
#include "render/ShadowMap.h"
#include "render/Shader.h"

#include <glm/glm.hpp>

#include <memory>
#include <vector>

class Scene;
class SnowSystem;
class FireSystem;
class FogSystem;
class ImpactSystem;
class Decals;
class Weapon;
class Game;

// Everything that changes per frame and is shared by all passes.
struct FrameContext {
    glm::mat4 view{1.0f};
    glm::mat4 proj{1.0f};
    glm::vec3 camPos{0.0f};
    float time = 0.0f;
    std::vector<PointLight> lights;     // light 0 must be the barrel fire; the 11 most important others are used
    float flicker = 1.0f;               // multiplier for glowing embers
    glm::vec3 firePos{0.0f};            // snow melts around this point
};

// Owns the shaders and GL state for each pass and decides the order of drawing.
// It contains NO effect logic: snow, fire and fog simulate themselves, the renderer only calls them.
//
//   beginFrame -> renderSky -> renderEnvironment -> renderSnow -> renderFire -> endFrame (post-processing)
class Renderer {
public:
    Renderer(int width, int height);
    ~Renderer();

    void resize(int width, int height);

    void beginFrame(const FrameContext& ctx, const FogSystem& fog);
    void renderShadows(const Scene& scene, const Game& game);   // shadow map of the barrel fire (call after beginFrame)
    void renderSky();
    void renderEnvironment(const Scene& scene);
    void renderSnow(SnowSystem& snow);
    void renderFire(FireSystem& fire);
    void renderCharacters(const Game& game, float time);    // the man, the henchmen, the car, pickups
    void renderDecals(Decals& decals);              // bullet holes
    void renderImpacts(ImpactSystem& impacts);      // muzzle flash, powder smoke, sparks, dust
    void renderViewmodel(const Weapon& weapon);     // the revolver, always drawn on top of the world
    void endFrame();

    bool shadows = true;                                 // toggled with T
    PostSettings post;                                   // exposure, bloom, vignette... (tweakable live)

    glm::vec3 moonDir{0.15f, 0.90f, 0.40f};              // direction TOWARDS the moon
    // Cool hemispheric ambient fill keeps the alley readable beyond the fire.
    float ambientStrength = 1.0f; // adjustable at runtime with J / K
    glm::vec3 moonColor{0.045f, 0.060f, 0.090f};
    glm::vec3 ambientSky{0.080f, 0.100f, 0.135f};
    glm::vec3 ambientGround{0.035f, 0.045f, 0.060f};
    glm::vec3 skyZenith{0.0030f, 0.0040f, 0.0070f};
    glm::vec3 viewmodelAmbient{0.040f, 0.050f, 0.065f};   // just enough to see the gun's outline in the dark

private:
    void setCommon(Shader& shader);

    std::unique_ptr<Shader> sceneShader_, skyShader_, snowShader_, fireShader_, decalShader_;
    PostProcessing postProcessing_;
    ShadowMap shadowMap_;
    GLuint emptyVao_ = 0;

    FrameContext ctx_;
    const FogSystem* fog_ = nullptr;
    static constexpr int kMaxLights = 12;
    glm::vec3 lightPos_[kMaxLights];
    glm::vec3 lightColor_[kMaxLights];
    float lightRange_[kMaxLights];
    int lightCount_ = 0;
};
