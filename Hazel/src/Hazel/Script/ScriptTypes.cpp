#include "hzpch.h"

#include "Hazel/Asset/Asset.h"
#include "Hazel/Audio/AudioEvents/CommandID.h"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// Verify native type offsets match explicit C# layouting.

/// Vector2.cs
	static_assert(offsetof(glm::vec2, x) == 0);
	static_assert(offsetof(glm::vec2, y) == 4);
	static_assert(sizeof(glm::vec2) == 8);
/// Vector2.cs

/// Vector2i.cs
	static_assert(offsetof(glm::ivec2, x) == 0);
	static_assert(offsetof(glm::ivec2, y) == 4);
	static_assert(sizeof(glm::ivec2) == 8);
/// Vector2i.cs

/// Vector3.cs
	static_assert(offsetof(glm::vec3, x) == 0);
	static_assert(offsetof(glm::vec3, y) == 4);
	static_assert(offsetof(glm::vec3, z) == 8);
	static_assert(sizeof(glm::vec3) == 12);
/// Vector3.cs

/// Vector4.cs
	static_assert(offsetof(glm::vec4, x) == 0);
	static_assert(offsetof(glm::vec4, y) == 4);
	static_assert(offsetof(glm::vec4, z) == 8);
	static_assert(offsetof(glm::vec4, w) == 12);
	static_assert(sizeof(glm::vec4) == 16);
/// Vector4.cs

/// Quaternion.cs
	static_assert(offsetof(glm::quat, x) == 0);
	static_assert(offsetof(glm::quat, y) == 4);
	static_assert(offsetof(glm::quat, z) == 8);
	static_assert(offsetof(glm::quat, w) == 12);
	static_assert(sizeof(glm::quat) == 16);
/// Quaternion.cs

/// Audio.cs
	static_assert(offsetof(Hazel::Audio::CommandID, ID) == 0);
	static_assert(sizeof(Hazel::Audio::CommandID) == 4);
/// Audio.cs

/// AssetHandle.cs
	static_assert(sizeof(Hazel::AssetHandle) == 8);
/// AssetHandle.cs
