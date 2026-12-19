#pragma once

#include "mew/core/Types.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <unordered_map>
#include <vector>

using Entity = u32;

const Entity NULL_ENTITY = ~0u;

struct Transform2D {
    glm::vec2 position = {0.0f, 0.0f};
    f32 rotation = 0.0f;
    glm::vec2 scale = {1.0f, 1.0f};
    Entity parent = NULL_ENTITY;
    glm::mat4 localMatrix = glm::mat4(1.0f);
    glm::mat4 worldMatrix = glm::mat4(1.0f);
    bool dirty = true;
};

class ECS {
public:
    ECS();
    ~ECS();

    Entity createEntity();
    void destroyEntity(Entity entity);
    bool alive(Entity entity) const;

    Transform2D& addTransform(Entity entity);
    Transform2D& getTransform(Entity entity);
    bool hasTransform(Entity entity) const;

    void setParent(Entity entity, Entity parent);
    void updateTransforms();

private:
    void computeWorldMatrix(Entity entity);

    std::vector<Entity> _entities;
    std::unordered_map<Entity, u32> _entityIndex;
    std::vector<Transform2D> _components;
    std::vector<Entity> _free;
    u32 _nextId;
};
