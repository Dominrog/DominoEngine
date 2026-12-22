#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

struct Camera {
  glm::vec3 front{0.0f, 0.0f, -1.0f};
  glm::vec3 up{0.0f, 1.0f, 0.0f};
  glm::vec3 right{1.0f, 0.0f, 0.0f};
  glm::vec3 world_up{0.0f, 1.0f, 0.0f};

  glm::mat4 view_matrix{1.0f};
  glm::mat4 projection_matrix{1.0f};

  float yaw = -90.0f;
  float pitch = 0.0f;
  float movement_speed = 5.0f;
  float mouse_sensitivity = 100.0f;
  float zoom = 45.0f;
};
