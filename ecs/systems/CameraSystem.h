#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "registry.h"
#include "camera.h"
#include "transform.h"
#include "settings.h"

struct CameraSystem 
{
  void update(Registry& registry, float aspectRatio = (float)SCR_WIDTH / (float)SCR_HEIGHT);
  static void update(Camera& camera, const glm::vec3& position, float aspectRatio);
};
