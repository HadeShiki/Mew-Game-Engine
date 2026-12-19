#include "mew/ecs/ECS.h"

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

    u32 index = static_cast<u32>(_entities.size());
    _entities.push_back(id);
    _components.emplace_back();
    _entityIndex.emplace(id, index);
    return id;
}

void ECS::destroyEntity(Entity entity) {
    auto it = _entityIndex.find(entity);
    if (it == _entityIndex.end()) {
        return;
    }

    u32 index = it->second;
    Entity last = _entities.back();

    _entities[index] = last;
    _entityIndex[last] = index;
    _entities.pop_back();

    _components[index] = _components.back();
    _components.pop_back();

    _entityIndex.erase(entity);
    _free.push_back(entity);
}

bool ECS::alive(Entity entity) const {
    return _entityIndex.find(entity) != _entityIndex.end();
}

Transform2D& ECS::addTransform(Entity entity) {
    auto it = _entityIndex.find(entity);
    if (it != _entityIndex.end()) {
        return _components[it->second];
    }

    u32 index = static_cast<u32>(_entities.size());
    _entities.push_back(entity);
    _components.emplace_back();
    _entityIndex.emplace(entity, index);
    return _components[index];
}

Transform2D& ECS::getTransform(Entity entity) {
    return _components[_entityIndex.at(entity)];
}

bool ECS::hasTransform(Entity entity) const {
    return _entityIndex.find(entity) != _entityIndex.end();
}

void ECS::setParent(Entity entity, Entity parent) {
    auto& t = getTransform(entity);
    t.parent = parent;
    t.dirty = true;
}

void ECS::updateTransforms() {
    for (Entity id : _entities) {
        computeWorldMatrix(id);
    }
}

void ECS::computeWorldMatrix(Entity entity) {
    auto& t = _components[_entityIndex.at(entity)];
    if (!t.dirty) {
        return;
    }

    glm::mat4 local = glm::translate(glm::mat4(1.0f), glm::vec3(t.position, 0.0f));
    local = glm::rotate(local, t.rotation, glm::vec3(0.0f, 0.0f, 1.0f));
    local = glm::scale(local, glm::vec3(t.scale, 1.0f));
    t.localMatrix = local;

    if (t.parent != NULL_ENTITY) {
        auto pit = _entityIndex.find(t.parent);
        if (pit != _entityIndex.end()) {
            computeWorldMatrix(t.parent);
            t.worldMatrix = _components[pit->second].worldMatrix * local;
        } else {
            t.worldMatrix = local;
        }
    } else {
        t.worldMatrix = local;
    }

    t.dirty = false;
}
