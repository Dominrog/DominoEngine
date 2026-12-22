#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "ShaderObject.h"
#include <memory>

struct Shader
{
	ShaderObject* shaderObj = nullptr;
	std::string vertexPath;
	std::string fragmentPath;
	std::shared_ptr<ShaderObject> ownedShader;
};
