#pragma once
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>

// First-person walking motion. The phase advances with the distance actually walked, so the
// steps stay in sync with the ground, stop when you stop (or hit a wall) and speed up when sprinting.
//
//   vertical bounce  : two bounces per full stride (one per foot)
//   sideways sway    : one cycle per stride (weight shifting from foot to foot)
//   head roll / pitch: small lean with the sway and a nod on every foot strike
//   breathing        : very slow rise and fall while standing still
class WalkBob {
public:
    bool  enabled = true;
    float strideLength = 1.7f;       // metres for one full left+right step cycle
    float referenceSpeed = 2.2f;     // walking speed that gives intensity 1.0
    float verticalAmp = 0.035f;      // metres
    float lateralAmp = 0.022f;       // metres
    float rollAmpDeg = 0.45f;
    float pitchAmpDeg = 0.35f;
    float breathAmp = 0.004f;        // metres
    float dampen = 1.0f;             // 1 = full effect, lower while aiming down the sights

    // speed: real horizontal speed in m/s this frame (0 when blocked). active=false while free-flying.
    void update(float dt, float speed, float time, bool active)
    {
        const bool on = enabled && active;
        const float target = on ? std::clamp(speed / referenceSpeed, 0.0f, 1.6f) : 0.0f;
        intensity_ += (target - intensity_) * (1.0f - std::exp(-7.0f * dt));      // ease in / out

        if (on && speed > 0.05f) {
            phase_ += speed * dt / strideLength * kTwoPi;
            if (phase_ > kTwoPi * 64.0f) phase_ = std::fmod(phase_, kTwoPi);
        }

        const float idle = 1.0f - std::min(intensity_, 1.0f);
        breath_ = on ? std::sin(time * 1.6f) * breathAmp * idle : 0.0f;
    }

    // eye offset in world space, relative to the physical position
    glm::vec3 offset(const glm::vec3& right) const
    {
        const float y = (verticalAmp * intensity_ * std::cos(2.0f * phase_) + breath_) * dampen;
        const float x = lateralAmp * intensity_ * std::sin(phase_) * dampen;
        return glm::vec3(0.0f, y, 0.0f) + right * x;
    }

    float rollRadians() const { return glm::radians(rollAmpDeg) * intensity_ * std::sin(phase_) * dampen; }
    float pitchOffsetDegrees() const { return pitchAmpDeg * intensity_ * std::cos(2.0f * phase_) * dampen; }

    float phase() const { return phase_; }
    float intensity() const { return intensity_; }

private:
    static constexpr float kTwoPi = 6.28318530718f;
    float phase_ = 0.0f;
    float intensity_ = 0.0f;
    float breath_ = 0.0f;
};
