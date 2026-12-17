#include "game/Character.h"

#include "render/MeshBuild.h"
#include "render/Shader.h"

#include <cmath>
#include <utility>

using glm::mat4;
using glm::vec3;

Character::Character(const CharacterStyle& st)
{
    using namespace meshbuild;
    const vec3 black(0.004f);
    auto C = [&](const vec3& c) { return st.silhouette ? black : c; };

    // ---- legs (meshes hang down from the hip joint)
    for (int side = -1; side <= 1; side += 2) {
        const Bone bone = (side < 0) ? LegL : LegR;
        MeshData trousers;
        box(trousers, vec3(0.0f, -0.45f, 0.0f), vec3(0.15f, 0.90f, 0.17f));
        add(trousers, C(st.trousers), 0.9f, 0.0f, bone);
        MeshData shoe;
        box(shoe, vec3(0.0f, -0.875f, -0.045f), vec3(0.16f, 0.075f, 0.29f));
        add(shoe, C(st.shoes), 0.5f, 0.0f, bone);
    }

    // ---- coat, torso, head, hat
    {
        MeshData coat;
        const float L = st.coatLength;
        coat.addCylinder(glm::scale(glm::translate(mat4(1.0f), vec3(0.0f, 1.05f - L * 0.5f, 0.0f)), vec3(0.62f, L, 0.42f)), 16, 0.72f, true);
        box(coat, vec3(0.0f, 1.22f, 0.0f), vec3(0.46f, 0.52f, 0.27f));
        box(coat, vec3(0.0f, 1.45f, 0.0f), vec3(0.54f, 0.09f, 0.27f));
        add(coat, C(st.coat), 0.9f, 0.0f, Body);
    }
    {
        MeshData head;
        cylBetween(head, vec3(0.0f, 1.48f, 0.0f), vec3(0.0f, 1.55f, 0.0f), 0.045f, 8);
        ball(head, vec3(0.0f, 1.62f, 0.0f), vec3(0.23f));
        add(head, C(st.skin), 0.7f, 0.0f, Body);
    }
    if (st.topHat) {
        MeshData hat;
        hat.addCylinder(glm::scale(glm::translate(mat4(1.0f), vec3(0.0f, 1.725f, 0.0f)), vec3(0.40f, 0.015f, 0.40f)), 16, 1.0f, true);
        hat.addCylinder(glm::scale(glm::translate(mat4(1.0f), vec3(0.0f, 1.84f, 0.0f)), vec3(0.25f, 0.22f, 0.25f)), 16, 1.0f, true);
        add(hat, C(st.hat), 0.4f, 0.0f, Body);
    } else if (st.cap) {
        MeshData hat;
        hat.addCylinder(glm::scale(glm::translate(mat4(1.0f), vec3(0.0f, 1.715f, 0.0f)), vec3(0.27f, 0.05f, 0.27f)), 14, 1.0f, true);
        box(hat, vec3(0.0f, 1.70f, -0.12f), vec3(0.16f, 0.012f, 0.09f));
        add(hat, C(st.hat), 0.9f, 0.0f, Body);
    }

    // ---- arms (meshes hang down from the shoulder joint)
    for (int side = -1; side <= 1; side += 2) {
        const Bone bone = (side < 0) ? ArmL : ArmR;
        MeshData sleeve;
        cylBetween(sleeve, vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, -0.62f, 0.0f), 0.052f, 10);
        add(sleeve, C(st.coat), 0.9f, 0.0f, bone);
        MeshData hand;
        ball(hand, vec3(0.0f, -0.66f, 0.0f), vec3(0.095f));
        add(hand, C(st.skin), 0.7f, 0.0f, bone);

        if (side > 0 && st.gun) {
            MeshData gun;
            box(gun, vec3(0.0f, -0.74f, 0.0f), vec3(0.045f, 0.18f, 0.07f));
            box(gun, vec3(0.0f, -0.67f, 0.045f), vec3(0.04f, 0.07f, 0.05f));     // grip
            add(gun, vec3(0.03f, 0.033f, 0.038f), 0.4f, 0.85f, bone);
        }
        if (side > 0 && st.cane) {
            MeshData cane;
            cylBetween(cane, vec3(0.0f, -0.60f, 0.03f), vec3(0.0f, -1.30f, -0.18f), 0.014f, 8);
            ball(cane, vec3(0.0f, -0.60f, 0.03f), vec3(0.045f));
            add(cane, C(vec3(0.06f, 0.035f, 0.02f)), 0.5f, 0.0f, bone);
        }
    }
}

void Character::add(const MeshData& data, const vec3& tint, float roughness, float metallic, Bone bone)
{
    Part p;
    p.mesh = Mesh(data);
    p.tint = tint;
    p.roughness = roughness;
    p.metallic = metallic;
    p.bone = bone;
    parts_.push_back(std::move(p));
}

mat4 Character::boneMatrix(Bone bone, const CharacterPose& pose) const
{
    const float cs = 1.0f - 0.38f * pose.crouch;                    // crouching squashes the model
    const mat4 root = glm::scale(pose.root, vec3(1.0f, cs, 1.0f));
    const float sw = std::sin(pose.phase) * pose.stride;

    switch (bone) {
    case LegL: return glm::rotate(glm::translate(root, vec3(-0.10f, 0.90f, 0.0f)), 0.95f * sw, vec3(1, 0, 0));
    case LegR: return glm::rotate(glm::translate(root, vec3( 0.10f, 0.90f, 0.0f)), -0.95f * sw, vec3(1, 0, 0));
    case ArmL: return glm::rotate(glm::translate(root, vec3(-0.27f, 1.43f, 0.0f)), -0.8f * sw, vec3(1, 0, 0));
    case ArmR: {
        const float swing = 0.8f * sw;
        const float angle = swing * (1.0f - pose.aim) + 1.5f * pose.aim;       // raised forwards when aiming
        return glm::rotate(glm::translate(root, vec3(0.27f, 1.43f, 0.0f)), angle, vec3(1, 0, 0));
    }
    default: return root;
    }
}

void Character::draw(Shader& sh, const CharacterPose& pose) const
{
    sh.setInt("uMapMode", 2);
    sh.setFloat("uUVScale", 1.0f);
    sh.setVec3("uEmissive", vec3(0.0f));
    sh.setFloat("uSnowCover", 0.0f);
    sh.setFloat("uNormalStrength", 1.0f);

    for (const Part& p : parts_) {
        sh.setVec3("uTint", p.tint);
        sh.setFloat("uRoughness", p.roughness);
        sh.setFloat("uMetallic", p.metallic);
        sh.setMat4("uModel", boneMatrix(p.bone, pose));
        p.mesh.draw();
    }
}

void Character::drawShadow(Shader& sh, const CharacterPose& pose) const
{
    for (const Part& p : parts_) {
        sh.setMat4("uModel", boneMatrix(p.bone, pose));
        p.mesh.draw();
    }
}
