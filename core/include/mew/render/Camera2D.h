#pragma once

#include "mew/core/Types.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera2D {
public:
    Camera2D();

    void setOrtho(f32 left, f32 right, f32 bottom, f32 top);
    void setPosition(glm::vec2 position);
    void setZoom(f32 zoom);

    const glm::mat4& viewProjection() const;

private:
    glm::mat4 _projection;
    glm::vec2 _position;
    f32 _zoom;
    mutable glm::mat4 _viewProjection;
    mutable bool _dirty;
};
