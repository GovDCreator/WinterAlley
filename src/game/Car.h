#pragma once
#include "render/Mesh.h"

#include <glm/glm.hpp>

#include <vector>

class Shader;

// An 1890s horseless carriage (Panhard-style): black enamel body, brass lamps and radiator, leather bench,
// tiller steering and four wooden-spoked wheels. It starts parked, then the engine starts and it drives off.
class Car {
public:
    Car();

    void reset(const glm::vec3& parkedPosition);
    void startEngine() { engine_ = true; }
    void startDriving() { driving_ = true; }
    void update(float dt, float time);

    void draw(Shader& sceneShader) const;
    void drawShadow(Shader& shadowShader) const;

    glm::vec3 position() const { return pos_; }
    glm::vec3 seatWorld() const { return toWorld(glm::vec3(0.0f, 0.22f, 0.35f)); }     // where the driver's feet are
    glm::vec3 doorWorld() const { return toWorld(glm::vec3(-1.10f, 0.0f, 0.25f)); }    // where he stands to climb in
    glm::vec3 lampWorld() const { return toWorld(glm::vec3(0.0f, 1.10f, -0.85f)); }
    glm::vec3 exhaustWorld() const { return toWorld(glm::vec3(0.30f, 0.50f, 1.35f)); }
    float yaw() const { return yaw_; }                       // the car faces -X, i.e. yaw = +90 degrees
    float speed() const { return speed_; }
    bool engineOn() const { return engine_; }
    bool driving() const { return driving_; }
    float lampGlow() const { return lampGlow_; }

private:
    enum class Group { Body, Leather, Brass, Lens, WheelWood, WheelIron };
    struct Part {
        Mesh mesh;
        glm::vec3 tint{1.0f};
        float roughness = 0.5f, metallic = 0.0f;
        Group group = Group::Body;
        int wheel = -1;                    // 0..3 for wheel parts, -1 for the chassis
    };

    void add(const MeshData& data, const glm::vec3& tint, float roughness, float metallic, Group group, int wheel = -1);
    glm::mat4 carMatrix() const;
    glm::mat4 partMatrix(const Part& p) const;
    glm::vec3 toWorld(const glm::vec3& local) const;

    std::vector<Part> parts_;
    glm::vec3 pos_{0.0f};
    float yaw_ = 1.5707963f;
    float speed_ = 0.0f;
    float wheelDist_ = 0.0f;
    float lampGlow_ = 0.0f;
    float vibration_ = 0.0f;
    bool engine_ = false, driving_ = false;
};
