#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 MeshColliderComponent_IsMeshStatic(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<MeshColliderComponent>());

		const auto& component = entity.GetComponent<MeshColliderComponent>();
		Ref<MeshColliderAsset> colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(component.ColliderAsset);

		if (!colliderAsset)
		{
			ErrorWithTrace("Invalid collider asset!");
			return false;
		}

		if (!AssetManager::IsAssetHandleValid(colliderAsset->ColliderMesh))
		{
			ErrorWithTrace("Invalid mesh!");
			return false;
		}

		return AssetManager::GetAssetType(colliderAsset->ColliderMesh) == AssetType::StaticMesh;
	}

	Coral::Bool32 MeshColliderComponent_IsColliderMeshValid(uint64_t entityID, Handle meshHandle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<MeshColliderComponent>());

		const auto& component = entity.GetComponent<MeshColliderComponent>();
		Ref<MeshColliderAsset> colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(component.ColliderAsset);

		if (!colliderAsset)
		{
			ErrorWithTrace("Invalid collider asset!");
			return false;
		}

		return meshHandle == colliderAsset->ColliderMesh;
	}

	Coral::Bool32 MeshColliderComponent_GetColliderMesh(uint64_t entityID, Handle* outHandle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<MeshColliderComponent>());

		const auto& component = entity.GetComponent<MeshColliderComponent>();
		Ref<MeshColliderAsset> colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(component.ColliderAsset);

		if (!colliderAsset)
		{
			ErrorWithTrace("Invalid collider asset!");
			return false;
		}

		if (!AssetManager::IsAssetHandleValid(colliderAsset->ColliderMesh))
		{
			ErrorWithTrace("This component doesn't have a valid collider mesh!");
			*outHandle = Handle(0);
			return false;
		}

		*outHandle = colliderAsset->ColliderMesh;
		return true;
	}

	Coral::Bool32 MeshColliderComponent_GetMaterial(uint64_t entityID, ColliderMaterial* outMaterial)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<MeshColliderComponent>());

		*outMaterial = entity.GetComponent<MeshColliderComponent>().Material;
		return true;
	}

	void MeshColliderComponent_SetMaterial(uint64_t entityID, ColliderMaterial* inMaterial)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<MeshColliderComponent>());

		Ref<PhysicsBody> rigidBody = GetRigidBody(entityID);
		HZ_CORE_VERIFY(rigidBody);

		for (uint32_t i = 0; i < rigidBody->GetShapeCount(ShapeType::ConvexMesh); i++)
			rigidBody->GetShape(ShapeType::ConvexMesh, i)->SetMaterial(*inMaterial);

		for (uint32_t i = 0; i < rigidBody->GetShapeCount(ShapeType::TriangleMesh); i++)
			rigidBody->GetShape(ShapeType::TriangleMesh, i)->SetMaterial(*inMaterial);

		entity.GetComponent<MeshColliderComponent>().Material = *inMaterial;
	}
}
