#include "ShadowMap.h"
#include "mesh.h"
#include "transform.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace {
    glm::vec3 corner(const glm::vec3& minimum, const glm::vec3& maximum, int index) {
        return {index & 1 ? maximum.x : minimum.x,
                index & 2 ? maximum.y : minimum.y,
                index & 4 ? maximum.z : minimum.z};
    }
}

void ShadowMap::init()
{
    if (shader) return;
    shader = std::make_unique<ShaderObject>("../shaders/shadowDepth.vs", "../shaders/shadowDepth.fs");
    int linked = GL_FALSE;
    glGetProgramiv(shader->ID, GL_LINK_STATUS, &linked);
    if (!linked) {
        shutdown();
        throw std::runtime_error("Shadow shader could not be linked");
    }

    GLint previousDraw, previousRead, previousTexture;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDraw);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousRead);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

    glGenTextures(1, &depthTexture);
    glBindTexture(GL_TEXTURE_2D, depthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, resolution, resolution, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float border[] = {1, 1, 1, 1};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDraw);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, previousRead);
    glBindTexture(GL_TEXTURE_2D, previousTexture);
    if (!complete) {
        shutdown();
        throw std::runtime_error("Cannot create shadow framebuffer");
    }
}

void ShadowMap::render(Registry& registry, const std::vector<Entity>& casters)
{
    if (casters.empty()) return;
    init();

    const float limit = std::numeric_limits<float>::max();
    glm::vec3 minimum(limit), maximum(-limit);
    for (Entity entity : casters) {
        const auto& mesh = registry.get<Mesh>(entity);
        const auto& model = registry.get<Transform>(entity).model_matrix;
        for (int i = 0; i < 8; ++i) {
            glm::vec3 point = glm::vec3(model * glm::vec4(corner(mesh.boundsMin, mesh.boundsMax, i), 1.0f));
            minimum = glm::min(minimum, point);
            maximum = glm::max(maximum, point);
        }
    }

    const glm::vec3 center = (minimum + maximum) * 0.5f;
    const float radius = glm::length(maximum - minimum) * 0.5f + 2.0f;
    const glm::mat4 view = glm::lookAt(center + lightDirection * (radius + 8.0f), center, glm::vec3(0, 1, 0));
    glm::vec3 lightMin(limit), lightMax(-limit);
    for (int i = 0; i < 8; ++i) {
        glm::vec3 point = glm::vec3(view * glm::vec4(corner(minimum, maximum, i), 1.0f));
        lightMin = glm::min(lightMin, point);
        lightMax = glm::max(lightMax, point);
    }
    // Include a margin around the scene so edge shadows remain in the map.
    lightSpace = glm::ortho(lightMin.x - 1.0f, lightMax.x + 1.0f,
                            lightMin.y - 1.0f, lightMax.y + 1.0f,
                            std::max(0.1f, -lightMax.z - 2.0f), -lightMin.z + 2.0f) * view;

    GLint viewport[4], previousDraw, previousRead;
    GLboolean depthMask;
    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDraw);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousRead);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
    const GLboolean depthTest = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean offset = glIsEnabled(GL_POLYGON_OFFSET_FILL);
    GLfloat previousFactor, previousUnits;
    glGetFloatv(GL_POLYGON_OFFSET_FACTOR, &previousFactor);
    glGetFloatv(GL_POLYGON_OFFSET_UNITS, &previousUnits);

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glViewport(0, 0, resolution, resolution);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 3.0f);
    shader->use();
    shader->setMat4("lightSpace", lightSpace);
    for (Entity entity : casters) {
        const auto& mesh = registry.get<Mesh>(entity);
        shader->setMat4("model", registry.get<Transform>(entity).model_matrix);
        glBindVertexArray(mesh.VAO);
        glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, 0);
    }
    glBindVertexArray(0);

    glPolygonOffset(previousFactor, previousUnits);
    if (!offset) glDisable(GL_POLYGON_OFFSET_FILL);
    glDepthMask(depthMask);
    if (!depthTest) glDisable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousDraw);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, previousRead);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}

void ShadowMap::shutdown()
{
    if (framebuffer) glDeleteFramebuffers(1, &framebuffer);
    if (depthTexture) glDeleteTextures(1, &depthTexture);
    if (shader) glDeleteProgram(shader->ID);
    shader.reset();
    framebuffer = depthTexture = 0;
}
