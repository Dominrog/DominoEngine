#include "UISystem.h"
#include "engine.h"
#include "info.h"
#include "misc/cpp/imgui_stdlib.h"
#ifdef _WIN32
#include "FileDialog.h"
#endif
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <stdexcept>

namespace {
    std::string getEntityName(const Registry& registry, Entity entity) {
        for (const auto& [name, id] : registry.entities)
            if (id == entity) return name;
        return {};
    }
}

void UISystem::clearSelection()
{
    selectedEntity = 0;
    inspectorStatus.clear();
    vertexShaderPath.clear();
    fragmentShaderPath.clear();
}

void UISystem::selectEntity(Engine& engine, Entity entity)
{
    if (entity == selectedEntity && engine.registry.exists(entity)) {
        return;
    }
    clearSelection();
    if (!engine.registry.exists(entity)) return;
    selectedEntity = entity;
    if (engine.registry.has<Shader>(selectedEntity)) {
        const auto& shader = engine.registry.get<Shader>(selectedEntity);
        vertexShaderPath = shader.shaderObj ? shader.shaderObj->vertexPath : shader.vertexPath;
        fragmentShaderPath = shader.shaderObj ? shader.shaderObj->fragmentPath : shader.fragmentPath;
    }
}

void UISystem::addComponentMenu(Engine& engine)
{
    auto& registry = engine.registry;
    Entity entity = selectedEntity;
    if (ImGui::Button("Add Component...", ImVec2(-FLT_MIN, 0))) {
        inspectorStatus.clear();
        ImGui::OpenPopup("AddComponentPopup");
    }
    if (!ImGui::BeginPopup("AddComponentPopup")) return;

    try {
        if (!registry.has<Info>(entity) && ImGui::MenuItem("Info"))
            registry.addComponent(entity, Info{getEntityName(registry, entity)});
        if (!registry.has<Transform>(entity) && ImGui::MenuItem("Transform"))
            registry.addComponent(entity, Transform{});
        if (!registry.has<Camera>(entity)) {
            bool enabled = registry.has<Transform>(entity);
            if (ImGui::MenuItem("Camera", nullptr, false, enabled)) {
                registry.addComponent(entity, Camera{});
                if (engine.camera_entity == 0) engine.camera_entity = entity;
            }
            if (!enabled && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("Requires Transform");
        }
        if (!registry.has<Mesh>(entity) && ImGui::MenuItem("Mesh"))
            registry.addComponent(entity, Mesh{});
        if (!registry.has<Material>(entity) && ImGui::MenuItem("Material"))
            registry.addComponent(entity, Material{});
        if (!registry.has<Shader>(entity) && ImGui::MenuItem("Shader")) {
            Shader shader{.vertexPath = "../shaders/objectShader.vs", .fragmentPath = "../shaders/objectShader.fs"};
            engine.render.prepare(shader);
            vertexShaderPath = shader.vertexPath;
            fragmentShaderPath = shader.fragmentPath;
            registry.addComponent(entity, std::move(shader));
        }
        if (!registry.has<Collider>(entity) && ImGui::MenuItem("Collider")) {
            registry.addComponent(entity, Collider{});
            try { engine.physics.createShape(registry, entity); }
            catch (...) {
                registry.removeComponent<Collider>(entity);
                throw;
            }
        }
        if (!registry.has<RigidBody>(entity)) {
            bool enabled = registry.has<Collider>(entity) && registry.has<Transform>(entity);
            if (ImGui::MenuItem("RigidBody", nullptr, false, enabled)) {
                registry.addComponent(entity, RigidBody{});
                try { engine.physics.createBody(registry, entity); }
                catch (...) {
                    registry.removeComponent<RigidBody>(entity);
                    throw;
                }
            }
            if (!enabled && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("Requires Transform and Collider");
        }
        if (!registry.has<Script>(entity) && ImGui::MenuItem("Script"))
            registry.addComponent(entity, Script{});
        if (registry.has<Info>(entity) && registry.has<Transform>(entity) && registry.has<Camera>(entity) &&
            registry.has<Mesh>(entity) && registry.has<Material>(entity) && registry.has<Shader>(entity) && registry.has<Collider>(entity) &&
            registry.has<RigidBody>(entity) && registry.has<Script>(entity))
            ImGui::TextDisabled("All components added");
    } catch (const std::exception& e) { inspectorStatus = e.what(); }
    ImGui::EndPopup();
}

void UISystem::inspectorMenu(Engine& engine)
{
    auto& registry = engine.registry;
    const Entity entity = selectedEntity;
    if (!registry.exists(entity)) {
        ImGui::TextDisabled("Select an entity.");
        return;
    }

    ImGui::PushID(static_cast<int>(entity));
    const auto name = getEntityName(registry, entity);
    ImGui::TextWrapped("%s", name.c_str());
    ImGui::TextDisabled("Entity %u", entity);
    addComponentMenu(engine);

    auto apply = [&](auto&& operation) {
        try {
            operation();
            inspectorStatus.clear();
        } catch (const std::exception& e) { inspectorStatus = e.what(); }
    };

    const float footerHeight = ImGui::GetFrameHeightWithSpacing() * (inspectorStatus.empty() ? 1.0f : 2.5f);
    if (ImGui::BeginChild("ComponentList", ImVec2(0, -footerHeight))) {
        const float labelWidth = ImGui::CalcTextSize("Mouse sensitivity").x + ImGui::GetStyle().ItemInnerSpacing.x;
        ImGui::PushItemWidth(std::max(40.0f, ImGui::GetContentRegionAvail().x - labelWidth));

        if (registry.has<Info>(entity) && ImGui::CollapsingHeader("Info", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::PushID("Info");
            ImGui::InputText("Name", &registry.get<Info>(entity).name);
            ImGui::PopID();
        }

        if (registry.has<Transform>(entity) && ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto value = registry.get<Transform>(entity);
            auto angles = glm::degrees(glm::eulerAngles(glm::normalize(value.rotationQ)));
            bool changed = ImGui::InputFloat3("Position", &value.position.x);
            if (ImGui::InputFloat3("Rotation (deg)", &angles.x, "%.2f")) {
                value.rotation = angles;
                value.rotationQ = glm::quat(glm::radians(angles));
                changed = true;
            }
            changed |= ImGui::InputFloat3("Scale", &value.scale.x);
            if (changed) apply([&] { engine.physics.setTransform(registry, entity, value); });
        }

        if (registry.has<Camera>(entity) && ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto value = registry.get<Camera>(entity);
            bool changed = ImGui::InputFloat("Yaw", &value.yaw);
            changed |= ImGui::SliderFloat("Pitch", &value.pitch, -89.0f, 89.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
            changed |= ImGui::SliderFloat("Zoom", &value.zoom, 1.0f, 90.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
            changed |= ImGui::InputFloat("Movement speed", &value.movement_speed);
            changed |= ImGui::InputFloat("Mouse sensitivity", &value.mouse_sensitivity);
            changed |= ImGui::InputFloat3("World up", &value.world_up.x);
            if (changed) apply([&] {
                const glm::vec3 direction{cos(glm::radians(value.yaw)) * cos(glm::radians(value.pitch)),
                    sin(glm::radians(value.pitch)), sin(glm::radians(value.yaw)) * cos(glm::radians(value.pitch))};
                const float crossLength = glm::length(glm::cross(direction, value.world_up));
                if (!std::isfinite(value.movement_speed) || !std::isfinite(value.mouse_sensitivity) ||
                    !std::isfinite(value.zoom) || !std::isfinite(crossLength) || !(crossLength > 0.0001f))
                    throw std::runtime_error("Invalid camera settings");
                registry.get<Camera>(entity) = value;
            });
            if (engine.camera_entity == entity) ImGui::TextDisabled("Active camera");
            else if (ImGui::Button("Set active camera")) engine.camera_entity = entity;
        }

        if (registry.has<Mesh>(entity) && ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto& mesh = registry.get<Mesh>(entity);
            std::string path = mesh.sourcePath;
            bool changed = false;
#ifdef _WIN32
            if (path.empty()) ImGui::TextDisabled(mesh.is_imported ? "Embedded mesh" : "No mesh selected");
            else assetName(path);
            if (ImGui::Button("Choose Mesh...", ImVec2(-FLT_MIN, 0)))
                changed = chooseAsset(engine, FileDialogType::Mesh, path, inspectorStatus);
#else
            changed = ImGui::InputText("Mesh (.glb)", &path, ImGuiInputTextFlags_EnterReturnsTrue);
#endif
            if (changed) apply([&] {
                auto replacement = engine.mesh_loader.importMesh(path);
                if (!replacement.is_imported) throw std::runtime_error("Cannot import mesh");
                engine.render.replaceMesh(mesh, std::move(replacement));
            });
            ImGui::TextDisabled("%zu vertices, %zu indices", mesh.vertices.size(), mesh.indices.size());
        }

        if (registry.has<Material>(entity) && ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto& material = registry.get<Material>(entity);
            ImGui::ColorEdit3("Color", &material.color.x);
            ImGui::SliderFloat("Emission", &material.emission, 0.0f, 2.0f);
            auto tiling = material.tiling;
            if (ImGui::InputFloat2("UV tiling", &tiling.x) && tiling.x > 0.0f && tiling.y > 0.0f &&
                std::isfinite(tiling.x) && std::isfinite(tiling.y)) material.tiling = tiling;
            auto path = material.texturePath;
            bool changed = false;
#ifdef _WIN32
            assetName(path);
            if (ImGui::Button("Choose Texture...", ImVec2(-FLT_MIN, 0)))
                changed = chooseAsset(engine, FileDialogType::Texture, path, inspectorStatus);
#else
            changed = ImGui::InputText("Texture", &path, ImGuiInputTextFlags_EnterReturnsTrue);
#endif
            if (!path.empty() && ImGui::Button("Clear texture")) {
                path.clear();
                changed = true;
            }
            if (changed) apply([&] { engine.render.replaceTexture(material, path); });
        }

        if (registry.has<Shader>(entity) && ImGui::CollapsingHeader("Shader")) {
#ifdef _WIN32
            ImGui::TextUnformatted("Vertex shader");
            assetName(vertexShaderPath);
            if (ImGui::Button("Choose Vertex Shader...", ImVec2(-FLT_MIN, 0)))
                chooseAsset(engine, FileDialogType::VertexShader, vertexShaderPath, inspectorStatus);
            ImGui::TextUnformatted("Fragment shader");
            assetName(fragmentShaderPath);
            if (ImGui::Button("Choose Fragment Shader...", ImVec2(-FLT_MIN, 0)))
                chooseAsset(engine, FileDialogType::FragmentShader, fragmentShaderPath, inspectorStatus);
#else
            ImGui::InputText("Vertex", &vertexShaderPath);
            ImGui::InputText("Fragment", &fragmentShaderPath);
#endif
            if (ImGui::Button("Apply shader", ImVec2(-FLT_MIN, 0))) apply([&] {
                Shader replacement{.vertexPath = vertexShaderPath, .fragmentPath = fragmentShaderPath};
                engine.render.prepare(replacement);
                registry.get<Shader>(entity) = std::move(replacement);
            });
        }

        if (registry.has<Collider>(entity) && ImGui::CollapsingHeader("Collider", ImGuiTreeNodeFlags_DefaultOpen)) {
            try {
                auto value = PhysicsSystem::getColliderSettings(registry.get<Collider>(entity));
                int type = static_cast<int>(value.type);
                bool changed = ImGui::Combo("Shape", &type, "Box\0Sphere\0Capsule\0");
                value.type = static_cast<ColliderType>(type);
                if (value.type == ColliderType::Box) {
                    changed |= ImGui::InputFloat3("Half extents", &value.halfExtents.x);
                    changed |= ImGui::InputFloat("Convex radius", &value.convexRadius);
                } else changed |= ImGui::InputFloat("Radius", &value.radius);
                if (value.type == ColliderType::Capsule) changed |= ImGui::InputFloat("Half height", &value.halfHeight);
                changed |= ImGui::Checkbox("Trigger", &value.trigger);
                if (changed) apply([&] { engine.physics.setCollider(registry, entity, value); });
            } catch (const std::exception& e) { ImGui::TextWrapped("%s", e.what()); }
        }

        if (registry.has<RigidBody>(entity) && ImGui::CollapsingHeader("RigidBody", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto value = registry.get<RigidBody>(entity);
            int motion = static_cast<int>(value.motionType);
            bool changed = ImGui::Combo("Motion", &motion, "Static\0Kinematic\0Dynamic\0");
            value.motionType = static_cast<JPH::EMotionType>(motion);
            if (value.motionType == JPH::EMotionType::Dynamic) changed |= ImGui::InputFloat("Mass", &value.mass);
            changed |= ImGui::InputFloat("Friction", &value.friction);
            changed |= ImGui::InputFloat("Restitution", &value.restitution);
            if (changed) apply([&] { engine.physics.setRigidBody(registry, entity, value); });
        }

        if (registry.has<Script>(entity) && ImGui::CollapsingHeader("Script", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto path = registry.get<Script>(entity).lua_file;
            bool changed = false;
#ifdef _WIN32
            assetName(path);
            if (ImGui::Button("Choose Lua Script...", ImVec2(-FLT_MIN, 0)))
                changed = chooseAsset(engine, FileDialogType::LuaScript, path, inspectorStatus);
#else
            changed = ImGui::InputText("Lua script", &path, ImGuiInputTextFlags_EnterReturnsTrue);
#endif
            if (!path.empty() && ImGui::Button("Clear script")) {
                path.clear();
                changed = true;
            }
            if (changed) apply([&] { engine.script.replaceScript(registry, entity, path); });
        }

        ImGui::PopItemWidth();
    }
    ImGui::EndChild();

    if (ImGui::Button("Delete Entity...", ImVec2(-FLT_MIN, 0))) ImGui::OpenPopup("Delete entity?");
    if (ImGui::BeginPopupModal("Delete entity?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("Delete %s from the current scene?", name.c_str());
        if (ImGui::Button("Delete")) {
            engine.removeEntity(entity);
            selectEntity(engine, 0);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (!inspectorStatus.empty()) ImGui::TextWrapped("%s", inspectorStatus.c_str());
    ImGui::PopID();
}
