#pragma once

#include "json.hpp"
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/MotionType.h>

namespace JPH{
	NLOHMANN_JSON_SERIALIZE_ENUM(EMotionType, {
		{static_cast<EMotionType>(-1), nullptr},
		{EMotionType::Static, "Static"},
		{EMotionType::Kinematic, "Kinematic"},
		{EMotionType::Dynamic, "Dynamic"}
	})
}
