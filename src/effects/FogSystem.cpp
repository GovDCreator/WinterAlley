#include "effects/FogSystem.h"

#include "render/Shader.h"

#include <cmath>

void FogSystem::update(float dt)
{
    time_ += dt;
    // The fog slowly "breathes" so the scene never feels frozen.
    current_ = density * (1.0f + 0.07f * std::sin(time_ * 0.23f) + 0.04f * std::sin(time_ * 0.61f + 1.7f));
}

void FogSystem::applyToShader(Shader& shader) const
{
    shader.setVec3("uFogColor", color);
    shader.setFloat("uFogDensity", current_);
    shader.setFloat("uFogHeightFalloff", heightFalloff);
    shader.setFloat("uScatter", scatter);
}
