#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 StaticMesh_GetMaterialByIndex(Handle meshHandle, int index, Handle* outHandle)
	{
		if (!AssetManager::IsAssetValid(meshHandle))
		{
			ErrorWithTrace("Invalid Mesh instance!");
			*outHandle = Handle(0);
			return false;
		}

		Ref<StaticMesh> mesh = AssetManager::GetAsset<StaticMesh>(meshHandle);

		Ref<MaterialTable> materialTable = mesh->GetMaterials();
		if (materialTable == nullptr)
		{
			ErrorWithTrace("Mesh has no materials!");
			*outHandle = Handle(0);
			return false;
		}

		if (materialTable->GetMaterialCount() == 0)
		{
			*outHandle = Handle(0);
			return false;
		}

		if ((uint32_t)index >= materialTable->GetMaterialCount())
		{
			ErrorWithTrace("Material index out of range. Index: {0}, MaxIndex: {1}", index, materialTable->GetMaterialCount() - 1);
			*outHandle = Handle(0);
			return false;
		}

		*outHandle = materialTable->GetMaterial(index);
		return true;
	}

	int StaticMesh_GetMaterialCount(Handle meshHandle)
	{
		if (!AssetManager::IsAssetValid(meshHandle))
		{
			ErrorWithTrace("Invalid Mesh instance!");
			return 0;
		}

		Ref<StaticMesh> mesh = AssetManager::GetAsset<StaticMesh>(meshHandle);
		Ref<MaterialTable> materialTable = mesh->GetMaterials();
		if (materialTable == nullptr)
			return 0;

		return materialTable->GetMaterialCount();
	}
}
