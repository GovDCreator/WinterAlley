#pragma once
#include <glm/glm.hpp>

#include <cmath>

struct PointLight {
    glm::vec3 position{0.0f};
    glm::vec3 color{1.0f};
    float intensity = 10.0f;
    float range = 22.0f;

    glm::vec3 radiance() const { return color * intensity; }
};

// Fire flicker:  I(t) = I0 + A*sin(w t) + N(t)
// (A second, faster harmonic and smooth noise make it look organic.)
// evaluate() returns a multiplier around 1.0 that is applied to the barrel light and the embers.
class FireFlicker {
public:
    float base = 1.0f;          // I0
    float amplitude = 0.16f;    // A
    float omega = 9.0f;         // w (rad/s)
    float noiseAmount = 0.14f;  // size of N(t)

    float evaluate(float t) const
    {
        const float s = 0.6f * std::sin(omega * t) + 0.4f * std::sin(2.7f * omega * t + 1.3f);
        const float n = valueNoise(t * 11.0f) * 2.0f - 1.0f;
        float v = base + amplitude * s + noiseAmount * n;
        return v < 0.35f ? 0.35f : v;
    }

private:
    static float hash(int n)
    {
        unsigned x = static_cast<unsigned>(n) * 747796405u + 2891336453u;
        x = ((x >> ((x >> 28u) + 4u)) ^ x) * 277803737u;
        x = (x >> 22u) ^ x;
        return static_cast<float>(x & 0xFFFFu) / 65535.0f;
    }
    static float valueNoise(float x)
    {
        const int i = static_cast<int>(std::floor(x));
        float f = x - static_cast<float>(i);
        f = f * f * (3.0f - 2.0f * f);
        return hash(i) * (1.0f - f) + hash(i + 1) * f;
    }
};
