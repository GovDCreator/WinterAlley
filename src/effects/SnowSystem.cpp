#include "effects/SnowSystem.h"

#include "render/Shader.h"

#include <cmath>

namespace {
constexpr float kTwoPi = 6.28318530718f;
}

SnowSystem::SnowSystem(int count)
    : particles_(static_cast<size_t>(count)), buffer_(static_cast<size_t>(count))
{
    gpu_.reserve(particles_.size());
}

void SnowSystem::respawn(SnowParticle& p, const glm::vec3& cam, bool anywhereInHeight)
{
    p.position.x = cam.x + rnd(-0.5f * volume.x, 0.5f * volume.x);
    p.position.z = cam.z + rnd(-0.5f * volume.z, 0.5f * volume.z);
    p.position.y = anywhereInHeight ? rnd(0.0f, volume.y) : volume.y * rnd(0.92f, 1.0f);

    const float r = rnd(0.0f, 1.0f);
    p.size = 0.012f + 0.030f * r * r;                       // mostly small flakes, a few big ones
    p.velocity = glm::vec3(rnd(-0.10f, 0.10f), -(0.55f + 0.90f * std::sqrt(r)), rnd(-0.10f, 0.10f));
    p.rotation = rnd(0.0f, kTwoPi);
    p.rotationSpeed = rnd(-1.5f, 1.5f);
    p.phase = rnd(0.0f, kTwoPi);
}

void SnowSystem::update(float dt, float time, const glm::vec3& camPos, const glm::vec3& heatCenter)
{
    if (!initialised_) {
        for (SnowParticle& p : particles_) respawn(p, camPos, true);
        initialised_ = true;
    }

    gpu_.clear();

    for (SnowParticle& p : particles_) {
        // wind plus a slow lateral sway that is different for every flake
        glm::vec3 v = p.velocity + wind;
        v.x += 0.30f * std::sin(time * 0.7f + p.phase);
        v.z += 0.25f * std::cos(time * 0.55f + p.phase * 1.3f);

        // warm air rising from the barrel carries flakes upwards
        const float hx = p.position.x - heatCenter.x;
        const float hz = p.position.z - heatCenter.z;
        const float heatDist = std::sqrt(hx * hx + hz * hz);
        if (heatDist < 0.9f && p.position.y > 0.8f && p.position.y < 3.5f)
            v.y += 1.1f * (1.0f - heatDist / 0.9f);

        p.position += v * dt;
        p.rotation += p.rotationSpeed * dt;

        // falls into the burning drum: melts
        if (heatDist < 0.28f && p.position.y < 0.9f && p.position.y > 0.4f) {
            respawn(p, camPos, false);
            continue;
        }
        // reached the ground: respawn above the scene
        if (p.position.y < 0.0f) {
            respawn(p, camPos, false);
            continue;
        }

        // keep the snow box centred on the camera
        float rx = p.position.x - camPos.x;
        rx -= volume.x * std::floor(rx / volume.x + 0.5f);
        p.position.x = camPos.x + rx;
        float rz = p.position.z - camPos.z;
        rz -= volume.z * std::floor(rz / volume.z + 0.5f);
        p.position.z = camPos.z + rz;

        ParticleGPU g;
        g.posSize = glm::vec4(p.position, p.size);
        g.data = glm::vec4(0.0f, 0.0f, p.rotation, p.phase);
        gpu_.push_back(g);
    }
}

void SnowSystem::render(Shader& shader)
{
    shader.setInt("uKind", 0);
    buffer_.draw(gpu_);
}
