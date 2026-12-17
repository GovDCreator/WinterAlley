#include "effects/ImpactSystem.h"

#include "render/Shader.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kTwoPi = 6.28318530718f;
}

ImpactSystem::ImpactSystem() : sparkBuffer_(kMaxSparks), smokeBuffer_(kMaxSmoke)
{
    sparks_.reserve(kMaxSparks);
    smoke_.reserve(kMaxSmoke);
    gpuSparks_.reserve(kMaxSparks);
    gpuSmoke_.reserve(kMaxSmoke);
}

glm::vec3 ImpactSystem::randomInCone(const glm::vec3& axis, float spread)
{
    const glm::vec3 a = glm::normalize(axis);
    const glm::vec3 helper = (std::fabs(a.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
    const glm::vec3 t = glm::normalize(glm::cross(a, helper));
    const glm::vec3 b = glm::cross(a, t);
    const float ang = rnd(0.0f, kTwoPi);
    const float r = spread * std::sqrt(rnd(0.0f, 1.0f));
    return glm::normalize(a + (t * std::cos(ang) + b * std::sin(ang)) * r);
}

void ImpactSystem::addSpark(const glm::vec3& pos, const glm::vec3& vel, float life, float size, float gravity, float drag)
{
    if (sparks_.size() >= kMaxSparks) return;
    Particle p;
    p.position = pos; p.velocity = vel;
    p.maxLifetime = life; p.lifetime = life;
    p.size = size; p.temperature = rnd(0.5f, 1.0f); p.seed = rnd(0.0f, 1.0f);
    p.drag = drag; p.gravity = gravity; p.growth = 0.0f;
    sparks_.push_back(p);
}

void ImpactSystem::addSmoke(const glm::vec3& pos, const glm::vec3& vel, float life, float size, float albedo, float growth, float drag, float gravity)
{
    if (smoke_.size() >= kMaxSmoke) return;
    Particle p;
    p.position = pos; p.velocity = vel;
    p.maxLifetime = life; p.lifetime = life;
    p.size = size; p.temperature = albedo; p.seed = rnd(0.0f, 1.0f);
    p.drag = drag; p.gravity = gravity; p.growth = growth;
    smoke_.push_back(p);
}

void ImpactSystem::muzzleFlash(const glm::vec3& pos, const glm::vec3& dir)
{
    const glm::vec3 d = glm::normalize(dir);

    // the flash itself: a few big round sparks that live for a few frames
    for (int i = 0; i < 3; ++i)
        addSpark(pos + d * rnd(0.0f, 0.06f), d * rnd(1.0f, 3.0f), rnd(0.05f, 0.08f), rnd(0.10f, 0.17f), 0.0f, 0.0f);

    // streaks of burning powder
    for (int i = 0; i < 16; ++i)
        addSpark(pos, randomInCone(d, 0.35f) * rnd(7.0f, 16.0f), rnd(0.07f, 0.20f), rnd(0.006f, 0.012f), 0.5f, 1.5f);

    // black-powder smoke: a thick pale cloud that billows out and hangs in the cold air
    for (int i = 0; i < 12; ++i)
        addSmoke(pos + d * rnd(0.0f, 0.08f), randomInCone(d, 0.5f) * rnd(1.5f, 4.0f),
                 rnd(3.0f, 5.5f), rnd(0.08f, 0.14f), 1.0f, 4.5f, 2.3f, -0.07f);
}

void ImpactSystem::impact(const glm::vec3& pos, const glm::vec3& normal, Surface surface)
{
    const glm::vec3 n = glm::normalize(normal);
    const glm::vec3 p = pos + n * 0.01f;

    int dust = 5, chips = 4;
    float dustAlbedo = 0.75f;
    float speedLo = 2.0f, speedHi = 5.0f;
    if (surface == Surface::Metal) { dust = 2; chips = 24; dustAlbedo = 0.5f; speedLo = 3.0f; speedHi = 8.0f; }
    else if (surface == Surface::Wood) { dust = 5; chips = 2; dustAlbedo = 0.55f; }
    else if (surface == Surface::Cobble) { dust = 5; chips = 7; }

    for (int i = 0; i < chips; ++i)
        addSpark(p, randomInCone(n, 0.9f) * rnd(speedLo, speedHi), rnd(0.25f, 0.7f), rnd(0.005f, 0.011f), 9.0f, 0.6f);

    for (int i = 0; i < dust; ++i)
        addSmoke(p, randomInCone(n, 0.7f) * rnd(0.3f, 1.0f), rnd(0.8f, 1.5f), rnd(0.05f, 0.09f), dustAlbedo, 3.0f, 2.6f, -0.05f);
}

void ImpactSystem::puff(const glm::vec3& position, const glm::vec3& velocity, float size, float life, float albedo)
{
    addSmoke(position, velocity, life, size, albedo, 4.0f, 1.2f, -0.12f);
}

void ImpactSystem::clear()
{
    sparks_.clear();
    smoke_.clear();
}

void ImpactSystem::step(std::vector<Particle>& pool, float dt) const
{
    for (size_t i = 0; i < pool.size();) {
        Particle& p = pool[i];
        p.lifetime -= dt;
        if (p.lifetime <= 0.0f) {
            p = pool.back();
            pool.pop_back();
            continue;
        }
        p.velocity.y -= p.gravity * dt;
        p.velocity *= std::exp(-p.drag * dt);
        p.position += p.velocity * dt;
        if (p.position.y < 0.0f && p.gravity > 1.0f) {          // sparks bounce off the road, losing energy
            p.position.y = 0.0f;
            p.velocity.y = -p.velocity.y * 0.35f;
            p.velocity.x *= 0.6f;
            p.velocity.z *= 0.6f;
        }
        ++i;
    }
}

void ImpactSystem::fill(const std::vector<Particle>& pool, std::vector<ParticleGPU>& out) const
{
    out.clear();
    for (const Particle& p : pool) {
        const float life = 1.0f - p.lifetime / p.maxLifetime;
        ParticleGPU g;
        g.posSize = glm::vec4(p.position, p.size * (1.0f + p.growth * life));
        g.data = glm::vec4(life, p.temperature, p.seed * kTwoPi, p.seed);
        out.push_back(g);
    }
}

void ImpactSystem::update(float dt)
{
    step(sparks_, dt);
    step(smoke_, dt);
    fill(sparks_, gpuSparks_);
    fill(smoke_, gpuSmoke_);
}

void ImpactSystem::render(Shader& shader)
{
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader.setInt("uKind", 2);
    smokeBuffer_.draw(gpuSmoke_);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    shader.setInt("uKind", 3);
    sparkBuffer_.draw(gpuSparks_);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
