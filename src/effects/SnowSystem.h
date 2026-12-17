#pragma once
#include "effects/ParticleBuffer.h"

#include <glm/glm.hpp>

#include <random>
#include <vector>

class Shader;

struct SnowParticle {
    glm::vec3 position;
    glm::vec3 velocity;
    float size;             // radius in metres
    float rotation;
    float rotationSpeed;
    float phase;            // per-flake random phase for the wind sway
};

// Fixed-size pool of snowflakes drawn as instanced billboards.
// The simulation volume follows the camera, so flake density around the viewer is always the same.
class SnowSystem {
public:
    explicit SnowSystem(int count = 14000);

    // heatCenter / heatRadius: the burning barrel - flakes melt in it and are lifted by its updraft
    void update(float dt, float time, const glm::vec3& camPos, const glm::vec3& heatCenter);
    void render(Shader& shader);

    glm::vec3 volume{18.0f, 14.0f, 36.0f};     // width (x), height (y), depth (z) of the snow box
    glm::vec3 wind{0.35f, 0.0f, 0.12f};

private:
    void respawn(SnowParticle& p, const glm::vec3& cam, bool anywhereInHeight);
    float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng_); }

    std::vector<SnowParticle> particles_;
    std::vector<ParticleGPU> gpu_;
    ParticleBuffer buffer_;
    std::mt19937 rng_{12345};
    bool initialised_ = false;
};
