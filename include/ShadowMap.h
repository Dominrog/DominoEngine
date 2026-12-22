#pragma once

#include "registry.h"
#include "ShaderObject.h"
#include <memory>
#include <vector>

class ShadowMap {
public:
    void render(Registry& registry, const std::vector<Entity>& casters);
    void shutdown();

    unsigned int texture() const { return depthTexture; }
    const glm::mat4& matrix() const { return lightSpace; }
    const glm::vec3& direction() const { return lightDirection; }

private:
    void init();

    static constexpr int resolution = 2048;
    unsigned int framebuffer = 0;
    unsigned int depthTexture = 0;
    std::unique_ptr<ShaderObject> shader;
    glm::mat4 lightSpace{1.0f};
    glm::vec3 lightDirection = glm::normalize(glm::vec3(-0.45f, 0.82f, 0.36f));
};
