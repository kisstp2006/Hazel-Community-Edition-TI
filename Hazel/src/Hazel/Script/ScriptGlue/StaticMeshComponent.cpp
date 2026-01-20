#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 StaticMeshComponent_GetMesh(uint64_t entityID, Handle* outHandle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<StaticMeshComponent>());

		const auto& meshComponent = entity.GetComponent<StaticMeshComponent>();
		auto mesh = AssetManager::GetAsset<StaticMesh>(meshComponent.StaticMesh);

		if (!mesh)
		{
			ErrorWithTrace("Component has an invalid mesh asset!");
			*outHandle = Handle(0);
			return false;
		}

		*outHandle = meshComponent.StaticMesh;
		return true;
	}

	void StaticMeshComponent_SetMesh(uint64_t entityID, Handle meshHandle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<StaticMeshComponent>());
		auto& meshComponent = entity.GetComponent<StaticMeshComponent>();
		meshComponent.StaticMesh = meshHandle;
	}

	Coral::Bool32 StaticMeshComponent_HasMaterial(uint64_t entityID, int index)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<StaticMeshComponent>());
		const auto& meshComponent = entity.GetComponent<StaticMeshComponent>();
		auto mesh = AssetManager::GetAsset<StaticMesh>(meshComponent.StaticMesh);
		Ref<MaterialTable> materialTable = meshComponent.MaterialTable;
		return (materialTable && materialTable->HasMaterial(index)) || mesh->GetMaterials()->HasMaterial(index);
	}

	Coral::Bool32 StaticMeshComponent_GetMaterial(uint64_t entityID, int index, Handle* outHandle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<StaticMeshComponent>());

		const auto& meshComponent = entity.GetComponent<StaticMeshComponent>();

		Ref<MaterialTable> materialTable = meshComponent.MaterialTable;

		if (materialTable->HasMaterial(index))
		{
			*outHandle = materialTable->GetMaterial(index);
		}
		else
		{
			auto mesh = AssetManager::GetAsset<StaticMesh>(meshComponent.StaticMesh);

			if (!mesh->GetMaterials()->HasMaterial(index))
			{
				*outHandle = Handle(0);
				return false;
			}

			*outHandle = mesh->GetMaterials()->GetMaterial(index);
		}

		return true;
	}

	void StaticMeshComponent_SetMaterial(uint64_t entityID, int index, Handle materialHandle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<StaticMeshComponent>());

		Ref<MaterialTable> materialTable = entity.GetComponent<StaticMeshComponent>().MaterialTable;

		if ((uint32_t)index >= materialTable->GetMaterialCount())
		{
			WarnWithTrace("Material index out of range: {0}. Expected index less than {1}", index, materialTable->GetMaterialCount());
			return;
		}

		materialTable->SetMaterial(index, materialHandle);
	}

	Coral::Bool32 StaticMeshComponent_GetVisible(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<StaticMeshComponent>());
		const auto& meshComponent = entity.GetComponent<StaticMeshComponent>();
		return meshComponent.Visible;
	}

	void StaticMeshComponent_SetVisible(uint64_t entityID, Coral::Bool32 visible)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<StaticMeshComponent>());
		auto& meshComponent = entity.GetComponent<StaticMeshComponent>();
		meshComponent.Visible = visible;
	}
}
