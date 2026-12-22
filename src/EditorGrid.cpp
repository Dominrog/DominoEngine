#include "EditorGrid.h"
#include <vector>
#include <stdexcept>
#include <cstddef>

void EditorGrid::init()
{
    if (shader) return;
    shader = std::make_unique<ShaderObject>("../shaders/editorGrid.vs", "../shaders/editorGrid.fs");
    int linked = GL_FALSE;
    glGetProgramiv(shader->ID, GL_LINK_STATUS, &linked);
    if (!linked) {
        shutdown();
        throw std::runtime_error("Editor grid shader could not be linked");
    }

    struct GridVertex {
        glm::vec3 position;
        glm::vec3 color;
    };

    constexpr int extent = 500;
    constexpr float height = -0.001f;
    std::vector<GridVertex> vertices;
    vertices.reserve(4 * (extent * 2 + 1));

    for (int line = -extent; line <= extent; ++line) {
        const float coordinate = static_cast<float>(line);
        const glm::vec3 gray = line % 5 == 0 ? glm::vec3(0.43f) : glm::vec3(0.31f);
        const glm::vec3 xColor = line == 0 ? glm::vec3(0.85f, 0.24f, 0.24f) : gray;
        const glm::vec3 zColor = line == 0 ? glm::vec3(0.24f, 0.50f, 0.88f) : gray;
        vertices.push_back({{-extent, height, coordinate}, xColor});
        vertices.push_back({{ extent, height, coordinate}, xColor});
        vertices.push_back({{coordinate, height, -extent}, zColor});
        vertices.push_back({{coordinate, height,  extent}, zColor});
    }
    vertexCount = static_cast<int>(vertices.size());

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GridVertex), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GridVertex), reinterpret_cast<void*>(offsetof(GridVertex, position)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GridVertex), reinterpret_cast<void*>(offsetof(GridVertex, color)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void EditorGrid::render(const Camera& camera, const glm::vec3& cameraPosition)
{
    if (!shader) return;

    GLboolean depthMask;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
    const GLboolean blendEnabled = glIsEnabled(GL_BLEND);
    GLint srcRGB, dstRGB, srcAlpha, dstAlpha;
    glGetIntegerv(GL_BLEND_SRC_RGB, &srcRGB);
    glGetIntegerv(GL_BLEND_DST_RGB, &dstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &dstAlpha);

    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    shader->use();
    shader->setMat4("view", camera.view_matrix);
    shader->setMat4("proj", camera.projection_matrix);
    shader->setVec3("cameraPosition", cameraPosition.x, cameraPosition.y, cameraPosition.z);
    glBindVertexArray(vao);
    glDrawArrays(GL_LINES, 0, vertexCount);
    glBindVertexArray(0);

    glDepthMask(depthMask);
    glBlendFuncSeparate(srcRGB, dstRGB, srcAlpha, dstAlpha);
    if (!blendEnabled) glDisable(GL_BLEND);
}

void EditorGrid::shutdown()
{
    if (vao) glDeleteVertexArrays(1, &vao);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (shader) glDeleteProgram(shader->ID);
    shader.reset();
    vao = vbo = 0;
    vertexCount = 0;
}
