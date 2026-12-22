#pragma once

#include <filesystem>
#include <optional>

struct GLFWwindow;

enum class FileDialogType {
    SaveScene,
    LoadScene,
    Mesh,
    Texture,
    LuaScript,
    VertexShader,
    FragmentShader
};

std::optional<std::filesystem::path> selectFile(GLFWwindow* window, FileDialogType type);
