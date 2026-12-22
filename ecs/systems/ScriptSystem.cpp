#include "ScriptSystem.h"
#include <stdexcept>

void ScriptSystem::setRegistry(Registry* registry)
{
  lua_setRegistry(registry);
}

void ScriptSystem::setInputState(InputState* input)
{
  lua_setInput(input);
}

void ScriptSystem::setPhysics(JPH::BodyInterface* bodies)
{
  lua_setPhysics(bodies);
}

void ScriptSystem::validate(const Script& script)
{
  if (script.lua_file.empty()) return;
  auto* state = luaL_newstate();
  if (!state) throw std::runtime_error("Cannot create Lua state");
  if (luaL_loadfile(state, script.lua_file.c_str()) != LUA_OK) {
    std::string error = lua_tostring(state, -1);
    lua_close(state);
    throw std::runtime_error(error);
  }
  lua_close(state);
}

void ScriptSystem::start(Registry& registry)
{
  for (auto e : registry.view<Script>())
  {
    auto& sc = registry.get<Script>(e);

    if (sc.lua_file.empty() || sc.lua_state)  continue;

    sc.lua_state = luaL_newstate();
    if (!sc.lua_state) {
      printf("Cannot create Lua state (%s)\n", sc.lua_file.c_str());
      continue;
    }
    luaL_openlibs(sc.lua_state);

    lua_register(sc.lua_state, "getTransform", l_getTransform);

    lua_getglobal(sc.lua_state, "entity");
    lua_pushinteger(sc.lua_state, (int)e);  
    lua_getglobal(sc.lua_state, "getTransform"); 
    lua_pushinteger(sc.lua_state, (int)e);  
    lua_call(sc.lua_state, 1, 1);
    lua_setglobal(sc.lua_state, "transform"); 

    lua_register(sc.lua_state, "getCamera", l_getCamera);

    lua_getglobal(sc.lua_state, "getCamera");
    lua_pushinteger(sc.lua_state, (int)e);
    lua_call(sc.lua_state, 1, 1);
    lua_setglobal(sc.lua_state, "camera");

    lua_newtable(sc.lua_state);
    lua_pushcfunction(sc.lua_state, l_input_isDown);
    lua_setfield(sc.lua_state, -2, "isDown");
    
    lua_pushcfunction(sc.lua_state, l_input_mouseDX);
    lua_setfield(sc.lua_state, -2, "mouseDX");

    lua_pushcfunction(sc.lua_state, l_input_mouseDY);
    lua_setfield(sc.lua_state, -2, "mouseDY");
    lua_setglobal(sc.lua_state, "input");

    lua_register(sc.lua_state, "getEntity", l_getEntity);

    lua_register(sc.lua_state, "setVelocity", l_setVelocity);

    lua_pushinteger(sc.lua_state, (lua_Integer)e);
    lua_setglobal(sc.lua_state, "self");

    if (luaL_dofile(sc.lua_state, sc.lua_file.c_str()) != LUA_OK) {
      printf("Lua load error (%s): %s\n", sc.lua_file.c_str(), lua_tostring(sc.lua_state, -1));
      lua_pop(sc.lua_state, 1);
      continue;
    }

    lua_getglobal(sc.lua_state, "onStart");
    if (lua_isfunction(sc.lua_state, -1))
      sc.onStartRef = luaL_ref(sc.lua_state, LUA_REGISTRYINDEX);
    else
      lua_pop(sc.lua_state, 1);

    lua_getglobal(sc.lua_state, "onUpdate");
    if (lua_isfunction(sc.lua_state, -1))
      sc.onUpdateRef = luaL_ref(sc.lua_state, LUA_REGISTRYINDEX);
    else
      lua_pop(sc.lua_state, 1);

    if (sc.onStartRef != LUA_NOREF) {
      lua_rawgeti(sc.lua_state, LUA_REGISTRYINDEX, sc.onStartRef);
      lua_pushinteger(sc.lua_state, (int)e);

      if (lua_pcall(sc.lua_state, 1, 0, 0) != LUA_OK) {
        printf("Lua onStart error: %s\n", lua_tostring(sc.lua_state, -1));
        lua_pop(sc.lua_state, 1);
      }
    }
  }
}

void ScriptSystem::stop(Registry& registry)
{
  for (auto e : registry.view<Script>()) stop(registry, e);
}

void ScriptSystem::stop(Registry& registry, Entity entity)
{
  auto& sc = registry.get<Script>(entity);
  if (sc.lua_state) lua_close(sc.lua_state);
  sc.lua_state = nullptr;
  sc.onStartRef = sc.onUpdateRef = LUA_NOREF;
}

void ScriptSystem::replaceScript(Registry& registry, Entity entity, const std::string& path)
{
  Script replacement{.lua_file = path};
  validate(replacement);
  stop(registry, entity);
  registry.get<Script>(entity) = std::move(replacement);
}

void ScriptSystem::update(Registry& registry, float dt)
{
	for (auto e : registry.view<Script>())
  {
    auto& sc = registry.get<Script>(e);
    if (sc.onUpdateRef == LUA_NOREF) continue;

    lua_rawgeti(sc.lua_state, LUA_REGISTRYINDEX, sc.onUpdateRef);
    lua_pushnumber(sc.lua_state, dt);

    if (lua_pcall(sc.lua_state, 1, 0, 0) != LUA_OK) {
      printf("Lua onUpdate error: %s\n", lua_tostring(sc.lua_state, -1));
      lua_pop(sc.lua_state, 1);
    }
  }
}
