#include "FileDialog.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define GLFW_INCLUDE_NONE
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <shobjidl.h>

#include <memory>
#include <stdexcept>

namespace {
    void checkResult(HRESULT result, const char* message) {
        if (FAILED(result)) throw std::runtime_error(message);
    }

    struct ComSession {
        ComSession() {
            checkResult(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED), "Cannot initialize Windows file dialog");
        }

        ~ComSession() { CoUninitialize(); }
    };

    struct ComRelease {
        void operator()(IUnknown* object) const { object->Release(); }
    };

    struct DialogSettings {
        const wchar_t* folder;
        const wchar_t* filterName;
        const wchar_t* filterPattern;
        const wchar_t* extension;
        const wchar_t* title;
    };

    DialogSettings getSettings(FileDialogType type) {
        switch (type) {
            case FileDialogType::SaveScene:
                return {L"scenes", L"Scene files (*.json)", L"*.json", L"json", L"Save Scene"};
            case FileDialogType::LoadScene:
                return {L"scenes", L"Scene files (*.json)", L"*.json", L"json", L"Load Scene"};
            case FileDialogType::Mesh:
                return {L"resources", L"GLB meshes (*.glb)", L"*.glb", L"glb", L"Select Mesh"};
            case FileDialogType::Texture:
                return {L"resources/textures", L"Textures (*.png;*.jpg;*.jpeg;*.bmp;*.tga)",
                        L"*.png;*.jpg;*.jpeg;*.bmp;*.tga", L"png", L"Select Texture"};
            case FileDialogType::LuaScript:
                return {L"ecs/scripts", L"Lua scripts (*.lua)", L"*.lua", L"lua", L"Select Lua Script"};
            case FileDialogType::VertexShader:
                return {L"shaders", L"Vertex shaders (*.vs;*.vert;*.glsl)", L"*.vs;*.vert;*.glsl", L"vs", L"Select Vertex Shader"};
            case FileDialogType::FragmentShader:
                return {L"shaders", L"Fragment shaders (*.fs;*.frag;*.glsl)", L"*.fs;*.frag;*.glsl", L"fs", L"Select Fragment Shader"};
        }
        throw std::runtime_error("Unsupported file dialog type");
    }
}

std::optional<std::filesystem::path> selectFile(GLFWwindow* window, FileDialogType type)
{
    const auto settings = getSettings(type);
    const bool save = type == FileDialogType::SaveScene;
    std::filesystem::path directory = std::filesystem::path(DOMINO_PROJECT_DIRECTORY) / settings.folder;
    directory.make_preferred();
    std::filesystem::create_directories(directory);
    ComSession com;

    IFileDialog* rawDialog = nullptr;
    checkResult(CoCreateInstance(save ? CLSID_FileSaveDialog : CLSID_FileOpenDialog,
                                 nullptr, CLSCTX_INPROC_SERVER, IID_IFileDialog,
                                 reinterpret_cast<void**>(&rawDialog)), "Cannot create file dialog");
    std::unique_ptr<IFileDialog, ComRelease> dialog(rawDialog);

    IShellItem* rawFolder = nullptr;
    checkResult(SHCreateItemFromParsingName(directory.c_str(), nullptr, IID_IShellItem,
                                           reinterpret_cast<void**>(&rawFolder)), "Cannot open default folder");
    std::unique_ptr<IShellItem, ComRelease> folder(rawFolder);
    checkResult(dialog->SetFolder(folder.get()), "Cannot set default folder");

    FILEOPENDIALOGOPTIONS options;
    checkResult(dialog->GetOptions(&options), "Cannot read file dialog options");
    options |= FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR;
    options |= save ? FOS_OVERWRITEPROMPT : FOS_FILEMUSTEXIST;
    checkResult(dialog->SetOptions(options), "Cannot configure file dialog");

    const COMDLG_FILTERSPEC filter[] = {{settings.filterName, settings.filterPattern}};
    checkResult(dialog->SetFileTypes(1, filter), "Cannot set file filter");
    checkResult(dialog->SetDefaultExtension(settings.extension), "Cannot set file extension");
    checkResult(dialog->SetTitle(settings.title), "Cannot set file dialog title");
    if (save) checkResult(dialog->SetFileName(L"scene.json"), "Cannot set default scene filename");

    HRESULT result = dialog->Show(glfwGetWin32Window(window));
    if (result == HRESULT_FROM_WIN32(ERROR_CANCELLED)) return std::nullopt;
    checkResult(result, "Cannot display file dialog");

    IShellItem* rawItem = nullptr;
    checkResult(dialog->GetResult(&rawItem), "Cannot get selected file");
    std::unique_ptr<IShellItem, ComRelease> item(rawItem);

    PWSTR rawPath = nullptr;
    checkResult(item->GetDisplayName(SIGDN_FILESYSPATH, &rawPath), "Cannot get selected file path");
    std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> path(rawPath, CoTaskMemFree);
    return std::filesystem::path(path.get());
}
