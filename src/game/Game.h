#pragma once
#include "game/Car.h"
#include "game/Character.h"
#include "render/Light.h"
#include "render/Mesh.h"

#include <glm/glm.hpp>

#include <algorithm>

#include <random>
#include <string>
#include <vector>

class Audio;
class Scene;
class ImpactSystem;
class Decals;
class Weapon;
class Shader;

struct ShotResult {
    bool hitEnemy = false;
    bool headshot = false;
    bool killed = false;
    glm::vec3 position{0.0f};
    float distance = 0.0f;
};

// The story of the level:
//   1. You chase a man in a top hat who runs along a foggy street and turns into a dark alley.
//   2. Henchmen are hiding behind barrels, crates and corners; they lean out and shoot. Shoot them down.
//      Fallen henchmen drop ammunition and tonic.
//   3. Fight your way through to the road at the far end. The man climbs into an early motorcar and drives off.
//      The scene ends there.
class Game {
public:
    Game(const Scene& scene, ImpactSystem& impacts, Decals& decals, Audio& audio);

    static glm::vec3 playerStart() { return glm::vec3(21.0f, 1.7f, 33.0f); }
    static float playerStartYaw() { return 180.0f; }           // looking along -X, down the street

    void reset();
    void update(float dt, float time, const glm::vec3& playerPos, const glm::vec3& playerEye, Weapon& weapon);

    // the player's bullet; enemies closer than sceneDistance can be hit
    ShotResult playerShot(const glm::vec3& origin, const glm::vec3& dir, float sceneDistance);

    // everything that moves: the man, the henchmen, the car, pickups
    void draw(Shader& sceneShader, float time) const;
    void drawShadowCasters(Shader& shadowShader) const;
    void appendLights(std::vector<PointLight>& out) const;     // enemy muzzle flashes, car lamps, street lamps

    // ---- state for the HUD and camera
    float health() const { return health_ / 100.0f; }
    bool playerDead() const { return playerDead_; }
    bool ended() const { return ended_; }
    float damageFlash() const { return damageFlash_; }
    bool consumeHurt() { const bool h = hurt_; hurt_ = false; return h; }
    float deadTime() const { return deadTime_; }
    float endTime() const { return endTime_; }
    int enemiesAlive() const;
    std::string objective() const;
    std::string toast() const { return toast_; }
    float toastAlpha() const { return std::min(1.0f, toastTimer_ * 1.5f); }
    glm::vec3 figureHeadPosition() const;
    bool figureVisible() const { return true; }

private:
    enum class EnemyState { Hidden, PeekOut, Shooting, PeekBack, Dead };
    struct Enemy {
        glm::vec3 hider{0.0f};
        glm::vec2 peekDir{1.0f, 0.0f};
        glm::vec3 pos{0.0f};
        float yaw = 0.0f;
        float health = 100.0f;
        EnemyState state = EnemyState::Hidden;
        float timer = 0.0f;          // waiting time in Hidden
        float peek = 0.0f;           // 0 behind cover .. 1 fully leaned out
        int shotsLeft = 0;
        float shotTimer = 0.0f;
        float holdTimer = 0.0f;
        float phase = 0.0f;
        float stride = 0.0f;
        float fall = 0.0f;
        float flash = 10.0f;         // seconds since this man last fired
        glm::vec3 flashPos{0.0f};
        int index = 0;
    };
    enum class PickupType { Ammo, Tonic };
    struct Pickup { PickupType type; glm::vec3 pos; float phase; bool taken = false; };
    struct PickupPart { Mesh mesh; glm::vec3 tint; glm::vec3 emissive; float metallic; };
    enum class FigureState { Running, Waiting, Boarding, Seated };

    void updateFigure(float dt, const glm::vec3& playerPos);
    void updateEnemies(float dt, float time, const glm::vec3& playerPos, const glm::vec3& playerEye);
    void updatePickups(float dt, const glm::vec3& playerPos, Weapon& weapon);
    void enemyFire(Enemy& e, const glm::vec3& playerPos, const glm::vec3& playerEye);
    void damagePlayer(float amount);
    void say(const std::string& message);
    CharacterPose enemyPose(const Enemy& e) const;
    CharacterPose figurePose() const;
    void buildPickupMeshes();
    float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng_); }

    const Scene& scene_;
    ImpactSystem& impacts_;
    Decals& decals_;
    Audio& audio_;
    Character figureModel_;
    Character thugModel_;
    Car car_;

    std::vector<Enemy> enemies_;
    std::vector<Pickup> pickups_;
    std::vector<PickupPart> ammoParts_, tonicParts_;

    // the man we chase
    FigureState figureState_ = FigureState::Running;
    glm::vec3 figurePos_{0.0f};
    float figureYaw_ = 0.0f;
    float figurePhase_ = 0.0f;
    float figureSpeed_ = 0.0f;
    float figureCrouch_ = 0.0f;
    std::vector<glm::vec2> path_;
    size_t pathIndex_ = 0;
    float boardTimer_ = 0.0f;
    float engineTimer_ = 0.0f;
    float puffTimer_ = 0.0f;
    glm::vec3 boardFrom_{0.0f};

    // player
    float health_ = 100.0f;
    bool playerDead_ = false;
    bool hurt_ = false;
    float damageFlash_ = 0.0f;
    float deadTime_ = 0.0f;
    glm::vec3 playerPos_{0.0f};

    bool ended_ = false;
    float endTime_ = 0.0f;
    std::string toast_;
    float toastTimer_ = 0.0f;

    std::mt19937 rng_{99};
};
