#include "effects/FireSystem.h"

#include "render/Shader.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kTwoPi = 6.28318530718f;
enum Kind { FLAME = 0, SMOKE = 1, SPARK = 2 };
}

FireSystem::FireSystem(const glm::vec3& o)
    : origin(o), flameBuffer_(kMaxFlames), smokeBuffer_(kMaxSmoke), sparkBuffer_(kMaxSparks)
{
    flames_.reserve(kMaxFlames);
    smoke_.reserve(kMaxSmoke);
    sparks_.reserve(kMaxSparks);
    gpuFlames_.reserve(kMaxFlames);
    gpuSmoke_.reserve(kMaxSmoke);
    gpuSparks_.reserve(kMaxSparks);
}

// ---------------------------------------------------------------------------------------- spawning

void FireSystem::spawnFlame()
{
    if (flames_.size() >= kMaxFlames) return;
    const float a = rnd(0.0f, kTwoPi);
    const float r = flameRadius * std::sqrt(rnd(0.0f, 1.0f));

    FireParticle p;
    p.position = origin + glm::vec3(r * std::cos(a), rnd(0.0f, 0.05f), r * std::sin(a));
    p.velocity = glm::vec3(rnd(-0.2f, 0.2f), rnd(0.85f, 1.55f), rnd(-0.2f, 0.2f));
    p.maxLifetime = rnd(0.45f, 0.90f);
    p.lifetime = p.maxLifetime;
    p.size = rnd(0.09f, 0.17f);
    p.temperature = rnd(0.75f, 1.0f);
    p.seed = rnd(0.0f, 1.0f);
    flames_.push_back(p);
}

void FireSystem::spawnSmoke()
{
    if (smoke_.size() >= kMaxSmoke) return;
    const float a = rnd(0.0f, kTwoPi);
    const float r = 0.15f * std::sqrt(rnd(0.0f, 1.0f));

    FireParticle p;
    p.position = origin + glm::vec3(r * std::cos(a), rnd(0.30f, 0.50f), r * std::sin(a));
    p.velocity = glm::vec3(rnd(-0.15f, 0.15f), rnd(0.5f, 1.1f), rnd(-0.15f, 0.15f));
    p.maxLifetime = rnd(2.0f, 3.5f);
    p.lifetime = p.maxLifetime;
    p.size = rnd(0.16f, 0.28f);
    p.temperature = 0.0f;
    p.seed = rnd(0.0f, 1.0f);
    smoke_.push_back(p);
}

void FireSystem::spawnSpark()
{
    if (sparks_.size() >= kMaxSparks) return;
    const float a = rnd(0.0f, kTwoPi);
    const float r = 0.15f * std::sqrt(rnd(0.0f, 1.0f));

    FireParticle p;
    p.position = origin + glm::vec3(r * std::cos(a), rnd(0.05f, 0.2f), r * std::sin(a));
    p.velocity = glm::vec3(rnd(-0.7f, 0.7f), rnd(1.2f, 3.0f), rnd(-0.7f, 0.7f));
    p.maxLifetime = rnd(0.9f, 2.4f);
    p.lifetime = p.maxLifetime;
    p.size = rnd(0.010f, 0.022f);
    p.temperature = rnd(0.5f, 1.0f);
    p.seed = rnd(0.0f, 1.0f);
    sparks_.push_back(p);
}

// ---------------------------------------------------------------------------------------- simulation

void FireSystem::updatePool(std::vector<FireParticle>& pool, float dt, float time, int kind)
{
    for (size_t i = 0; i < pool.size();) {
        FireParticle& p = pool[i];
        p.lifetime -= dt;
        if (p.lifetime <= 0.0f) {                 // dead: swap-remove
            p = pool.back();
            pool.pop_back();
            continue;
        }

        const float phase = p.seed * 40.0f;

        if (kind == FLAME) {
            // random horizontal turbulence, flames narrowing as they rise, slowing down with age
            p.velocity.x += std::sin(time * 5.1f + phase + p.position.y * 4.0f) * 2.2f * dt;
            p.velocity.z += std::cos(time * 4.3f + phase * 0.8f + p.position.y * 3.1f) * 2.2f * dt;
            p.velocity.x -= (p.position.x - origin.x) * 2.0f * dt;
            p.velocity.z -= (p.position.z - origin.z) * 2.0f * dt;
            p.velocity.y *= 1.0f - 0.6f * dt;
            p.velocity += wind * dt * 0.5f;
        } else if (kind == SMOKE) {
            p.velocity.x += (wind.x * 0.6f + std::sin(time * 0.9f + phase) * 0.35f) * dt;
            p.velocity.z += (wind.z * 0.6f + std::cos(time * 0.7f + phase) * 0.35f) * dt;
            p.velocity.y *= 1.0f - 0.12f * dt;
        } else {  // spark
            p.velocity.x += std::sin(time * 7.0f + phase) * 1.2f * dt + wind.x * dt;
            p.velocity.z += std::cos(time * 6.0f + phase) * 1.2f * dt + wind.z * dt;
            p.velocity.y -= 1.0f * dt;            // buoyancy fades, gravity wins
        }

        p.position += p.velocity * dt;
        ++i;
    }
}

void FireSystem::update(float dt, float time)
{
    flameAcc_ += flameRate * dt;
    while (flameAcc_ >= 1.0f) { spawnFlame(); flameAcc_ -= 1.0f; }
    smokeAcc_ += smokeRate * dt;
    while (smokeAcc_ >= 1.0f) { spawnSmoke(); smokeAcc_ -= 1.0f; }
    sparkAcc_ += sparkRate * dt;
    while (sparkAcc_ >= 1.0f) { spawnSpark(); sparkAcc_ -= 1.0f; }

    updatePool(flames_, dt, time, FLAME);
    updatePool(smoke_, dt, time, SMOKE);
    updatePool(sparks_, dt, time, SPARK);

    fillGpu(flames_, gpuFlames_, FLAME);
    fillGpu(smoke_, gpuSmoke_, SMOKE);
    fillGpu(sparks_, gpuSparks_, SPARK);
}

void FireSystem::fillGpu(const std::vector<FireParticle>& pool, std::vector<ParticleGPU>& out, int kind) const
{
    out.clear();
    for (const FireParticle& p : pool) {
        const float life = 1.0f - p.lifetime / p.maxLifetime;      // 0 at birth, 1 at death

        float radius = p.size;
        if (kind == FLAME) radius *= 1.15f - 0.70f * life;         // flames shrink as they climb
        else if (kind == SMOKE) radius *= 1.0f + 1.5f * life;      // smoke billows outwards

        ParticleGPU g;
        g.posSize = glm::vec4(p.position, radius);
        g.data = glm::vec4(life, p.temperature, p.seed * kTwoPi + life * 0.6f, p.seed);
        out.push_back(g);
    }
}

// ---------------------------------------------------------------------------------------- drawing

void FireSystem::render(Shader& shader)
{
    // smoke: ordinary alpha blending
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader.setInt("uKind", 2);
    smokeBuffer_.draw(gpuSmoke_);

    // flames and sparks: additive, so overlapping particles build up a hot core
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    shader.setInt("uKind", 1);
    flameBuffer_.draw(gpuFlames_);
    shader.setInt("uKind", 3);
    sparkBuffer_.draw(gpuSparks_);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
