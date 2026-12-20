#pragma once

#include "mew/core/Types.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera3D {
public:
    Camera3D();

    void setPerspective(f32 fov, f32 aspect, f32 nearPlane, f32 farPlane);
    void setPosition(const glm::vec3& position);
    void setTarget(const glm::vec3& target);

    const glm::mat4& viewProjection() const;

private:
    glm::vec3 _position;
    glm::vec3 _target;
    glm::vec3 _up;
    f32 _fov;
    f32 _aspect;
    f32 _near;
    f32 _far;
    mutable glm::mat4 _viewProjection;
    mutable bool _dirty;
};