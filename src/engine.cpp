#include "engine.h"
#include "SceneSerializer.h"
#include <stdexcept>

void Engine::init()
{
	glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_SAMPLES, 4);

  window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Domino Engine", NULL, NULL);
  if (window == NULL)
  {
    std::cout << "Failed to create GLFW window" << std::endl;
    glfwTerminate();
    return;
  }

  glfwMakeContextCurrent(window);
  glfwSetWindowUserPointer(window, &input_state);
  setInputState(&input_state);

  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetCursorPosCallback(window, mouse_callback);
  glfwSetScrollCallback(window, scroll_callback);

  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
  {
    std::cout << "Failed to initialize GLAD" << std::endl;
    return;
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.IniFilename = nullptr;
  ui.init();

  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init();
  
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_MULTISAMPLE);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);  
  glfwSwapInterval(0);

  editorGrid.init();

  physics.init();
  physics.setPaused(ui.isEditorMode());
  script.setRegistry(&registry);
  script.setInputState(&input_state);
  script.setPhysics(&physics.getBodyInterface());

}

void Engine::run()
{
	//----------------------START------------------------

  bool wasPlaying = false;

  //----------------------------------------------------
  
	while(!glfwWindowShouldClose(window))
  {
    float current_frame = static_cast<float>(glfwGetTime());
    delta_time = current_frame - last_frame;
    last_frame = current_frame;

    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    countFps();

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    glfwGetCursorPos(window, &mouse_x, &mouse_y);


    //----------------------UPDATE------------------------

    input.update(input_state, registry, delta_time, window);
    ui.updateInput(window, input_state);
    const bool playing = !ui.isEditorMode();
    physics.setPaused(!playing);
    if (playing && !wasPlaying) script.start(registry);
    wasPlaying = playing;

    // Reserve room for the editor panels in the OpenGL viewport.
    int framebufferWidth, framebufferHeight;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    const float windowWidth = ImGui::GetMainViewport()->Size.x;
    const auto panels = ui.panelWidths(windowWidth);
    const float scale = windowWidth > 0.0f ? framebufferWidth / windowWidth : 1.0f;
    const int left = static_cast<int>(panels.x * scale);
    const int right = static_cast<int>(panels.y * scale);
    const int sceneWidth = framebufferWidth - left - right;
    glViewport(left, 0, sceneWidth, framebufferHeight);

    const float aspect = sceneWidth > 0 && framebufferHeight > 0
        ? static_cast<float>(sceneWidth) / framebufferHeight : 1.0f;
    const float windowHeight = ImGui::GetMainViewport()->Size.y;
    const bool viewportHovered = mouse_x >= panels.x && mouse_x < windowWidth - panels.y &&
        mouse_y >= 0.0 && mouse_y < windowHeight && !ImGui::GetIO().WantCaptureMouse;
    editorCamera.update(window, input_state, !playing, viewportHovered, delta_time, aspect);

    ImGuiIO& io = ImGui::GetIO();
    if (editorCamera.isNavigating()) io.ConfigFlags |= ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoKeyboard;
    else io.ConfigFlags &= ~(ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoKeyboard);

    if (framebufferWidth > 0 && framebufferHeight > 0)
        camera.update(registry, static_cast<float>(framebufferWidth) / framebufferHeight);
    physics.update(registry, delta_time);
    transform.update(registry, delta_time);
    if (playing) render.update(registry, camera_entity);
    else {
      render.update(registry, editorCamera.getCamera());
      editorGrid.render(editorCamera.getCamera(), editorCamera.getPosition());
    }
    if (playing) script.update(registry, delta_time);
    ui.update(*this);

    //----------------------RESET-MOUSE-------------------

    input_state.mouse_dx = 0.0f;
    input_state.mouse_dy = 0.0f;
    input_state.scroll = 0.0f;

    //----------------------------------------------------
    
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());


    glfwSwapBuffers(window);
    glfwPollEvents();
  }
}

void Engine::close()
{
	script.stop(registry);
	for (Entity e : registry.view<Mesh>()) render.release(registry.get<Mesh>(e));
	render.shutdown();
	physics.shutdown(registry);
	editorGrid.shutdown();
	registry = Registry{};

	ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();

  lua_setPhysics(nullptr);
  
  glfwTerminate();
}

void Engine::saveScene(const std::filesystem::path& path)
{
  SceneSerializer::save(registry, camera_entity, path);
}

void Engine::prepareEntity(Registry& scene, Entity entity)
{
  if (scene.has<Camera>(entity) && !scene.has<Transform>(entity))
    throw std::runtime_error("Camera requires a Transform");
  if (scene.has<Mesh>(entity)) render.validateMesh(scene.get<Mesh>(entity));
  if (scene.has<Shader>(entity)) render.prepare(scene.get<Shader>(entity));
  if (scene.has<Material>(entity)) render.prepare(scene.get<Material>(entity));
  if (scene.has<Collider>(entity)) physics.createShape(scene, entity);
  if (scene.has<RigidBody>(entity)) {
    if (!scene.has<Collider>(entity) || !scene.has<Transform>(entity))
      throw std::runtime_error("RigidBody requires a Collider and Transform");
    physics.createBody(scene, entity);
  }
  if (scene.has<Script>(entity)) script.validate(scene.get<Script>(entity));
}

void Engine::removeEntity(Entity entity)
{
  if (registry.has<Script>(entity)) script.stop(registry, entity);
  if (registry.has<RigidBody>(entity)) physics.removeBody(registry, entity);
  if (registry.has<Mesh>(entity)) render.release(registry.get<Mesh>(entity));
  registry.destroyEntity(entity);
  if (camera_entity == entity) {
    auto cameras = registry.view<Camera, Transform>();
    camera_entity = cameras.empty() ? 0 : cameras.front();
  }
}

void Engine::loadScene(const std::filesystem::path& path)
{
  Entity newCamera = 0;
  Registry newScene = SceneSerializer::load(path, newCamera);

  try {
    for (const auto& [name, id] : newScene.entities) prepareEntity(newScene, id);
  } catch (...) {
    for (auto entity : newScene.view<RigidBody>()) physics.removeBody(newScene, entity);
    throw;
  }

  script.stop(registry);
  for (auto entity : registry.view<RigidBody>()) physics.removeBody(registry, entity);
  for (auto entity : registry.view<Mesh>()) render.release(registry.get<Mesh>(entity));

  registry = std::move(newScene);
  camera_entity = newCamera;
  ui.clearSelection();
  if (!ui.isEditorMode()) script.start(registry);
}
