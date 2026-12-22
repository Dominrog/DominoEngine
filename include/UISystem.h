#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <filesystem>
#include <string>
#include "InputState.h"
#include "registry.h"

struct Engine;
#ifdef _WIN32
enum class FileDialogType;
#endif

struct UISystem {
    void init();
    void updateInput(GLFWwindow* window, InputState& input);
    void update(Engine& engine);
    glm::vec2 panelWidths(float windowWidth) const;
    bool isEditorMode() const { return editorMode; }
    void clearSelection();

private:
    bool editorMode = true;
    bool togglePressed = false;
#ifndef _WIN32
    char scenePath[512] = "../scenes/scene.json";
#endif
    std::filesystem::path pendingLoadPath;
    char entityName[128] = "Object";
    std::string meshPath = "../resources/Cube.glb";
    std::string scriptPath;
    int objectType = 1;
    glm::vec3 position{0.0f, 0.0f, -5.0f};
    glm::vec3 rotation{0.0f};
    glm::vec3 scale{1.0f};
    float cameraYaw = -90.0f;
    float cameraPitch = 0.0f;
    bool addCollider = false;
    bool addRigidBody = true;
    int colliderType = 0;
    int motionType = 0;
    glm::vec3 halfExtents{1.0f};
    float radius = 0.5f;
    float halfHeight = 0.5f;
    float mass = 1.0f;
    bool trigger = false;
    std::string sceneStatus;
    std::string objectStatus;
    Entity selectedEntity = 0;
    bool selectSceneTab = false;
    std::string inspectorStatus;
    std::string vertexShaderPath;
    std::string fragmentShaderPath;

    void sceneMenu(Engine& engine);
    void leftPanel(Engine& engine);
    void rightPanel(Engine& engine);
    void objectMenu(Engine& engine);
    void createObject(Engine& engine);
    void selectEntity(Engine& engine, Entity entity);
    void inspectorMenu(Engine& engine);
    void addComponentMenu(Engine& engine);
#ifdef _WIN32
    bool chooseAsset(Engine& engine, FileDialogType type, std::string& path, std::string& status);
    void assetName(const std::string& path);
#endif
};
