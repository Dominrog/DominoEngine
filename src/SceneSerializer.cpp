#include "SceneSerializer.h"
#include "ComponentSerialization.h"
#include "EntityBuilder.h"
#include <fstream>
#include <stdexcept>

namespace {
    template<typename T>
    void saveComponent(Registry& registry, Entity entity, json& components, const char* name) {
        if (registry.has<T>(entity)) components[name] = registry.get<T>(entity);
    }

    template<typename T>
    void loadComponent(EntityBuilder& builder, const json& components, const char* name) {
        if (components.contains(name)) builder.with(components.at(name).get<T>());
    }
}

void SceneSerializer::save(Registry& registry, Entity camera, const std::filesystem::path& path) {
    json scene = {{"version", 1}, {"activeCamera", nullptr}, {"entities", json::array()}};

    for (const auto& [name, id] : registry.entities) {
        Entity entity = id;
        json components = json::object();
        saveComponent<Info>(registry, entity, components, "Info");
        saveComponent<Transform>(registry, entity, components, "Transform");
        saveComponent<Camera>(registry, entity, components, "Camera");
        saveComponent<Mesh>(registry, entity, components, "Mesh");
        saveComponent<Shader>(registry, entity, components, "Shader");
        saveComponent<Material>(registry, entity, components, "Material");
        saveComponent<Collider>(registry, entity, components, "Collider");
        saveComponent<RigidBody>(registry, entity, components, "RigidBody");
        saveComponent<Script>(registry, entity, components, "Script");

        scene["entities"].push_back({{"id", entity}, {"name", name}, {"components", components}});
        if (entity == camera) scene["activeCamera"] = name;
    }

    const std::string contents = scene.dump(2);
    auto temporary = path;
    temporary += ".tmp";
    while (std::filesystem::exists(temporary)) temporary += ".tmp";
    try {
        std::ofstream file(temporary);
        if (!file) throw std::runtime_error("Cannot open scene file for writing");
        file << contents << '\n';
        file.close();
        if (!file) throw std::runtime_error("Cannot write scene file");
        std::filesystem::rename(temporary, path);
    } catch (...) {
        std::error_code error;
        std::filesystem::remove(temporary, error);
        throw;
    }
}

Registry SceneSerializer::load(const std::filesystem::path& path, Entity& camera) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open scene file");

    json scene;
    file >> scene;
    if (scene.at("version") != 1 || !scene.at("entities").is_array())
        throw std::runtime_error("Unsupported scene format");

    Registry registry;
    Entity activeCamera = 0;
    for (const auto& entry : scene.at("entities")) {
        const auto name = entry.at("name").get<std::string>();
        if (name.empty() || registry.entities.count(name))
            throw std::runtime_error("Invalid or duplicate entity name: " + name);
        const auto& components = entry.at("components");
        if (!components.is_object()) throw std::runtime_error("Invalid components for " + name);

        EntityBuilder builder(registry, name, entry.at("id").get<Entity>());
        loadComponent<Info>(builder, components, "Info");
        loadComponent<Transform>(builder, components, "Transform");
        loadComponent<Camera>(builder, components, "Camera");
        loadComponent<Mesh>(builder, components, "Mesh");
        loadComponent<Shader>(builder, components, "Shader");
        loadComponent<Material>(builder, components, "Material");
        loadComponent<Collider>(builder, components, "Collider");
        loadComponent<RigidBody>(builder, components, "RigidBody");
        loadComponent<Script>(builder, components, "Script");

        if (scene.at("activeCamera") == name) activeCamera = builder.build();
    }

    if (!scene.at("activeCamera").is_null() &&
        (!registry.has<Camera>(activeCamera) || !registry.has<Transform>(activeCamera)))
        throw std::runtime_error("Invalid active camera");

    camera = activeCamera;
    return registry;
}
