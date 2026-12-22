#pragma once

#include <iostream>

#include "registry.h"
#include "script.h"
#include "LuaBindings.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

struct ScriptSystem {
	void setRegistry(Registry* registry);
	void setInputState(InputState* input);
	void setPhysics(JPH::BodyInterface* bodies);
	void validate(const Script& script);
	void start(Registry& registry);
	void stop(Registry& registry);
	void stop(Registry& registry, Entity entity);
	void replaceScript(Registry& registry, Entity entity, const std::string& path);
	void update(Registry& registry, float dt);
};
