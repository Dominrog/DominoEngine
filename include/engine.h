#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

#include "engine.h"
#include "ShaderObject.h"
#include "CameraSystem.h"
#include "EditorCameraSystem.h"
#include "EditorGrid.h"
#include "InputSystem.h"
#include "InputState.h"
#include "TransformSystem.h"
#include "RenderSystem.h"
#include "ScriptSystem.h"
#include "PhysicsSystem.h"
#include "UISystem.h"
#include <filesystem>
#include "camera.h"
#include "settings.h"
#include "utils.h"
#include "registry.h"
#include "transform.h"
#include "shader.h"
#include "script.h"
#include "MeshLoader.h"
#include "collider.h"
#include "rigidbody.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

struct Engine {

	float delta_time = 0.0f;
	float last_frame = 0.0f;

	Registry registry;
	InputSystem input;
	InputState input_state;
	CameraSystem camera;
	EditorCameraSystem editorCamera;
	EditorGrid editorGrid;
	TransformSystem transform;
	RenderSystem render;
	ScriptSystem script;
	PhysicsSystem physics;
	MeshLoader mesh_loader;
	UISystem ui;

	GLFWwindow* window;
	double mouse_x, mouse_y;
	Entity camera_entity = 0;

	void init();
	void run();
	void close();
	void saveScene(const std::filesystem::path& path);
	void loadScene(const std::filesystem::path& path);
	void prepareEntity(Registry& scene, Entity entity);
	void removeEntity(Entity entity);
};
