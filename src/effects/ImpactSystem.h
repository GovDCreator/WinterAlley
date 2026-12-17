#pragma once
#include "effects/ParticleBuffer.h"
#include "scene/Scene.h"

#include <glm/glm.hpp>

#include <random>
#include <vector>

class Shader;

// Short-lived particles for gunfire:
//   muzzle flash  - a bright, very short burst plus forward streaks of sparks
//   powder smoke  - thick pale puffs (Victorian revolvers fired black powder), lit only by real lights
//   impacts       - brick/stone dust, metal sparks, wood chips
// Drawn with the fire shader (kinds: 2 = smoke, 3 = spark).
class ImpactSystem {
public:
    ImpactSystem();

    void update(float dt);
    void render(Shader& fireShader);

    void muzzleFlash(const glm::vec3& position, const glm::vec3& direction);
    void impact(const glm::vec3& position, const glm::vec3& normal, Surface surface);
    // one drifting puff of smoke (engine exhaust, ...); albedo 0 = dark, 1 = pale
    void puff(const glm::vec3& position, const glm::vec3& velocity, float size, float life, float albedo);
    void clear();

private:
    struct Particle {
        glm::vec3 position, velocity;
        float lifetime, maxLifetime;
        float size, temperature, seed;
        float drag;        // velocity loss per second (exponential)
        float gravity;     // downward acceleration (negative = rises)
        float growth;      // radius = size * (1 + growth * age01)
    };

    void addSpark(const glm::vec3& pos, const glm::vec3& vel, float life, float size, float gravity, float drag);
    void addSmoke(const glm::vec3& pos, const glm::vec3& vel, float life, float size, float albedo, float growth, float drag, float gravity);
    void step(std::vector<Particle>& pool, float dt) const;
    void fill(const std::vector<Particle>& pool, std::vector<ParticleGPU>& out) const;
    glm::vec3 randomInCone(const glm::vec3& axis, float spread);
    float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng_); }

    static constexpr size_t kMaxSparks = 256;
    static constexpr size_t kMaxSmoke = 256;

    std::vector<Particle> sparks_, smoke_;
    std::vector<ParticleGPU> gpuSparks_, gpuSmoke_;
    ParticleBuffer sparkBuffer_, smokeBuffer_;
    std::mt19937 rng_{4242};
};
