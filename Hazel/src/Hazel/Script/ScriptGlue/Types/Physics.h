#pragma once

#include <Coral/Array.hpp>
#include <Coral/Type.hpp>

#include <glm/glm.hpp>

namespace Hazel::InternalCalls {
	struct RaycastData {
		glm::vec3 Origin;
		glm::vec3 Direction;
		float MaxDistance;
		float Padding;
		Coral::Array<Coral::ReflectionType> RequiredComponentTypes;
		Coral::Array<uint64_t> ExcludeEntities;
	};

/// Physics.cs
	static_assert(offsetof(RaycastData, Origin) == 0);
	static_assert(offsetof(RaycastData, Direction) == 12);
	static_assert(offsetof(RaycastData, MaxDistance) == 24);
	static_assert(offsetof(RaycastData, RequiredComponentTypes) == 32);
	static_assert(offsetof(RaycastData, ExcludeEntities) == 64);
	static_assert(sizeof(RaycastData) == 96);
/// Physics.cs

	struct ShapeQueryData {
		glm::vec3 Origin;
		glm::vec3 Direction;
		float MaxDistance;
		float Padding;
		Coral::ManagedObject ShapeDataInstance;
		Coral::Array<Coral::ReflectionType> RequiredComponentTypes;
		Coral::Array<uint64_t> ExcludeEntities;
	};

/// Physics.cs
	static_assert(offsetof(ShapeQueryData, Origin) == 0);
	static_assert(offsetof(ShapeQueryData, Direction) == 12);
	static_assert(offsetof(ShapeQueryData, MaxDistance) == 24);
	static_assert(offsetof(ShapeQueryData, ShapeDataInstance) == 32);
	static_assert(offsetof(ShapeQueryData, RequiredComponentTypes) == 48);
	static_assert(offsetof(ShapeQueryData, ExcludeEntities) == 80);
	static_assert(sizeof(ShapeQueryData) == 112);
/// Physics.cs

	struct SceneQueryHitInterop {
		uint64_t HitEntity = 0;
		glm::vec3 Position = glm::vec3(0.0f);
		glm::vec3 Normal = glm::vec3(0.0f);
		float Distance = 0.0f;
		float Padding;
		Coral::ManagedObject HitCollider;
	};

/// Physics.cs
	static_assert(offsetof(SceneQueryHitInterop, HitEntity) == 0);
	static_assert(offsetof(SceneQueryHitInterop, Position) == 8);
	static_assert(offsetof(SceneQueryHitInterop, Normal) == 20);
	static_assert(offsetof(SceneQueryHitInterop, Distance) == 32);
	static_assert(offsetof(SceneQueryHitInterop, HitCollider) == 40);
	static_assert(sizeof(SceneQueryHitInterop) == 56);
/// Physics.cs

	struct RaycastData2D {
		glm::vec2 Origin;
		glm::vec2 Direction;
		float MaxDistance;
		float Padding;
		Coral::Array<Coral::ReflectionType> RequiredComponentTypes;
	};

/// Physics2D.cs
	static_assert(offsetof(RaycastData2D, Origin) == 0);
	static_assert(offsetof(RaycastData2D, Direction) == 8);
	static_assert(offsetof(RaycastData2D, MaxDistance) == 16);
	static_assert(offsetof(RaycastData2D, RequiredComponentTypes) == 24);
	static_assert(sizeof(RaycastData2D) == 56);
/// Physics2D.cs

	struct ScriptRaycastHit2D {
		uint64_t EntityID;
		glm::vec2 Position;
		glm::vec2 Normal;
		float Distance;
	};

/// Physics2D.cs
	static_assert(offsetof(ScriptRaycastHit2D, EntityID) == 0);
	static_assert(offsetof(ScriptRaycastHit2D, Position) == 8);
	static_assert(offsetof(ScriptRaycastHit2D, Normal) == 16);
	static_assert(offsetof(ScriptRaycastHit2D, Distance) == 24);
	static_assert(sizeof(ScriptRaycastHit2D) == 32);
/// Physics2D.cs
}
