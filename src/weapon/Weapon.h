#pragma once
#include "render/Mesh.h"

#include <glm/glm.hpp>

#include <vector>

class Shader;

struct WeaponInput {
    bool firePressed = false;       // left mouse button went down this frame
    bool aimHeld = false;           // right mouse button is held
    bool reloadPressed = false;
    glm::vec2 mouseDelta{0.0f};     // pixels this frame (the gun lags behind the view)
    float walkPhase = 0.0f;         // from WalkBob
    float walkIntensity = 0.0f;
};

struct WeaponEvents {
    bool fired = false;
    bool dryFire = false;           // hammer fell on an empty chamber
};

// A first-person Colt Navy 1851 percussion revolver (the Colt of the Victorian era), modelled from primitives.
// Handles aiming (ADS), recoil, hammer and cylinder animation, ammo and reloading.
// Model space: the bore points down -Z, +Y is up, the origin is at the back of the frame.
class Weapon {
public:
    static constexpr int kMaxAmmo = 6;            // chambers in the cylinder
    static constexpr int kStartReserve = 30;      // spare rounds in the pouch

    Weapon();

    WeaponEvents update(float dt, float time, const WeaponInput& input);

    // placement of the gun in camera space (hip / aim position, sway, recoil, reload motion)
    glm::mat4 localTransform() const;
    void draw(Shader& sceneShader, const glm::mat4& invView) const;

    glm::vec3 muzzleLocal() const { return glm::vec3(0.0f, 0.0f, -0.345f); }

    float aim() const { return aim_; }                       // 0 = hip, 1 = fully aimed
    float cameraKickDegrees() const;                         // recoil pitch applied to the view
    float spreadDegrees(float moveSpeed) const;              // random cone of the next shot
    int   ammo() const { return ammo_; }                     // rounds loaded in the cylinder
    int   reserve() const { return reserve_; }               // spare rounds that can be loaded
    void  addReserve(int rounds) { reserve_ += rounds; }
    bool  canReload() const { return !reloading_ && ammo_ < kMaxAmmo && reserve_ > 0; }
    void  reset();
    bool  reloading() const { return reloading_; }
    float reloadProgress() const { return reloading_ ? reloadT_ / kReloadTime : 0.0f; }
    float timeSinceShot() const { return sinceShot_; }

private:
    enum class Role { Static, Drum, Hammer };
    struct Part {
        Mesh mesh;
        glm::vec3 tint{1.0f};
        float roughness = 0.5f;
        float metallic = 0.0f;
        Role role = Role::Static;
    };

    static constexpr float kReloadTime = 2.4f;

    void build();
    void addPart(const MeshData& data, const glm::vec3& tint, float roughness, float metallic, Role role);
    glm::mat4 partMatrix(Role role) const;

    std::vector<Part> parts_;

    float aim_ = 0.0f;
    float kick_ = 0.0f;
    float cooldown_ = 0.0f;
    float sinceShot_ = 10.0f;
    int   ammo_ = kMaxAmmo;
    int   reserve_ = kStartReserve;
    bool  reloading_ = false;
    float reloadT_ = 0.0f;

    float drumAngle_ = 0.0f, drumTarget_ = 0.0f;
    float hammerAngle_ = 0.35f, hammerDelay_ = 0.0f;
    glm::vec2 lag_{0.0f};
    glm::vec3 sway_{0.0f};
};
