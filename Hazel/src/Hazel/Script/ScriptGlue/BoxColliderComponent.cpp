#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void BoxColliderComponent_GetHalfSize(uint64_t entityID, glm::vec3* outSize)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<BoxColliderComponent>());

		*outSize = entity.GetComponent<BoxColliderComponent>().HalfSize;
	}

	void BoxColliderComponent_GetOffset(uint64_t entityID, glm::vec3* outOffset)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<BoxColliderComponent>());

		*outOffset = entity.GetComponent<BoxColliderComponent>().Offset;
	}

	Coral::Bool32 BoxColliderComponent_GetMaterial(uint64_t entityID, ColliderMaterial* outMaterial)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<BoxColliderComponent>());

		*outMaterial = entity.GetComponent<BoxColliderComponent>().Material;
		return true;
	}

	void BoxColliderComponent_SetMaterial(uint64_t entityID, ColliderMaterial* inMaterial)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<BoxColliderComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		HZ_CORE_VERIFY(rigidBody);

		for (uint32_t i = 0; i < rigidBody->GetShapeCount(ShapeType::Box); i++)
			rigidBody->GetShape(ShapeType::Box, i)->SetMaterial(*inMaterial);

		entity.GetComponent<BoxColliderComponent>().Material = *inMaterial;
	}
}
