#pragma once
#include "render/Light.h"
#include "render/Mesh.h"
#include "render/ProceduralTextures.h"
#include "render/Shader.h"

#include <glm/glm.hpp>

#include <random>
#include <vector>

// What a bullet hit - decides which impact effect is spawned.
enum class Surface { Brick, Cobble, Metal, Wood };

struct RayHit {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    Surface surface = Surface::Brick;
    float distance = 0.0f;
};

// Everything static in the alley: Victorian terraced houses, shopfronts, cobbled road, props and the burning barrel.
// There are NO lamps: the barrel is the only light source in the scene.
// Geometry is baked per material (see Batch), so the whole environment is ~12 draw calls.
class Scene {
public:
    Scene();

    void update(float dt);
    // `flicker` scales the glowing embers so they pulse together with the barrel light.
    void render(Shader& sceneShader, float flicker) const;
    // geometry only, for the shadow map: everything except the burning drum, its logs and coals
    void renderShadowCasters() const;

    // keeps a walking camera inside the alley and out of props
    glm::vec3 collide(glm::vec3 position, float radius) const;

    // nearest hit of a ray against walls, ground, crates, barrels... (used for bullets)
    bool raycast(const glm::vec3& origin, const glm::vec3& dir, float maxDist, RayHit& hit) const;

    // a place where a henchman can crouch out of sight; he steps out along peekDir to shoot
    struct CoverSpot { glm::vec3 hider; glm::vec2 peekDir; };
    const std::vector<CoverSpot>& coverSpots() const { return coverSpots_; }
    const std::vector<PointLight>& lamps() const { return lamps_; }      // street lamps on the two streets (none in the alley)

    const PointLight& barrelLightBase() const { return barrelLight_; }
    glm::vec3 fireOrigin() const { return fireOrigin_; }     // where flames are born (inside the drum)
    glm::vec3 barrelPosition() const { return barrelPos_; }
    float barrelRadius() const { return barrelRadius_; }
    float barrelHeight() const { return barrelHeight_; }

    float halfWidth() const { return halfWidth_; }
    float halfLength() const { return halfLength_; }

private:
    enum BatchId {
        BRICK, STONE, COBBLE, WOOD, CHAR_WOOD, RUST, IRON, BARREL,
        GLASS_DARK, PAPER, EMBER, SNOW_DRIFT, BARREL_FIRE, LOGS, LAMP_GLASS, BATCH_COUNT
    };

    struct Material {
        const Texture* albedo = nullptr;
        const Texture* normal = nullptr;
        int   mapMode = 1;                       // 0 mesh UV, 1 world box mapping, 2 flat colour
        float uvScale = 1.0f;
        glm::vec3 tint{1.0f};
        float roughness = 1.0f;
        float metallic = 0.0f;
        glm::vec3 emissive{0.0f};
        float snowCover = 1.0f;
        float normalStrength = 1.0f;
        bool  flickerEmissive = false;
        bool  castsShadow = true;       // the burning drum itself must not shadow its own fire
    };

    struct Batch {
        Material material;
        MeshData data;
        Mesh mesh;
    };

    struct Circle { glm::vec2 c; float r; };
    struct Box { glm::vec2 min, max; };
    struct Facade { glm::vec3 origin, normal, along; float halfWidth, height; };   // a building front (for bullets)
    struct Rect { glm::vec2 min, max; };                                         // walkable / ground area on the xz plane
    struct HitBox { glm::vec3 min, max; Surface surface; };
    struct HitCylinder { glm::vec2 c; float r; float h; Surface surface; };

    // ---- construction helpers (all positions in world space)
    void setupMaterials();
    void cube(BatchId b, const glm::vec3& center, const glm::vec3& size);
    void cubeY(BatchId b, const glm::vec3& center, const glm::vec3& size, float angleY);
    void cubeX(BatchId b, const glm::vec3& center, const glm::vec3& size, float angleX);
    void cyl(BatchId b, const glm::vec3& center, float radius, float height, float topScale = 1.0f, int seg = 20, bool caps = true);
    void cylBetween(BatchId b, const glm::vec3& a, const glm::vec3& c, float radius, int seg = 12);
    void sphere(BatchId b, const glm::vec3& center, const glm::vec3& size);

    void buildGround();
    void buildBuildings();
    void buildBuilding(int side, float z0, float z1, float height, float setback, float halfW);
    void buildRow(const glm::mat4& frame, float halfW, float zFrom, float zTo);
    void buildStreets();
    void addPostLamp(float x, float z);
    glm::vec3 clampToWalkable(glm::vec3 p, float r) const;
    void buildProps();
    void buildSnowDrifts();
    void buildBarrel();
    void addClosedBarrel(float x, float z);
    void addBarrow(float x, float z);
    void finalizeMeshes();

    float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng_); }

    // ---- data
    float halfWidth_ = 2.2f;
    float halfLength_ = 28.0f;

    glm::vec3 barrelPos_{-1.65f, 0.0f, -4.0f};
    float barrelRadius_ = 0.30f;
    float barrelHeight_ = 0.90f;
    glm::vec3 fireOrigin_{0.0f};
    PointLight barrelLight_;

    std::vector<Circle> circles_;
    std::vector<Box> boxes_;
    std::vector<Facade> facades_;
    std::vector<Rect> walkable_, groundRects_;
    std::vector<CoverSpot> coverSpots_;
    std::vector<PointLight> lamps_;
    glm::mat4 frame_{1.0f};            // local -> world transform used while building a row of houses
    std::vector<HitBox> hitBoxes_;
    std::vector<HitCylinder> hitCylinders_;

    ProceduralTextures::TexturePair brickTex_, cobbleTex_, woodTex_, rustTex_, snowTex_;
    std::vector<Batch> batches_;
    std::mt19937 rng_{1890};
    float time_ = 0.0f;
};
