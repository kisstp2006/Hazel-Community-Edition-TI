#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 MeshComponent_GetMesh(uint64_t entityID, Handle* outHandle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		if (entity.HasComponent<SubmeshComponent>())
		{
			const auto& meshComponent = entity.GetComponent<SubmeshComponent>();
			auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);

			if (!mesh)
			{
				ErrorWithTrace("Component has an invalid mesh asset!");
				*outHandle = Handle(0);
				return false;
			}

			*outHandle = meshComponent.Mesh;
			return true;

		}

		ErrorWithTrace("This message should never appear. If it does it means the engine is broken.");
		*outHandle = Handle(0);
		return false;
	}

	void MeshComponent_SetMesh(uint64_t entityID, Handle meshHandle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SubmeshComponent>());
		auto& meshComponent = entity.GetComponent<SubmeshComponent>();
		meshComponent.Mesh = meshHandle;
	}

	Coral::Bool32 MeshComponent_GetVisible(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SubmeshComponent>());
		const auto& meshComponent = entity.GetComponent<SubmeshComponent>();
		return meshComponent.Visible;
	}

	void MeshComponent_SetVisible(uint64_t entityID, Coral::Bool32 visible)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SubmeshComponent>());
		auto& meshComponent = entity.GetComponent<SubmeshComponent>();
		meshComponent.Visible = visible;
	}

	Coral::Bool32 MeshComponent_HasMaterial(uint64_t entityID, int index)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SubmeshComponent>());
		const auto& meshComponent = entity.GetComponent<SubmeshComponent>();
		auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);
		Ref<MaterialTable> materialTable = meshComponent.MaterialTable;
		return (materialTable && materialTable->HasMaterial(index)) || mesh->GetMaterials()->HasMaterial(index);
	}

	Coral::Bool32 MeshComponent_GetMaterial(uint64_t entityID, int index, Handle* outHandle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SubmeshComponent>());

		const auto& meshComponent = entity.GetComponent<SubmeshComponent>();

		Ref<MaterialTable> materialTable = meshComponent.MaterialTable;

		if (materialTable->HasMaterial(index))
		{
			*outHandle = materialTable->GetMaterial(index);
		}
		else
		{
			auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh);

			if (!mesh->GetMaterials()->HasMaterial(index))
			{
				*outHandle = Handle(0);
				return false;
			}

			*outHandle = mesh->GetMaterials()->GetMaterial(index);
		}

		return true;
	}

	Coral::Bool32 MeshComponent_GetIsRigged(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SubmeshComponent>());

		auto& meshComponent = entity.GetComponent<SubmeshComponent>();
		if(auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh); mesh)
		{
			if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
			{
				return meshSource->IsSubmeshRigged(meshComponent.SubmeshIndex);
			}
		}
		return false;
	}
}
