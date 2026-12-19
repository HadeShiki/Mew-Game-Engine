#include "mew/ecs/ECS.h"

#include <algorithm>

ECS::ECS()
    : _nextId(1) {}

ECS::~ECS() {}

Entity ECS::createEntity() {
    Entity id;
    if (!_free.empty()) {
        id = _free.back();
        _free.pop_back();
    } else {
        id = _nextId++;
    }
    _alive.push_back(id);
    return id;
}

void ECS::destroyEntity(Entity entity) {
    _transforms.erase(entity);
    auto it = std::find(_alive.begin(), _alive.end(), entity);
    if (it != _alive.end()) {
        _alive.erase(it);
    }
    _free.push_back(entity);
}

bool ECS::alive(Entity entity) const {
    return _transforms.find(entity) != _transforms.end();
}

Transform2D& ECS::addTransform(Entity entity) {
    auto result = _transforms.emplace(entity, Transform2D{});
    if (result.second) {
        if (std::find(_alive.begin(), _alive.end(), entity) == _alive.end()) {
            _alive.push_back(entity);
        }
    }
    return result.first->second;
}

Transform2D& ECS::getTransform(Entity entity) {
    return _transforms.at(entity);
}

bool ECS::hasTransform(Entity entity) const {
    return _transforms.find(entity) != _transforms.end();
}

void ECS::setParent(Entity entity, Entity parent) {
    auto& t = _transforms.at(entity);
    t.parent = parent;
    t.dirty = true;
}

void ECS::updateTransforms() {
    for (Entity id : _alive) {
        auto it = _transforms.find(id);
        if (it != _transforms.end()) {
            computeWorldMatrix(id);
        }
    }
}

void ECS::computeWorldMatrix(Entity entity) {
    auto& t = _transforms.at(entity);
    if (!t.dirty) {
        return;
    }

    glm::mat4 local = glm::translate(glm::mat4(1.0f), glm::vec3(t.position, 0.0f));
    local = glm::rotate(local, t.rotation, glm::vec3(0.0f, 0.0f, 1.0f));
    local = glm::scale(local, glm::vec3(t.scale, 1.0f));
    t.localMatrix = local;

    if (t.parent != NULL_ENTITY) {
        auto pit = _transforms.find(t.parent);
        if (pit != _transforms.end()) {
            computeWorldMatrix(t.parent);
            t.worldMatrix = pit->second.worldMatrix * local;
        } else {
            t.worldMatrix = local;
        }
    } else {
        t.worldMatrix = local;
    }

    t.dirty = false;
}
