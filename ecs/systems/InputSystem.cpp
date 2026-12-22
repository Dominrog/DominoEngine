#include "InputSystem.h"

void InputSystem::update(InputState& input, Registry& registry, float dt, GLFWwindow* window)
{

	for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key)
  {
  	input.keys[key] = glfwGetKey(window, key) == GLFW_PRESS;
  }

  for (int button = 0; button <= GLFW_MOUSE_BUTTON_LAST; ++button)
    input.mouse_buttons[button] = glfwGetMouseButton(window, button) == GLFW_PRESS;

}
