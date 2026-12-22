#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "ShaderObject.h"
#include "registry.h"
#include "transform.h"
#include "mesh.h"
#include "shader.h"
#include "camera.h"
#include "material.h"
#include "ShadowMap.h"

struct RenderSystem
{
	void update(Registry& registry, Entity camera_entity);
	void update(Registry& registry, const Camera& camera);

	void upload(Mesh& mesh);
	void render(Mesh& mesh);
	void prepare(Shader& shader);
	void prepare(Material& material);
	void replaceTexture(Material& material, const std::string& path);
	void release(Mesh& mesh);
	void validateMesh(const Mesh& mesh);
	void replaceMesh(Mesh& mesh, Mesh replacement);
	void shutdown();

private:
	ShadowMap shadowMap;
};
