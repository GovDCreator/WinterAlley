#pragma once
#include <glm/glm.hpp>

class Shader;

// Distance + height fog parameters. The shaders turn these into
//   F = 1 - exp(-density * distance)      and      C = (1-F) * C_scene + F * C_fog
// plus analytic light scattering, so lamps and the fire glow inside the haze.
class FogSystem {
public:
    glm::vec3 color{0.018f, 0.024f, 0.035f};   // cool blue-grey ambient haze
    float density = 0.035f;
    float heightFalloff = 0.12f;               // larger = fog hugs the ground more
    float scatter = 0.045f;                     // strength of light halos in the fog

    void update(float dt);
    void applyToShader(Shader& shader) const;

    float currentDensity() const { return current_; }

private:
    float time_ = 0.0f;
    float current_ = 0.035f;
};
