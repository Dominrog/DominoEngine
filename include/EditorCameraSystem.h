#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "camera.h"
#include "InputState.h"

class EditorCameraSystem {
public:
    void update(GLFWwindow* window, InputState& input, bool editorMode,
                bool viewportHovered, float deltaTime, float aspectRatio);

    const Camera& getCamera() const { return camera; }
    const glm::vec3& getPosition() const { return position; }
    bool isNavigating() const { return navigating; }

private:
    Camera camera{.pitch = -25.0f, .movement_speed = 5.0f, .mouse_sensitivity = 0.15f};
    glm::vec3 position{0.0f, 5.0f, 10.0f};
    bool navigating = false;
    bool rightWasDown = false;
    double lastX = 0.0, lastY = 0.0;
};
