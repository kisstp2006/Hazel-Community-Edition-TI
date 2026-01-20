#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	uint32_t Identifier_Get(Coral::String inName)
	{
		return Identifier(std::string(inName));
	}

	Coral::Bool32 AssetHandle_IsValid(Handle assetHandle)
	{
		return AssetManager::IsAssetHandleValid(assetHandle);
	}

	uint64_t UUID_Generate()
	{
		return (uint64_t)UUID();
	}

}
