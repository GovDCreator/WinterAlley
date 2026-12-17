#pragma once
#include "render/Mesh.h"

#include <glm/glm.hpp>

#include <vector>

class Shader;

struct CharacterStyle {
    glm::vec3 coat{0.1f}, trousers{0.05f}, skin{0.3f, 0.2f, 0.15f}, hat{0.05f}, shoes{0.02f};
    bool topHat = false;
    bool cap = false;
    bool cane = false;
    bool gun = false;
    float coatLength = 0.62f;       // how far the coat skirt hangs below the waist
    bool silhouette = false;        // paint everything black: the "shadow figure"
};

struct CharacterPose {
    glm::mat4 root{1.0f};           // feet position and facing (the model faces -Z)
    float phase = 0.0f;             // walk cycle phase (radians)
    float stride = 0.0f;            // 0 standing .. 1 running
    float aim = 0.0f;               // 0 arm hanging .. 1 gun arm raised forwards
    float crouch = 0.0f;            // 0 standing .. 1 crouched behind cover
};

// A person built from boxes, cylinders and spheres with a simple skeleton: body, two legs, two arms.
class Character {
public:
    explicit Character(const CharacterStyle& style);

    void draw(Shader& sceneShader, const CharacterPose& pose) const;
    void drawShadow(Shader& shadowShader, const CharacterPose& pose) const;

private:
    enum Bone { Body, LegL, LegR, ArmL, ArmR };
    struct Part {
        Mesh mesh;
        glm::vec3 tint{1.0f};
        float roughness = 0.8f;
        float metallic = 0.0f;
        Bone bone = Body;
    };

    void add(const MeshData& data, const glm::vec3& tint, float roughness, float metallic, Bone bone);
    glm::mat4 boneMatrix(Bone bone, const CharacterPose& pose) const;

    std::vector<Part> parts_;
};
