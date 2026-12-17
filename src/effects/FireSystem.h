#pragma once
#include "effects/ParticleBuffer.h"

#include <glm/glm.hpp>

#include <random>
#include <vector>

class Shader;

struct FireParticle {
    glm::vec3 position;
    glm::vec3 velocity;
    float lifetime;         // seconds remaining
    float maxLifetime;
    float size;             // base radius in metres
    float temperature;      // 0..1, drives the yellow -> orange -> red colour ramp
    float seed;             // per-particle random value (noise offsets, flicker phase)
};

// Burning wood in the drum: three particle pools.
//   flames - bright additive blobs that rise, taper and cool from yellow to red
//   smoke  - dark, slow, growing puffs lit orange near the fire
//   sparks - tiny hot embers that shoot up and drift in the wind
class FireSystem {
public:
    explicit FireSystem(const glm::vec3& origin);

    void update(float dt, float time);
    // draws smoke (alpha blend), flames (additive) and sparks (additive); restores blend state afterwards
    void render(Shader& shader);

    glm::vec3 origin;
    float flameRadius = 0.16f;      // spawn radius at the top of the logs
    float flameRate = 125.0f;       // particles / second
    float smokeRate = 6.0f;
    float sparkRate = 9.0f;
    glm::vec3 wind{0.25f, 0.0f, 0.08f};

private:
    void spawnFlame();
    void spawnSmoke();
    void spawnSpark();
    void updatePool(std::vector<FireParticle>& pool, float dt, float time, int kind);
    void fillGpu(const std::vector<FireParticle>& pool, std::vector<ParticleGPU>& out, int kind) const;
    float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng_); }

    static constexpr size_t kMaxFlames = 420;
    static constexpr size_t kMaxSmoke  = 200;
    static constexpr size_t kMaxSparks = 200;

    std::vector<FireParticle> flames_, smoke_, sparks_;
    std::vector<ParticleGPU> gpuFlames_, gpuSmoke_, gpuSparks_;
    ParticleBuffer flameBuffer_, smokeBuffer_, sparkBuffer_;

    float flameAcc_ = 0.0f, smokeAcc_ = 0.0f, sparkAcc_ = 0.0f;
    std::mt19937 rng_{777};
};
