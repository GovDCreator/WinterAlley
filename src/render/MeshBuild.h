#pragma once
#include "render/Mesh.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

// Small helpers for building models (characters, car, pickups) out of boxes and cylinders.
namespace meshbuild {

inline void box(MeshData& m, const glm::vec3& c, const glm::vec3& size)
{
    m.addCube(glm::scale(glm::translate(glm::mat4(1.0f), c), size));
}

inline void boxRot(MeshData& m, const glm::vec3& c, const glm::vec3& size, const glm::vec3& axis, float angle)
{
    glm::mat4 t = glm::translate(glm::mat4(1.0f), c);
    t = glm::rotate(t, angle, axis);
    m.addCube(glm::scale(t, size));
}

// cylinder from a to b (b is the narrow end when topScale < 1)
inline void cylBetween(MeshData& m, const glm::vec3& a, const glm::vec3& b, float radius, int seg = 12, float topScale = 1.0f)
{
    const glm::vec3 d = b - a;
    const float len = glm::length(d);
    if (len < 1e-6f) return;
    const glm::vec3 dir = d / len;

    glm::mat4 t = glm::translate(glm::mat4(1.0f), (a + b) * 0.5f);
    const float dp = glm::dot(glm::vec3(0, 1, 0), dir);
    if (dp < -0.9999f)
        t = glm::rotate(t, 3.14159265f, glm::vec3(1, 0, 0));
    else if (dp < 0.9999f)
        t = glm::rotate(t, std::acos(dp), glm::normalize(glm::cross(glm::vec3(0, 1, 0), dir)));
    t = glm::scale(t, glm::vec3(radius * 2.0f, len, radius * 2.0f));
    m.addCylinder(t, seg, topScale, true);
}

inline void ball(MeshData& m, const glm::vec3& c, const glm::vec3& diameter)
{
    m.addSphere(glm::scale(glm::translate(glm::mat4(1.0f), c), diameter), 8, 12);
}

} // namespace meshbuild
