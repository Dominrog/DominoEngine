#pragma once

#include "registry.h"
#include <filesystem>

struct SceneSerializer {
    static void save(Registry& registry, Entity camera, const std::filesystem::path& path);
    static Registry load(const std::filesystem::path& path, Entity& camera);
};
