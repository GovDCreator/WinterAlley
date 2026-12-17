#include "weapon/Weapon.h"

#include "render/Shader.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using glm::mat4;
using glm::vec3;

constexpr float kPi = 3.14159265358979f;

void box(MeshData& m, const vec3& c, const vec3& size)
{
    m.addCube(glm::scale(glm::translate(mat4(1.0f), c), size));
}

void boxRotX(MeshData& m, const vec3& c, const vec3& size, float angle)
{
    mat4 t = glm::translate(mat4(1.0f), c);
    t = glm::rotate(t, angle, vec3(1, 0, 0));
    m.addCube(glm::scale(t, size));
}

void boxRotZ(MeshData& m, const vec3& c, const vec3& size, float angle)
{
    mat4 t = glm::translate(mat4(1.0f), c);
    t = glm::rotate(t, angle, vec3(0, 0, 1));
    m.addCube(glm::scale(t, size));
}

// cylinder from a to b (b is the narrow end when topScale < 1)
void cylAxis(MeshData& m, const vec3& a, const vec3& b, float radius, int seg, float topScale = 1.0f)
{
    const vec3 d = b - a;
    const float len = glm::length(d);
    if (len < 1e-6f) return;
    const vec3 dir = d / len;

    mat4 t = glm::translate(mat4(1.0f), (a + b) * 0.5f);
    const float dp = glm::dot(vec3(0, 1, 0), dir);
    if (dp < -0.9999f)
        t = glm::rotate(t, kPi, vec3(1, 0, 0));
    else if (dp < 0.9999f)
        t = glm::rotate(t, std::acos(dp), glm::normalize(glm::cross(vec3(0, 1, 0), dir)));
    t = glm::scale(t, vec3(radius * 2.0f, len, radius * 2.0f));
    m.addCylinder(t, seg, topScale, true);
}

const vec3 kDrumAxis(0.0f, -0.014f, 0.0f);       // the cylinder turns around this line (parallel to Z)
const vec3 kHammerPivot(0.0f, 0.004f, -0.0145f);

} // namespace

Weapon::Weapon()
{
    build();
}

void Weapon::addPart(const MeshData& data, const vec3& tint, float roughness, float metallic, Role role)
{
    Part p;
    p.mesh = Mesh(data);
    p.tint = tint;
    p.roughness = roughness;
    p.metallic = metallic;
    p.role = role;
    parts_.push_back(std::move(p));
}

void Weapon::build()
{
    // ---------------------------------------------------------------- blued steel (frame, barrel, sights)
    {
        MeshData m;
        cylAxis(m, vec3(0, 0, -0.126f), vec3(0, 0, -0.335f), 0.0125f, 8);                    // octagonal barrel
        box(m, vec3(0.0f, 0.0185f, -0.065f), vec3(0.020f, 0.012f, 0.105f));                  // top strap
        box(m, vec3(0.0f, -0.0385f, -0.0575f), vec3(0.026f, 0.025f, 0.075f));                // lower frame
        box(m, vec3(0.0f, -0.012f, -0.0155f), vec3(0.027f, 0.058f, 0.020f));                 // recoil shield
        box(m, vec3(0.0f, -0.006f, -0.1265f), vec3(0.022f, 0.034f, 0.012f));                 // barrel lug
        cylAxis(m, vec3(0, -0.0265f, -0.135f), vec3(0, -0.0265f, -0.245f), 0.0055f, 8);      // loading lever
        box(m, vec3(0.0f, -0.0265f, -0.245f), vec3(0.012f, 0.014f, 0.020f));
        box(m, vec3(0.0f, -0.0145f, -0.140f), vec3(0.008f, 0.014f, 0.020f));
        cylAxis(m, vec3(0, 0.0125f, -0.328f), vec3(0, 0.0305f, -0.328f), 0.0035f, 8, 0.45f); // front sight
        box(m, vec3(-0.0045f, 0.0275f, -0.0185f), vec3(0.004f, 0.006f, 0.005f));              // rear sight notch
        box(m, vec3( 0.0045f, 0.0275f, -0.0185f), vec3(0.004f, 0.006f, 0.005f));
        boxRotX(m, vec3(0.0f, -0.045f, -0.040f), vec3(0.004f, 0.016f, 0.004f), -0.3f);        // trigger
        addPart(m, vec3(0.035f, 0.040f, 0.045f), 0.38f, 0.85f, Role::Static);
    }
    // ---------------------------------------------------------------- the revolving cylinder
    {
        MeshData m;
        cylAxis(m, vec3(0, -0.014f, -0.118f), vec3(0, -0.014f, -0.075f), 0.0215f, 20);
        addPart(m, vec3(0.050f, 0.055f, 0.060f), 0.35f, 0.85f, Role::Drum);

        MeshData notches;                                                                      // bolt-stop notches: show the spin
        for (int k = 0; k < 6; ++k) {
            const float a = static_cast<float>(k) * kPi / 3.0f + kPi / 6.0f;
            const vec3 c(0.0215f * std::sin(a), -0.014f + 0.0215f * std::cos(a), -0.0855f);
            boxRotZ(notches, c, vec3(0.004f, 0.005f, 0.012f), -a);
        }
        addPart(notches, vec3(0.004f, 0.004f, 0.004f), 0.6f, 0.0f, Role::Drum);
    }
    // ---------------------------------------------------------------- hammer
    {
        MeshData m;
        box(m, vec3(0.0f, 0.0195f, -0.0105f), vec3(0.006f, 0.020f, 0.012f));
        boxRotX(m, vec3(0.0f, 0.0285f, -0.0045f), vec3(0.006f, 0.008f, 0.014f), 0.5f);          // spur
        addPart(m, vec3(0.040f, 0.045f, 0.050f), 0.40f, 0.8f, Role::Hammer);
    }
    // ---------------------------------------------------------------- brass trigger guard and butt cap
    {
        MeshData m;
        box(m, vec3(0.0f, -0.058f, -0.052f), vec3(0.006f, 0.004f, 0.060f));
        box(m, vec3(0.0f, -0.050f, -0.082f), vec3(0.006f, 0.020f, 0.004f));
        box(m, vec3(0.0f, -0.050f, -0.022f), vec3(0.006f, 0.020f, 0.004f));
        boxRotX(m, vec3(0.0f, -0.121f, 0.009f), vec3(0.030f, 0.004f, 0.040f), -0.3f);
        addPart(m, vec3(0.32f, 0.20f, 0.05f), 0.30f, 0.90f, Role::Static);
    }
    // ---------------------------------------------------------------- walnut grip
    {
        MeshData m;
        boxRotX(m, vec3(0.0f, -0.078f, -0.004f), vec3(0.029f, 0.090f, 0.038f), -0.30f);
        addPart(m, vec3(0.090f, 0.045f, 0.020f), 0.50f, 0.0f, Role::Static);
    }
    // ---------------------------------------------------------------- dark wool sleeve
    {
        MeshData m;
        cylAxis(m, vec3(0.012f, -0.100f, 0.045f), vec3(0.075f, -0.205f, 0.300f), 0.036f, 12);
        addPart(m, vec3(0.025f, 0.022f, 0.022f), 0.95f, 0.0f, Role::Static);
    }
    // ---------------------------------------------------------------- leather glove
    {
        MeshData m;
        box(m, vec3(0.012f, -0.075f, 0.028f), vec3(0.034f, 0.060f, 0.032f));                       // palm
        for (float y : {-0.066f, -0.083f, -0.100f})                                                  // fingers wrapped round the grip
            cylAxis(m, vec3(-0.012f, y, -0.027f), vec3(0.018f, y, -0.027f), 0.0085f, 8);
        cylAxis(m, vec3(0.014f, -0.050f, -0.030f), vec3(0.004f, -0.047f, -0.044f), 0.0075f, 8);     // trigger finger
        cylAxis(m, vec3(-0.016f, -0.045f, 0.020f), vec3(-0.010f, -0.020f, -0.005f), 0.0085f, 8);    // thumb
        addPart(m, vec3(0.070f, 0.045f, 0.030f), 0.70f, 0.0f, Role::Static);
    }
}

// ------------------------------------------------------------------------------------------ logic

WeaponEvents Weapon::update(float dt, float time, const WeaponInput& in)
{
    WeaponEvents ev;

    sinceShot_ += dt;
    cooldown_ = std::max(0.0f, cooldown_ - dt);

    // aiming (not possible while reloading)
    const float aimTarget = (in.aimHeld && !reloading_) ? 1.0f : 0.0f;
    aim_ += (aimTarget - aim_) * (1.0f - std::exp(-10.0f * dt));

    // reloading
    if (in.reloadPressed && canReload()) {
        reloading_ = true;
        reloadT_ = 0.0f;
    }
    if (reloading_) {
        reloadT_ += dt;
        drumAngle_ += dt * 9.0f;
        drumTarget_ = drumAngle_;
        if (reloadT_ >= kReloadTime) {
            reloading_ = false;
            const int take = std::min(kMaxAmmo - ammo_, reserve_);       // load rounds from the pouch
            ammo_ += take;
            reserve_ -= take;
            hammerAngle_ = 0.35f;
        }
    }

    // trigger
    if (in.firePressed && !reloading_ && cooldown_ <= 0.0f) {
        if (ammo_ > 0) {
            --ammo_;
            ev.fired = true;
            cooldown_ = 0.34f;
            kick_ = 1.0f;
            sinceShot_ = 0.0f;
            hammerAngle_ = -0.28f;
            hammerDelay_ = 0.18f;
            drumTarget_ += kPi / 3.0f;
        } else {
            ev.dryFire = true;
            if (reserve_ > 0) {                                           // empty click: start reloading automatically
                reloading_ = true;
                reloadT_ = 0.0f;
            }
            cooldown_ = 0.25f;
            kick_ = std::max(kick_, 0.12f);
            hammerAngle_ = -0.28f;
            hammerDelay_ = 0.15f;
        }
    }

    // animation state
    kick_ *= std::exp(-9.0f * dt);
    if (!reloading_) drumAngle_ += (drumTarget_ - drumAngle_) * (1.0f - std::exp(-16.0f * dt));
    if (hammerDelay_ > 0.0f) hammerDelay_ -= dt;
    else hammerAngle_ += (0.35f - hammerAngle_) * (1.0f - std::exp(-12.0f * dt));

    // the gun lags behind quick mouse movement
    lag_ = lag_ * std::exp(-7.0f * dt) - in.mouseDelta * 0.00045f;
    lag_.x = std::clamp(lag_.x, -0.05f, 0.05f);
    lag_.y = std::clamp(lag_.y, -0.05f, 0.05f);

    // walking sway and breathing (both calmer while aiming)
    const float calm = 1.0f - 0.75f * aim_;
    sway_ = vec3(0.010f * in.walkIntensity * std::sin(in.walkPhase) * calm,
                 0.008f * in.walkIntensity * std::cos(2.0f * in.walkPhase) * calm, 0.0f);
    sway_.y += 0.0012f * std::sin(time * 1.7f) * (1.0f - 0.8f * aim_);
    sway_.x += 0.0007f * std::sin(time * 1.1f) * (1.0f - 0.8f * aim_);

    return ev;
}

void Weapon::reset()
{
    aim_ = 0.0f; kick_ = 0.0f; cooldown_ = 0.0f; sinceShot_ = 10.0f;
    ammo_ = kMaxAmmo; reserve_ = kStartReserve;
    reloading_ = false; reloadT_ = 0.0f;
    drumAngle_ = drumTarget_ = 0.0f;
    hammerAngle_ = 0.35f; hammerDelay_ = 0.0f;
    lag_ = glm::vec2(0.0f);
}

float Weapon::cameraKickDegrees() const
{
    return 2.6f * kick_ * (1.0f - 0.4f * aim_);
}

float Weapon::spreadDegrees(float moveSpeed) const
{
    const float moving = std::min(moveSpeed / 2.2f, 1.5f);
    return (1.2f * (1.0f - aim_) + 0.12f * aim_) + 0.9f * moving * (1.0f - 0.7f * aim_) + 0.8f * kick_;
}

glm::mat4 Weapon::localTransform() const
{
    const float ease = aim_ * aim_ * (3.0f - 2.0f * aim_);

    const vec3 hipPos(0.135f, -0.150f, -0.285f);
    const vec3 adsPos(0.000f, -0.0305f, -0.300f);      // front sight tip and rear notch sit on the view axis
    vec3 pos = glm::mix(hipPos, adsPos, ease);

    pos += sway_;
    pos.x += lag_.x * 0.6f;
    pos.y += lag_.y * 0.6f;
    pos.z += 0.045f * kick_;

    float tilt = 0.16f * kick_ * (1.0f - 0.5f * ease) + lag_.y * 2.0f;
    float roll = 0.0f;
    if (reloading_) {                                   // lower the gun, tilt it and turn it to show the cylinder
        const float p = std::clamp(reloadT_ / kReloadTime, 0.0f, 1.0f);
        const float dip = std::sin(p * kPi);
        pos.y -= 0.10f * dip;
        pos.x -= 0.04f * dip;
        tilt += 0.40f * dip;
        roll = 0.55f * dip;
    }

    mat4 m = glm::translate(mat4(1.0f), pos);
    m = glm::rotate(m, 0.05f * (1.0f - ease) + lag_.x * 2.0f, vec3(0, 1, 0));   // hip: muzzle points slightly inwards
    m = glm::rotate(m, tilt, vec3(1, 0, 0));
    m = glm::rotate(m, roll, vec3(0, 0, 1));
    return m;
}

glm::mat4 Weapon::partMatrix(Role role) const
{
    if (role == Role::Drum) {
        mat4 m = glm::translate(mat4(1.0f), kDrumAxis);
        m = glm::rotate(m, drumAngle_, vec3(0, 0, 1));
        return glm::translate(m, -kDrumAxis);
    }
    if (role == Role::Hammer) {
        mat4 m = glm::translate(mat4(1.0f), kHammerPivot);
        m = glm::rotate(m, hammerAngle_, vec3(1, 0, 0));
        return glm::translate(m, -kHammerPivot);
    }
    return mat4(1.0f);
}

void Weapon::draw(Shader& sh, const glm::mat4& invView) const
{
    const mat4 base = invView * localTransform();

    sh.setInt("uMapMode", 2);                 // flat colours: no world-space texture that would swim over a moving gun
    sh.setFloat("uUVScale", 1.0f);
    sh.setVec3("uEmissive", vec3(0.0f));
    sh.setFloat("uSnowCover", 0.0f);
    sh.setFloat("uNormalStrength", 1.0f);

    for (const Part& p : parts_) {
        sh.setVec3("uTint", p.tint);
        sh.setFloat("uRoughness", p.roughness);
        sh.setFloat("uMetallic", p.metallic);
        sh.setMat4("uModel", base * partMatrix(p.role));
        p.mesh.draw();
    }
}
