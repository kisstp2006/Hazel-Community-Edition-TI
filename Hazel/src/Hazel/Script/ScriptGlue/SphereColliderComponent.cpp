#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	float SphereColliderComponent_GetRadius(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SphereColliderComponent>());
		return entity.GetComponent<SphereColliderComponent>().Radius;
	}

	void SphereColliderComponent_GetOffset(uint64_t entityID, glm::vec3* outOffset)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SphereColliderComponent>());

		*outOffset = entity.GetComponent<SphereColliderComponent>().Offset;
	}

	Coral::Bool32 SphereColliderComponent_GetMaterial(uint64_t entityID, ColliderMaterial* outMaterial)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SphereColliderComponent>());

		*outMaterial = entity.GetComponent<SphereColliderComponent>().Material;
		return true;
	}

	void SphereColliderComponent_SetMaterial(uint64_t entityID, ColliderMaterial* inMaterial)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SphereColliderComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		HZ_CORE_VERIFY(rigidBody);

		for (uint32_t i = 0; i < rigidBody->GetShapeCount(ShapeType::Sphere); i++)
			rigidBody->GetShape(ShapeType::Sphere, i)->SetMaterial(*inMaterial);

		entity.GetComponent<SphereColliderComponent>().Material = *inMaterial;
	}
}
