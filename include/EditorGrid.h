#pragma once

#include <memory>
#include "camera.h"
#include "ShaderObject.h"

class EditorGrid {
public:
    void init();
    void render(const Camera& camera, const glm::vec3& cameraPosition);
    void shutdown();

private:
    std::unique_ptr<ShaderObject> shader;
    unsigned int vao = 0;
    unsigned int vbo = 0;
    int vertexCount = 0;
};
