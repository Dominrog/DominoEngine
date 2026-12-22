# **Domino Engine**

The engine architecture is based on an **Entity–Component–System**.

Entities are represented by 32-bit unsigned integers and serve solely as unique identifiers.  
They do not store data themselves, but are associated with one or more components.

Components are plain data containers and are managed by the **registry**, which is also responsible for creating and assigning entity IDs.  
All component logic is implemented in the corresponding **systems**.

Systems operate on specific component types and are updated once per frame.

---

## Scripting

Lua scripts are implemented as components and therefore follow the same lifecycle rules as other components.  
Each script component is processed by a dedicated scripting system.

Scripts provide the following callback methods:

- `onStart()` - called once when the entity is initialized
- `onUpdate(dt)` - called every frame  
  (`dt` is the delta time, i.e. the time elapsed since the previous frame)

Through scripts, component data can be read and modified.
You can either modify component data of the script owner or reference a different entity.
For example, using:

```lua
local targetTransform = getTransform(target)
```

Scripts have access to the InputSystem via lua bindings. The mouse position is available through 
`mouseDX()` and `mouseDY()`. Key bindings are available with the `isDown(...)` method.
For example:

```lua
local dx = input.mouseDX()

if input.isDown("W") then
  ...
end
```

---

## Systems

The engines core systems:

- **CameraSystem**  
  Updates all `Camera` components and computes the corresponding view and projection matrices.

- **InputSystem**  
  Captures all user input (keyboard, mouse, scroll) and updates the `InputState` accordingly. Ensures that current states—such as pressed keys, mouse movement (`dx`, `dy`), and scroll values—are available for scripts or other systems.

- **RenderSystem**  
  Responsible for uploading, updating, and rendering GPU data associated with `Mesh` components.

- **ScriptSystem**  
  Manages Lua bindings and executes all `Script` components during their lifecycle callbacks.

- **TransformSystem**  
  Updates all `Transform` components and propagates spatial changes to dependent systems.

- **PhysicsSystem**
  Uses Jolt for physics.

- **UISystem**
  Provides the ImGui scene and object creation menus during runtime.

---

## Components

The engines core components:

- **Info**  
  Stores metadata associated with an entity.  
  Currently limited to a name.

- **Transform**  
  Contains the spatial data of an entity, including position, rotation, and scale.  
  Available in the script as `transform`.

- **Mesh**  
  Stores all mesh-related data, including VAO, VBO, and EBO handles, as well as the associated vertex and index data.

- **Collider**   
  Stores Jolt collider data.

- **Script**  
  Stores the file path to the associated Lua script.

- **Camera**  
  Contains all data required to define the camera’s position and orientation in world space.    
  Available in the script as `camera`.

- **Shader**  
  Holds a reference to the shader object used for rendering the entity.

---

## Importing mesh data

Meshes can be loaded from glTF 2.0 binary files (`.glb`).  
To import a mesh, create a `MeshLoader` instance (usually already provided by the engine itself) and call:

```cpp
mesh_loader.importMesh("path/to/model.glb")
```

---

## Scenes and runtime editor

Launch `demo` from the build directory. The engine starts with an empty registry. Load an existing scene or create entities in the editor. Press F1 to switch between editor and game input.

The editor uses its own camera. Hold the right mouse button over the 3D viewport to look around and use WASD to fly. The editor camera is independent of the scene and is available even when no scene is loaded. The XZ grid shows the red X axis and blue Z axis at ground level in editor mode.

- **Scene** (left panel) allows saving or loading a JSON scene. On Windows, the native file dialogs open in the project's `scenes` folder. You can also select the active camera.
- **Create Object** (left panel) creates empty entities, mesh objects or cameras with a transform and optional collider, rigid body and Lua script. On Windows, the Mesh and Lua Script file dialogs open in `resources` and `ecs/scripts`, respectively.
- **Inspector** (right panel) opens when an entity is selected in the scene list. Edit components, add missing components or delete the entity. Collider dimensions are configured separately from the visual transform scale.

Physics and Lua callbacks are paused in editor mode. Press F1 to resume simulation and script updates using the current scene state. Newly added or replaced scripts start on entering game mode.

Scenes contain entity IDs, names, the active camera and their component data. Mesh geometry is stored in the scene. Shader and Lua files are referenced by their paths, relative to the engine's working directory when using relative paths. OpenGL handles, Jolt bodies and Lua states are recreated when loading a scene.

## Demo game - Cargo Push

Load `scenes/CargoPush.json` through the Scene menu and press F1 to play. Move the blue player with **WASD** and push all three orange physics crates into the green delivery bay. The three progress markers turn green as crates are delivered. A green trophy appears when all three are in the bay and the game is won.

Press F1 to return to the editor and reload CargoPush.json to restart. The scene uses the existing camera, mesh, shader, collider, rigid body and Lua script components. Its gameplay logic is in `ecs/scripts/CargoPush.lua`.

## Building (Windows, GCC/MinGW)

With GCC, G++, CMake and MinGW Makefiles available on PATH, run:

```sh
cmake --preset mingw
cmake --build --preset mingw
```

The Release build produces `build/demo.exe` with GLFW, Jolt, Lua and the compiler runtime linked statically. CMake intermediates are stored in `.cmake-build/`. Launch the executable from the `build` directory so it can access the project's resources, shaders, scripts and scenes.

---

## Work in progress

### high priority


### low priority

- add material component allowing to add a color and a texture to the mesh

## Issues


## Third-Party

- GLFW, GLAD, GLM, Dear ImGui, Lua, tinygltf, stb_image, FastNoiseLite, KHR, JoltPhysics
