#include "mew/render/Camera3D.h"

Camera3D::Camera3D()
    : _position(0.0f, 0.0f, 5.0f)
    , _target(0.0f, 0.0f, 0.0f)
    , _up(0.0f, 1.0f, 0.0f)
    , _fov(45.0f)
    , _aspect(1.0f)
    , _near(0.1f)
    , _far(100.0f)
    , _dirty(true) {}

void Camera3D::setPerspective(f32 fov, f32 aspect, f32 nearPlane, f32 farPlane) {
    _fov = fov;
    _aspect = aspect;
    _near = nearPlane;
    _far = farPlane;
    _dirty = true;
}

void Camera3D::setPosition(const glm::vec3& position) {
    _position = position;
    _dirty = true;
}

void Camera3D::setTarget(const glm::vec3& target) {
    _target = target;
    _dirty = true;
}

const glm::mat4& Camera3D::viewProjection() const {
    if (_dirty) {
        glm::mat4 proj = glm::perspective(glm::radians(_fov), _aspect, _near, _far);
        glm::mat4 view = glm::lookAt(_position, _target, _up);
        _viewProjection = proj * view;
        _dirty = false;
    }
    return _viewProjection;
}