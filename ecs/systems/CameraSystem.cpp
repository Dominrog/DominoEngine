#include "CameraSystem.h"


void CameraSystem::update(Registry& registry, float aspectRatio)
{
  for (auto e : registry.view<Camera, Transform>())
  {
    update(registry.get<Camera>(e), registry.get<Transform>(e).position, aspectRatio);
  }
}

void CameraSystem::update(Camera& cam, const glm::vec3& position, float aspectRatio)
{
  glm::vec3 front;
  front.x = cos(glm::radians(cam.yaw)) * cos(glm::radians(cam.pitch));
  front.y = sin(glm::radians(cam.pitch));
  front.z = sin(glm::radians(cam.yaw)) * cos(glm::radians(cam.pitch));
  cam.front = glm::normalize(front);

  cam.right = glm::normalize(glm::cross(cam.front, cam.world_up));
  cam.up = glm::normalize(glm::cross(cam.right, cam.front));

  cam.view_matrix = glm::lookAt(position, position + cam.front, cam.up);
  cam.projection_matrix = glm::perspective(glm::radians(cam.zoom), aspectRatio, 0.1f, 1000.0f);
}
