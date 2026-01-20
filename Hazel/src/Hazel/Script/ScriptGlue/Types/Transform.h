#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// TODO(Emily): We can probably do codegen for interop types to ensure
//				this layouting code is consistent but it would require more of
//				a rework.

namespace Hazel::InternalCalls {
	struct Transform
	{
		glm::vec3 Translation = glm::vec3(0.0f);
		glm::vec3 Rotation = glm::vec3(0.0f);
		glm::vec3 Scale = glm::vec3(1.0f);
	};

/// Transform.cs
	static_assert(offsetof(InternalCalls::Transform, Translation) == 0);
	static_assert(offsetof(InternalCalls::Transform, Rotation) == 12);
	static_assert(offsetof(InternalCalls::Transform, Scale) == 24);
	static_assert(sizeof(InternalCalls::Transform) == 36);
/// Transform.cs
}
