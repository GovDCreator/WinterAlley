#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

// Standard FPS camera: yaw/pitch in degrees, view matrix from lookAt.
class Camera {
public:
    glm::vec3 position{0.8f, 1.7f, 14.0f};
    float yaw   = -94.5f;     // -90 looks down -Z
    float pitch = -1.0f;
    float fov   = 62.0f;
    float sensitivity = 0.10f;

    // Walking effect (set every frame by WalkBob): the view is rendered from `eye()`,
    // while `position` stays the physical position used for movement and collision.
    glm::vec3 eyeOffset{0.0f};
    float roll = 0.0f;              // radians
    float pitchOffset = 0.0f;       // degrees

    glm::vec3 front() const
    {
        float cy = std::cos(glm::radians(yaw)), sy = std::sin(glm::radians(yaw));
        float cp = std::cos(glm::radians(pitch)), sp = std::sin(glm::radians(pitch));
        return glm::normalize(glm::vec3(cy * cp, sp, sy * cp));
    }
    // direction the rendered view really points (includes the walking nod and weapon recoil kick)
    glm::vec3 viewFront() const
    {
        const float p = std::clamp(pitch + pitchOffset, -89.0f, 89.0f);
        const float cy = std::cos(glm::radians(yaw)), sy = std::sin(glm::radians(yaw));
        const float cp = std::cos(glm::radians(p)), sp = std::sin(glm::radians(p));
        return glm::normalize(glm::vec3(cy * cp, sp, sy * cp));
    }
    glm::vec3 viewRight() const { return glm::normalize(glm::cross(viewFront(), glm::vec3(0, 1, 0))); }
    glm::vec3 viewUp() const { return glm::normalize(glm::cross(viewRight(), viewFront())); }

    glm::vec3 right() const { return glm::normalize(glm::cross(front(), glm::vec3(0, 1, 0))); }
    glm::vec3 up() const { return glm::normalize(glm::cross(right(), front())); }

    glm::vec3 eye() const { return position + eyeOffset; }

    glm::mat4 view() const
    {
        const float p = std::clamp(pitch + pitchOffset, -89.0f, 89.0f);
        const float cy = std::cos(glm::radians(yaw)), sy = std::sin(glm::radians(yaw));
        const float cp = std::cos(glm::radians(p)), sp = std::sin(glm::radians(p));
        const glm::vec3 f = glm::normalize(glm::vec3(cy * cp, sp, sy * cp));
        const glm::vec3 r = glm::normalize(glm::cross(f, glm::vec3(0, 1, 0)));
        glm::vec3 u = glm::cross(r, f);
        u = u * std::cos(roll) + r * std::sin(roll);          // tilt the head around the view direction
        return glm::lookAt(eye(), eye() + f, u);
    }
    glm::mat4 projection(float aspect) const
    {
        return glm::perspective(glm::radians(fov), aspect, 0.05f, 250.0f);
    }

    void rotate(float dx, float dy)
    {
        yaw += dx * sensitivity;
        pitch = std::clamp(pitch + dy * sensitivity, -89.0f, 89.0f);
    }
};
