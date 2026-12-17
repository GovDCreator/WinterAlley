#include "game/Car.h"

#include "render/MeshBuild.h"
#include "render/Shader.h"

#include <algorithm>
#include <cmath>
#include <utility>

using glm::mat4;
using glm::vec3;

namespace {
constexpr float kPi = 3.14159265358979f;
const float kWheelRadius[4] = {0.38f, 0.38f, 0.50f, 0.50f};         // front pair is smaller
const vec3 kWheelPos[4] = {vec3(-0.62f, 0.38f, -0.90f), vec3(0.62f, 0.38f, -0.90f),
                           vec3(-0.62f, 0.50f, 0.75f),  vec3(0.62f, 0.50f, 0.75f)};

// wheel in the YZ plane (axle along X): wooden spokes + felloe, or the iron tyre
MeshData wheelWood(float R)
{
    using namespace meshbuild;
    MeshData m;
    cylBetween(m, vec3(-0.06f, 0, 0), vec3(0.06f, 0, 0), 0.07f, 12);                 // hub
    for (int k = 0; k < 12; ++k) {                                                    // spokes
        const float a = 2.0f * kPi * static_cast<float>(k) / 12.0f;
        const float Rs = 0.9f * R;
        boxRot(m, vec3(0.0f, 0.5f * Rs * std::cos(a), 0.5f * Rs * std::sin(a)), vec3(0.045f, 0.035f, Rs), vec3(1, 0, 0), a - kPi * 0.5f);
    }
    const int N = 20;
    const float r = R - 0.03f;
    for (int k = 0; k < N; ++k) {                                                     // felloe (wooden rim)
        const float a = 2.0f * kPi * static_cast<float>(k) / static_cast<float>(N);
        boxRot(m, vec3(0.0f, r * std::cos(a), r * std::sin(a)), vec3(0.07f, 0.04f, 2.0f * kPi * r / N * 1.1f), vec3(1, 0, 0), a);
    }
    return m;
}

MeshData wheelIron(float R)
{
    using namespace meshbuild;
    MeshData m;
    const int N = 20;
    for (int k = 0; k < N; ++k) {
        const float a = 2.0f * kPi * static_cast<float>(k) / static_cast<float>(N);
        boxRot(m, vec3(0.0f, R * std::cos(a), R * std::sin(a)), vec3(0.06f, 0.025f, 2.0f * kPi * R / N * 1.1f), vec3(1, 0, 0), a);
    }
    return m;
}
} // namespace

Car::Car()
{
    using namespace meshbuild;

    // ---- black enamel body
    {
        MeshData m;
        box(m, vec3(0.0f, 0.55f, 0.05f), vec3(1.0f, 0.12f, 2.5f));                       // chassis floor
        box(m, vec3(0.0f, 0.78f, -0.95f), vec3(0.8f, 0.34f, 0.8f));                      // bonnet
        box(m, vec3(0.5f, 0.84f, 0.2f), vec3(0.06f, 0.38f, 1.2f));                       // tub sides
        box(m, vec3(-0.5f, 0.84f, 0.2f), vec3(0.06f, 0.38f, 1.2f));
        box(m, vec3(0.0f, 0.88f, 0.85f), vec3(1.06f, 0.45f, 0.07f));                     // tub back
        box(m, vec3(0.0f, 0.92f, -0.45f), vec3(1.06f, 0.30f, 0.08f));                    // dashboard
        for (float x : {-0.70f, 0.70f}) {
            box(m, vec3(x, 0.86f, -0.90f), vec3(0.16f, 0.035f, 0.75f));                  // front mudguards
            box(m, vec3(x, 1.08f, 0.75f), vec3(0.18f, 0.04f, 0.95f));                    // rear mudguards
            box(m, vec3(x, 0.52f, 0.0f), vec3(0.20f, 0.04f, 1.6f));                      // running boards
        }
        cylBetween(m, vec3(-0.62f, 0.38f, -0.90f), vec3(0.62f, 0.38f, -0.90f), 0.03f, 8);   // axles
        cylBetween(m, vec3(-0.62f, 0.50f, 0.75f), vec3(0.62f, 0.50f, 0.75f), 0.03f, 8);
        add(m, vec3(0.012f, 0.012f, 0.014f), 0.30f, 0.30f, Group::Body);
    }
    // ---- leather bench
    {
        MeshData m;
        box(m, vec3(0.0f, 0.98f, 0.35f), vec3(0.95f, 0.10f, 0.55f));
        boxRot(m, vec3(0.0f, 1.25f, 0.68f), vec3(0.95f, 0.50f, 0.09f), vec3(1, 0, 0), 0.2f);
        add(m, vec3(0.07f, 0.035f, 0.018f), 0.60f, 0.0f, Group::Leather);
    }
    // ---- brass: radiator, lamp housings, tiller
    {
        MeshData m;
        box(m, vec3(0.0f, 0.80f, -1.40f), vec3(0.62f, 0.34f, 0.03f));
        for (float x : {-0.48f, 0.48f}) box(m, vec3(x, 1.12f, -0.52f), vec3(0.16f, 0.18f, 0.20f));
        cylBetween(m, vec3(0.0f, 0.62f, -0.45f), vec3(0.0f, 1.28f, -0.12f), 0.014f, 8);
        box(m, vec3(0.0f, 1.29f, -0.11f), vec3(0.16f, 0.03f, 0.03f));
        add(m, vec3(0.35f, 0.22f, 0.06f), 0.30f, 0.90f, Group::Brass);
    }
    // ---- lamp lenses (glow when the engine runs)
    {
        MeshData m;
        for (float x : {-0.48f, 0.48f}) box(m, vec3(x, 1.12f, -0.635f), vec3(0.13f, 0.14f, 0.02f));
        add(m, vec3(0.05f), 0.15f, 0.0f, Group::Lens);
    }
    // ---- wheels
    for (int i = 0; i < 4; ++i) {
        add(wheelWood(kWheelRadius[i]), vec3(0.20f, 0.12f, 0.06f), 0.70f, 0.0f, Group::WheelWood, i);
        add(wheelIron(kWheelRadius[i]), vec3(0.02f, 0.02f, 0.02f), 0.60f, 0.6f, Group::WheelIron, i);
    }
}

void Car::add(const MeshData& data, const vec3& tint, float roughness, float metallic, Group group, int wheel)
{
    Part p;
    p.mesh = Mesh(data);
    p.tint = tint;
    p.roughness = roughness;
    p.metallic = metallic;
    p.group = group;
    p.wheel = wheel;
    parts_.push_back(std::move(p));
}

void Car::reset(const vec3& parkedPosition)
{
    pos_ = parkedPosition;
    speed_ = 0.0f;
    wheelDist_ = 0.0f;
    lampGlow_ = 0.0f;
    engine_ = false;
    driving_ = false;
}

void Car::update(float dt, float time)
{
    if (driving_) {
        speed_ = std::min(11.0f, speed_ + 2.5f * dt);
        pos_.x -= speed_ * dt;                         // the car faces -X
        wheelDist_ += speed_ * dt;
    }
    const float glowTarget = engine_ ? 1.0f : 0.0f;
    lampGlow_ += (glowTarget - lampGlow_) * (1.0f - std::exp(-3.0f * dt));
    vibration_ = engine_ ? 0.004f * std::sin(time * 55.0f) * (driving_ ? 0.6f : 1.0f) : 0.0f;
}

mat4 Car::carMatrix() const
{
    mat4 m = glm::translate(mat4(1.0f), pos_ + vec3(0.0f, vibration_, 0.0f));
    return glm::rotate(m, yaw_, vec3(0, 1, 0));
}

vec3 Car::toWorld(const vec3& local) const
{
    return vec3(glm::translate(mat4(1.0f), pos_) * glm::rotate(mat4(1.0f), yaw_, vec3(0, 1, 0)) * glm::vec4(local, 1.0f));
}

mat4 Car::partMatrix(const Part& p) const
{
    mat4 m = carMatrix();
    if (p.wheel >= 0) {
        m = glm::translate(m, kWheelPos[p.wheel]);
        m = glm::rotate(m, -wheelDist_ / kWheelRadius[p.wheel], vec3(1, 0, 0));      // rolling forwards (-Z)
    }
    return m;
}

void Car::draw(Shader& sh) const
{
    sh.setInt("uMapMode", 2);
    sh.setFloat("uUVScale", 1.0f);
    sh.setFloat("uSnowCover", 0.0f);
    sh.setFloat("uNormalStrength", 1.0f);

    for (const Part& p : parts_) {
        sh.setVec3("uTint", p.tint);
        sh.setFloat("uRoughness", p.roughness);
        sh.setFloat("uMetallic", p.metallic);
        sh.setVec3("uEmissive", p.group == Group::Lens ? vec3(1.0f, 0.75f, 0.40f) * (5.0f * lampGlow_) : vec3(0.0f));
        sh.setMat4("uModel", partMatrix(p));
        p.mesh.draw();
    }
}

void Car::drawShadow(Shader& sh) const
{
    for (const Part& p : parts_) {
        sh.setMat4("uModel", partMatrix(p));
        p.mesh.draw();
    }
}
