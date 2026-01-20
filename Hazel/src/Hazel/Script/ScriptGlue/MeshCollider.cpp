#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 MeshCollider_IsStaticMesh(Handle meshHandle)
	{
		if (!AssetManager::IsAssetHandleValid(meshHandle))
			return false;

		if (AssetManager::GetAssetType(meshHandle) != AssetType::StaticMesh && AssetManager::GetAssetType(meshHandle) != AssetType::Mesh)
		{
			WarnWithTrace("MeshCollider received AssetHandle to a non-mesh asset?");
			return false;
		}

		return AssetManager::GetAssetType(meshHandle) == AssetType::StaticMesh;
	}
}
