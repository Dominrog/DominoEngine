#include "RenderSystem.h"
#include "stb_image.h"
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>


void RenderSystem::update(Registry& registry, Entity camera_entity)
{
	if (!registry.has<Camera>(camera_entity) || !registry.has<Transform>(camera_entity)) return;
	update(registry, registry.get<Camera>(camera_entity));
}

void RenderSystem::update(Registry& registry, const Camera& camera)
{
    const auto entities = registry.view<Mesh, Transform, Shader>();
    std::vector<Entity> casters;
    for (Entity e : entities) {
        auto& mesh = registry.get<Mesh>(e);
        auto& shader = registry.get<Shader>(e);
        prepare(shader);
        if (mesh.VAO == 0) upload(mesh);
        if (registry.has<Material>(e)) prepare(registry.get<Material>(e));
        if (mesh.index_count && glGetUniformLocation(shader.shaderObj->ID, "shadowMap") != -1) casters.push_back(e);
    }
    shadowMap.render(registry, casters);
    const bool hasShadowMap = !casters.empty();
    const glm::vec3 viewPosition = glm::vec3(glm::inverse(camera.view_matrix)[3]);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, hasShadowMap ? shadowMap.texture() : 0);
    glActiveTexture(GL_TEXTURE0);

	for (auto e : entities)
  {
  	auto& mesh = registry.get<Mesh>(e);
  	auto& transform = registry.get<Transform>(e);
    auto& shader = registry.get<Shader>(e);

  	shader.shaderObj->use();
    shader.shaderObj->setMat4("model", transform.model_matrix);
    shader.shaderObj->setMat4("view", camera.view_matrix);
    shader.shaderObj->setMat4("proj", camera.projection_matrix);
    shader.shaderObj->setVec3("viewPos", viewPosition.x, viewPosition.y, viewPosition.z);
    shader.shaderObj->setMat4("lightSpace", shadowMap.matrix());
    const auto& light = shadowMap.direction();
    shader.shaderObj->setVec3("lightDirection", light.x, light.y, light.z);
    shader.shaderObj->setBool("hasShadowMap", hasShadowMap);
    shader.shaderObj->setInt("shadowMap", 1);

    const Material defaults;
    const auto& material = registry.has<Material>(e) ? registry.get<Material>(e) : defaults;
    shader.shaderObj->setVec3("materialColor", material.color.x, material.color.y, material.color.z);
    shader.shaderObj->setVec2("textureTiling", material.tiling.x, material.tiling.y);
    shader.shaderObj->setFloat("materialEmission", material.emission);
    shader.shaderObj->setBool("hasTexture", static_cast<bool>(material.texture));
    shader.shaderObj->setInt("albedoTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, material.texture ? material.texture->id : 0);

  	render(mesh);
  }
  glBindTexture(GL_TEXTURE_2D, 0);
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, 0);
  glActiveTexture(GL_TEXTURE0);
}

void RenderSystem::prepare(Shader& shader)
{
  if (shader.shaderObj) return;
  if (shader.vertexPath.empty() || shader.fragmentPath.empty())
    throw std::runtime_error("Missing shader paths");

  auto shaderObject = std::shared_ptr<ShaderObject>(
    new ShaderObject(shader.vertexPath.c_str(), shader.fragmentPath.c_str()),
    [](ShaderObject* object) {
      glDeleteProgram(object->ID);
      delete object;
    });
  int linked = GL_FALSE;
  glGetProgramiv(shaderObject->ID, GL_LINK_STATUS, &linked);
  if (!linked) throw std::runtime_error("Shader could not be linked: " + shader.vertexPath);
  shader.ownedShader = std::move(shaderObject);
  shader.shaderObj = shader.ownedShader.get();
}

void RenderSystem::prepare(Material& material)
{
  if (material.texturePath.empty()) {
    material.texture.reset();
    return;
  }
  if (material.texture && material.texture->sourcePath == material.texturePath) return;

  const std::filesystem::path path(std::u8string(material.texturePath.begin(), material.texturePath.end()));
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) throw std::runtime_error("Cannot open texture: " + material.texturePath);
  const auto size = file.tellg();
  if (size <= 0 || size > std::numeric_limits<int>::max())
    throw std::runtime_error("Invalid texture file size");
  std::vector<unsigned char> bytes(static_cast<size_t>(size));
  file.seekg(0);
  if (!file.read(reinterpret_cast<char*>(bytes.data()), size))
    throw std::runtime_error("Cannot read texture: " + material.texturePath);

  int width, height, channels;
  std::unique_ptr<unsigned char, decltype(&stbi_image_free)> pixels(
    stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, STBI_rgb_alpha),
    stbi_image_free);
  if (!pixels) throw std::runtime_error("Cannot decode texture: " + material.texturePath);

  int maxSize;
  glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
  if (width > maxSize || height > maxSize) throw std::runtime_error("Texture is too large");

  auto texture = std::shared_ptr<MaterialTexture>(new MaterialTexture{}, [](MaterialTexture* value) {
    if (value->id) glDeleteTextures(1, &value->id);
    delete value;
  });
  texture->sourcePath = material.texturePath;
  texture->width = width;
  texture->height = height;

  GLint previousBinding;
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousBinding);
  glGenTextures(1, &texture->id);
  glBindTexture(GL_TEXTURE_2D, texture->id);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.get());
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glGenerateMipmap(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, previousBinding);

  material.texture = std::move(texture);
}

void RenderSystem::replaceTexture(Material& material, const std::string& path)
{
  Material replacement = material;
  replacement.texturePath = path;
  replacement.texture.reset();
  prepare(replacement);
  material = std::move(replacement);
}

void RenderSystem::release(Mesh& mesh)
{
  if (mesh.VAO) glDeleteVertexArrays(1, &mesh.VAO);
  if (mesh.VBO) glDeleteBuffers(1, &mesh.VBO);
  if (mesh.EBO) glDeleteBuffers(1, &mesh.EBO);
  mesh.VAO = mesh.VBO = mesh.EBO = 0;
}

void RenderSystem::validateMesh(const Mesh& mesh)
{
  for (auto index : mesh.indices) {
    if (index >= mesh.vertices.size()) throw std::runtime_error("Invalid mesh index");
  }
}

void RenderSystem::replaceMesh(Mesh& mesh, Mesh replacement)
{
  validateMesh(replacement);
  release(mesh);
  mesh = std::move(replacement);
}

void RenderSystem::upload(Mesh& mesh)
{
	if (!mesh.vertices.empty()) {
		mesh.boundsMin = mesh.boundsMax = mesh.vertices.front().pos;
		for (const auto& vertex : mesh.vertices) {
			mesh.boundsMin = glm::min(mesh.boundsMin, vertex.pos);
			mesh.boundsMax = glm::max(mesh.boundsMax, vertex.pos);
		}
	}
	glGenVertexArrays(1, &mesh.VAO);
  glGenBuffers(1, &mesh.VBO);
  glGenBuffers(1, &mesh.EBO);

  glBindVertexArray(mesh.VAO);

  glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
  glBufferData(GL_ARRAY_BUFFER,
               mesh.vertices.size()*sizeof(Vertex),
               mesh.vertices.data(),
               GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               mesh.indices.size()*sizeof(unsigned int),
               mesh.indices.data(),
               GL_STATIC_DRAW);

  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
	glEnableVertexAttribArray(1);

	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
	glEnableVertexAttribArray(2);

  mesh.index_count = mesh.indices.size();
}

void RenderSystem::shutdown()
{
  shadowMap.shutdown();
}

void RenderSystem::render(Mesh& mesh)
{
	if (mesh.index_count == 0) return;

	glBindVertexArray(mesh.VAO);
	glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, 0);
	glBindVertexArray(0);
}
