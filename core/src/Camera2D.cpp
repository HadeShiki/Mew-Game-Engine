#include "mew/render/Camera2D.h"

Camera2D::Camera2D()
    : _position(0.0f)
    , _zoom(1.0f)
    , _dirty(true) {}

void Camera2D::setOrtho(f32 left, f32 right, f32 bottom, f32 top) {
    _projection = glm::ortho(left, right, bottom, top);
    _dirty = true;
}

void Camera2D::setPosition(glm::vec2 position) {
    _position = position;
    _dirty = true;
}

void Camera2D::setZoom(f32 zoom) {
    _zoom = zoom;
    _dirty = true;
}

const glm::mat4& Camera2D::viewProjection() const {
    if (_dirty) {
        glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(-_position, 0.0f));
        view = glm::scale(view, glm::vec3(_zoom, _zoom, 1.0f));
        _viewProjection = _projection * view;
        _dirty = false;
    }
    return _viewProjection;
}
