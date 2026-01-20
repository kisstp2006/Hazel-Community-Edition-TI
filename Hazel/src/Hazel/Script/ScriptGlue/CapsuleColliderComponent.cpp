#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	float CapsuleColliderComponent_GetRadius(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CapsuleColliderComponent>());

		return entity.GetComponent<CapsuleColliderComponent>().Radius;
	}

	float CapsuleColliderComponent_GetHeight(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CapsuleColliderComponent>());

		return entity.GetComponent<CapsuleColliderComponent>().HalfHeight;
	}

	void CapsuleColliderComponent_GetOffset(uint64_t entityID, glm::vec3* outOffset)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CapsuleColliderComponent>());

		*outOffset = entity.GetComponent<CapsuleColliderComponent>().Offset;
	}

	Coral::Bool32 CapsuleColliderComponent_GetMaterial(uint64_t entityID, ColliderMaterial* outMaterial)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CapsuleColliderComponent>());

		*outMaterial = entity.GetComponent<CapsuleColliderComponent>().Material;
		return true;
	}

	void CapsuleColliderComponent_SetMaterial(uint64_t entityID, ColliderMaterial* inMaterial)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CapsuleColliderComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		HZ_CORE_VERIFY(rigidBody);

		for (uint32_t i = 0; i < rigidBody->GetShapeCount(ShapeType::Capsule); i++)
			rigidBody->GetShape(ShapeType::Capsule, i)->SetMaterial(*inMaterial);

		entity.GetComponent<CapsuleColliderComponent>().Material = *inMaterial;
	}
}
