#include "EditorCameraSystem.h"
#include "CameraSystem.h"
#include <algorithm>

void EditorCameraSystem::update(GLFWwindow* window, InputState& input, bool editorMode,
                                bool viewportHovered, float deltaTime, float aspectRatio)
{
    const bool rightDown = input.mouse_buttons[GLFW_MOUSE_BUTTON_RIGHT];
    const bool focused = glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
    if (!editorMode) {
        navigating = false;
        rightWasDown = rightDown;
        return;
    }

    if (navigating && (!rightDown || !focused)) {
        navigating = false;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        input.first_mouse = true;
        input.mouse_dx = input.mouse_dy = 0.0f;
    }

    if (!navigating && rightDown && !rightWasDown && focused && viewportHovered) {
        navigating = true;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        glfwGetCursorPos(window, &lastX, &lastY);
        input.first_mouse = true;
        input.mouse_dx = input.mouse_dy = 0.0f;
    } else if (navigating) {
        double x, y;
        glfwGetCursorPos(window, &x, &y);
        camera.yaw += static_cast<float>(x - lastX) * camera.mouse_sensitivity;
        camera.pitch = std::clamp(camera.pitch + static_cast<float>(lastY - y) * camera.mouse_sensitivity,
                                  -89.0f, 89.0f);
        lastX = x;
        lastY = y;

        CameraSystem::update(camera, position, aspectRatio);
        glm::vec3 direction(0.0f);
        if (input.keys[GLFW_KEY_W]) direction += camera.front;
        if (input.keys[GLFW_KEY_S]) direction -= camera.front;
        if (input.keys[GLFW_KEY_D]) direction += camera.right;
        if (input.keys[GLFW_KEY_A]) direction -= camera.right;
        if (glm::length(direction) > 0.0f)
            position += glm::normalize(direction) * camera.movement_speed * std::clamp(deltaTime, 0.0f, 0.1f);
    }

    rightWasDown = rightDown;
    CameraSystem::update(camera, position, aspectRatio);
}
