#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <string>

struct MaterialTexture {
    unsigned int id = 0;
    int width = 0;
    int height = 0;
    std::string sourcePath;
};

struct Material {
    glm::vec3 color{1.0f};
    std::string texturePath;
    glm::vec2 tiling{1.0f};
    float emission = 0.0f;

    std::shared_ptr<MaterialTexture> texture;
};
