#pragma once

#include "registry.h"
#include <utility>

class EntityBuilder {
private:
    Registry& registry;
    Entity entity;

public:
    explicit EntityBuilder(Registry& registry, const std::string& name = "Entity")
        : registry(registry),
          entity(registry.createEntity(name)) {}

    EntityBuilder(Registry& registry, const std::string& name, Entity id)
        : registry(registry), entity(registry.restoreEntity(name, id)) {}

    template<typename T>
    EntityBuilder& with(T component) {
        registry.addComponent<T>(
            entity, std::move(component)
        );

        return *this;
    }

    Entity build() const {
        return entity;
    }
};
