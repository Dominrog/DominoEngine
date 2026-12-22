#include "UISystem.h"
#include "engine.h"
#include "EntityBuilder.h"
#ifdef _WIN32
#include "FileDialog.h"
#else
#include "misc/cpp/imgui_stdlib.h"
#endif
#include <algorithm>
#include <cfloat>
#include <stdexcept>

namespace {
    constexpr ImGuiWindowFlags panelFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;

#ifdef _WIN32
    std::string utf8Path(const std::filesystem::path& path) {
        const auto text = path.generic_u8string();
        return std::string(text.begin(), text.end());
    }
#endif
}

#ifdef _WIN32
    bool UISystem::chooseAsset(Engine& engine, FileDialogType type, std::string& path, std::string& status) {
        bool selectedFile = false;
        try {
            if (auto selected = selectFile(engine.window, type)) {
                std::error_code error;
                const auto relative = std::filesystem::relative(*selected, std::filesystem::current_path(), error);
                path = utf8Path(!error && !relative.empty() ? relative : *selected);
                status.clear();
                selectedFile = true;
            }
        } catch (const std::exception& e) { status = e.what(); }
        engine.last_frame = glfwGetTime();
        engine.input_state.first_mouse = true;
        return selectedFile;
    }

    void UISystem::assetName(const std::string& path) {
        if (path.empty()) {
            ImGui::TextDisabled("None");
            return;
        }
        const auto filename = utf8Path(std::filesystem::path(std::u8string(path.begin(), path.end())).filename());
        ImGui::TextWrapped("%s", filename.c_str());
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", path.c_str());
    }
#endif

void UISystem::init()
{
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.FontSizeBase = 16.0f;
    const char* fontPath = "../extern/imgui/misc/fonts/DroidSans.ttf";
    if (std::filesystem::is_regular_file(fontPath))
        ImGui::GetIO().FontDefault = ImGui::GetIO().Fonts->AddFontFromFileTTF(fontPath, style.FontSizeBase);
    style.WindowPadding = ImVec2(12, 12);
    style.FramePadding = ImVec2(8, 5);
    style.ItemSpacing = ImVec2(8, 8);
    style.WindowBorderSize = 1.0f;
    style.WindowRounding = 0.0f;
    style.ChildRounding = 0.0f;
    style.FrameRounding = 0.0f;
    style.GrabRounding = 0.0f;
    style.PopupRounding = 0.0f;
    style.ScrollbarRounding = 0.0f;
    style.TabRounding = 0.0f;
    style.SeparatorTextBorderSize = 1.0f;

    auto* colors = style.Colors;
    for (int i = 0; i < ImGuiCol_COUNT; ++i) {
        const float gray = colors[i].x * 0.2126f + colors[i].y * 0.7152f + colors[i].z * 0.0722f;
        colors[i] = ImVec4(gray, gray, gray, colors[i].w);
    }
    auto gray = [](float value) { return ImVec4(value, value, value, 1.0f); };
    colors[ImGuiCol_Text]              = gray(0.91f);
    colors[ImGuiCol_TextDisabled]      = gray(0.58f);
    colors[ImGuiCol_WindowBg]          = gray(0.12f);
    colors[ImGuiCol_ChildBg]           = colors[ImGuiCol_WindowBg];
    colors[ImGuiCol_PopupBg]           = gray(0.16f);
    colors[ImGuiCol_Border]            = gray(0.27f);
    colors[ImGuiCol_TitleBg]           = gray(0.17f);
    colors[ImGuiCol_TitleBgActive]     = colors[ImGuiCol_TitleBg];
    colors[ImGuiCol_FrameBg]           = gray(0.19f);
    colors[ImGuiCol_FrameBgHovered]    = gray(0.25f);
    colors[ImGuiCol_FrameBgActive]     = gray(0.31f);
    colors[ImGuiCol_Button]            = gray(0.24f);
    colors[ImGuiCol_ButtonHovered]     = gray(0.32f);
    colors[ImGuiCol_ButtonActive]      = gray(0.38f);
    colors[ImGuiCol_Header]            = colors[ImGuiCol_Button];
    colors[ImGuiCol_HeaderHovered]     = colors[ImGuiCol_ButtonHovered];
    colors[ImGuiCol_HeaderActive]      = colors[ImGuiCol_ButtonActive];
    colors[ImGuiCol_Tab]               = colors[ImGuiCol_TitleBg];
    colors[ImGuiCol_TabHovered]        = colors[ImGuiCol_ButtonHovered];
    colors[ImGuiCol_TabSelected]       = colors[ImGuiCol_Button];
    colors[ImGuiCol_TabSelectedOverline] = colors[ImGuiCol_ButtonActive];
    colors[ImGuiCol_TabDimmed]         = colors[ImGuiCol_TitleBg];
    colors[ImGuiCol_TabDimmedSelected] = colors[ImGuiCol_Button];
    colors[ImGuiCol_CheckMark]         = gray(0.78f);
    colors[ImGuiCol_SliderGrab]        = colors[ImGuiCol_CheckMark];
    colors[ImGuiCol_SliderGrabActive]  = colors[ImGuiCol_CheckMark];
    colors[ImGuiCol_Separator]         = colors[ImGuiCol_Border];
}

glm::vec2 UISystem::panelWidths(float windowWidth) const
{
    if (!editorMode) return glm::vec2(0.0f);
    return {std::min(320.0f, windowWidth * 0.28f), std::min(360.0f, windowWidth * 0.34f)};
}

void UISystem::updateInput(GLFWwindow* window, InputState& input)
{
    bool pressed = glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS;
    if (pressed && !togglePressed) {
        editorMode = !editorMode;
        glfwSetInputMode(window, GLFW_CURSOR, editorMode ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
        input.first_mouse = true;
        input.mouse_dx = input.mouse_dy = 0.0f;
    }
    togglePressed = pressed;

}

void UISystem::update(Engine& engine)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    if (editorMode) {
        const auto widths = panelWidths(viewport->Size.x);
        ImGui::SetNextWindowPos(viewport->Pos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(widths.x, viewport->Size.y), ImGuiCond_Always);
        leftPanel(engine);
        ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + viewport->Size.x - widths.y, viewport->Pos.y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(widths.y, viewport->Size.y), ImGuiCond_Always);
        rightPanel(engine);
    } else {
        ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + 12, viewport->Pos.y + 12), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.85f);
        ImGui::Begin("Game Info", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
        ImGui::Text("FPS: %i   |   F1 - Editor mode", global_fps);
        ImGui::End();
    }
}

void UISystem::leftPanel(Engine& engine)
{
    if (ImGui::Begin("Scene", nullptr, panelFlags | ImGuiWindowFlags_NoTitleBar)) {
        if (ImGui::BeginTabBar("SceneTabs")) {
            const auto sceneFlags = selectSceneTab ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
            selectSceneTab = false;
            if (ImGui::BeginTabItem("Scene", nullptr, sceneFlags)) {
                sceneMenu(engine);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Create Object")) {
                objectMenu(engine);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();
}

void UISystem::sceneMenu(Engine& engine)
{
#ifndef _WIN32
    ImGui::InputText("File", scenePath, sizeof(scenePath));
#endif
    const float buttonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ImGui::Button("Save...", ImVec2(buttonWidth, 0))) {
        try {
#ifdef _WIN32
            if (auto path = selectFile(engine.window, FileDialogType::SaveScene)) {
                engine.saveScene(*path);
                sceneStatus = "Scene saved.";
            }
#else
            engine.saveScene(scenePath);
            sceneStatus = "Scene saved.";
#endif
        } catch (const std::exception& e) { sceneStatus = e.what(); }
        engine.last_frame = glfwGetTime();
        engine.input_state.first_mouse = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Load...", ImVec2(buttonWidth, 0))) {
        try {
#ifdef _WIN32
            if (auto path = selectFile(engine.window, FileDialogType::LoadScene)) {
                pendingLoadPath = *path;
                ImGui::OpenPopup("Load scene?");
            }
#else
            pendingLoadPath = scenePath;
            ImGui::OpenPopup("Load scene?");
#endif
        } catch (const std::exception& e) { sceneStatus = e.what(); }
        engine.last_frame = glfwGetTime();
        engine.input_state.first_mouse = true;
    }
    if (ImGui::BeginPopupModal("Load scene?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Replace the current scene with the selected file?");
        if (ImGui::Button("Load")) {
            try {
                engine.loadScene(pendingLoadPath);
                sceneStatus = "Scene loaded.";
            } catch (const std::exception& e) { sceneStatus = e.what(); }
            engine.last_frame = glfwGetTime();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (!sceneStatus.empty()) ImGui::TextWrapped("%s", sceneStatus.c_str());

    const auto heading = "Entities (" + std::to_string(engine.registry.entities.size()) + ")";
    ImGui::SeparatorText(heading.c_str());
    const float footerHeight = ImGui::GetFrameHeightWithSpacing() * 4.0f;
    if (ImGui::BeginChild("EntityList", ImVec2(0, -footerHeight))) {
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(5, 7));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 4));
        if (ImGui::BeginTable("Entities", 2, ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Camera", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("Set active").x + 16);
            for (const auto& [name, id] : engine.registry.entities) {
                ImGui::PushID(name.c_str());
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const float nameWidth = ImGui::GetContentRegionAvail().x;
                if (ImGui::Selectable(name.c_str(), selectedEntity == id)) selectEntity(engine, id);
                if (ImGui::CalcTextSize(name.c_str()).x > nameWidth && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                    ImGui::SetTooltip("%s", name.c_str());
                ImGui::TableSetColumnIndex(1);
                if (engine.registry.has<Camera>(id) && engine.registry.has<Transform>(id)) {
                    if (engine.camera_entity == id) ImGui::TextDisabled("Active");
                    else if (ImGui::SmallButton("Set active")) engine.camera_entity = id;
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::PopStyleVar(2);
    }
    ImGui::EndChild();
    ImGui::Separator();
    ImGui::Text("FPS: %i", global_fps);
    const auto& p = engine.editorCamera.getPosition();
    ImGui::Text("Editor camera: %.1f, %.1f, %.1f", p.x, p.y, p.z);
    ImGui::TextDisabled("RMB + WASD - Fly");
    ImGui::TextDisabled("Physics paused | F1 - Game mode");
}

void UISystem::rightPanel(Engine& engine)
{
    if (ImGui::Begin("Inspector", nullptr, panelFlags)) inspectorMenu(engine);
    ImGui::End();
}

void UISystem::objectMenu(Engine& engine)
{
    const float footerHeight = ImGui::GetFrameHeightWithSpacing() * (objectStatus.empty() ? 1.0f : 2.5f);
    if (ImGui::BeginChild("ObjectFields", ImVec2(0, -footerHeight))) {
        const float labelWidth = std::max(ImGui::CalcTextSize("Rotation (deg)").x,
            ImGui::CalcTextSize("Half extents").x) + ImGui::GetStyle().ItemInnerSpacing.x;
        ImGui::PushItemWidth(std::max(40.0f, ImGui::GetContentRegionAvail().x - labelWidth));
        ImGui::InputText("Name", entityName, sizeof(entityName));
        ImGui::Combo("Type", &objectType, "Empty\0Mesh\0Camera\0");

        ImGui::SeparatorText("Transform");
        ImGui::InputFloat3("Position", &position.x);
        if (objectType == 2) {
            ImGui::InputFloat("Yaw", &cameraYaw);
            ImGui::SliderFloat("Pitch", &cameraPitch, -89.0f, 89.0f);
        } else ImGui::InputFloat3("Rotation (deg)", &rotation.x, "%.2f");
        ImGui::InputFloat3("Scale", &scale.x);

        ImGui::SeparatorText("Assets");
        if (objectType == 1) {
#ifdef _WIN32
            if (ImGui::Button("Choose Mesh...", ImVec2(-FLT_MIN, 0)))
                chooseAsset(engine, FileDialogType::Mesh, meshPath, objectStatus);
            assetName(meshPath);
#else
            ImGui::InputText("Mesh (.glb)", &meshPath);
#endif
        }
#ifdef _WIN32
        const bool hasScript = !scriptPath.empty();
        float scriptButtonWidth = ImGui::GetContentRegionAvail().x;
        if (hasScript) scriptButtonWidth -= ImGui::CalcTextSize("Clear").x +
            2 * ImGui::GetStyle().FramePadding.x + ImGui::GetStyle().ItemSpacing.x;
        if (ImGui::Button("Choose Lua Script...", ImVec2(scriptButtonWidth, 0)))
            chooseAsset(engine, FileDialogType::LuaScript, scriptPath, objectStatus);
        if (hasScript) {
            ImGui::SameLine();
            if (ImGui::Button("Clear")) scriptPath.clear();
        }
        assetName(scriptPath);
#else
        ImGui::InputText("Lua script", &scriptPath);
#endif

        ImGui::SeparatorText("Physics");
        ImGui::Checkbox("Collider", &addCollider);
        if (addCollider) {
            ImGui::Combo("Shape", &colliderType, "Box\0Sphere\0Capsule\0");
            if (colliderType == 0) ImGui::InputFloat3("Half extents", &halfExtents.x);
            else ImGui::InputFloat("Radius", &radius);
            if (colliderType == 2) ImGui::InputFloat("Half height", &halfHeight);
            ImGui::Checkbox("Trigger", &trigger);
            ImGui::Checkbox("RigidBody", &addRigidBody);
            if (addRigidBody) {
                ImGui::Combo("Motion", &motionType, "Static\0Kinematic\0Dynamic\0");
                if (motionType == 2) ImGui::InputFloat("Mass", &mass);
            }
        }
        ImGui::PopItemWidth();
    }
    ImGui::EndChild();

    if (ImGui::Button("Create Object", ImVec2(-FLT_MIN, 0))) {
        try {
            createObject(engine);
            objectStatus = "Entity created.";
            selectSceneTab = true;
        } catch (const std::exception& e) { objectStatus = e.what(); }
    }
    if (!objectStatus.empty()) ImGui::TextWrapped("%s", objectStatus.c_str());
}

void UISystem::createObject(Engine& engine)
{
    Mesh mesh;
    if (objectType == 1) {
        mesh = engine.mesh_loader.importMesh(meshPath);
        if (!mesh.is_imported) throw std::runtime_error("Cannot import mesh");
    }

    EntityBuilder builder(engine.registry, entityName[0] ? entityName : "Entity");
    Entity entity = builder.build();
    try {
        Transform transform;
        transform.position = position;
        transform.rotation = rotation;
        transform.rotationQ = glm::quat(glm::radians(rotation));
        transform.scale = scale;
        builder.with(transform);
        if (objectType == 1) {
            builder.with(std::move(mesh)).with(Shader{
                .vertexPath = "../shaders/objectShader.vs",
                .fragmentPath = "../shaders/objectShader.fs"
            }).with(Material{});
        }
        if (objectType == 2) builder.with(Camera{.yaw = cameraYaw, .pitch = cameraPitch});
        if (addCollider) {
            Collider collider;
            collider.type = static_cast<ColliderType>(colliderType);
            collider.halfExtents = halfExtents;
            collider.radius = radius;
            collider.halfHeight = halfHeight;
            collider.trigger = trigger;
            builder.with(collider);
            if (addRigidBody) {
                RigidBody body;
                body.motionType = static_cast<JPH::EMotionType>(motionType);
                body.mass = mass;
                builder.with(body);
            }
        }
        if (!scriptPath.empty()) builder.with(Script{.lua_file = scriptPath});

        engine.prepareEntity(engine.registry, entity);
        if (objectType == 2 && engine.camera_entity == 0) engine.camera_entity = entity;
        selectEntity(engine, entity);
    } catch (...) {
        engine.removeEntity(entity);
        throw;
    }
}
