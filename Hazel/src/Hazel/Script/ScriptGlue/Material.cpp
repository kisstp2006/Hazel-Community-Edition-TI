#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void Material_GetAlbedoColor(uint64_t entityID, Handle meshHandle, Handle materialHandle, glm::vec3* outAlbedoColor)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.GetAlbedoColor", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
		{
			*outAlbedoColor = glm::vec3(1.0f, 0.0f, 1.0f);
			return;
		}

		*outAlbedoColor = materialInstance->GetAlbedoColor();
	}

	void Material_SetAlbedoColor(uint64_t entityID, Handle meshHandle, Handle materialHandle, glm::vec3* inAlbedoColor)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.SetAlbedoColor", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return;

		materialInstance->SetAlbedoColor(*inAlbedoColor);
	}

	float Material_GetMetalness(uint64_t entityID, Handle meshHandle, Handle materialHandle)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.GetMetalness", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return 0.0f;

		return materialInstance->GetMetalness();
	}

	void Material_SetMetalness(uint64_t entityID, Handle meshHandle, Handle materialHandle, float inMetalness)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.SetMetalness", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return;

		materialInstance->SetMetalness(inMetalness);
	}

	float Material_GetRoughness(uint64_t entityID, Handle meshHandle, Handle materialHandle)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.GetRoughness", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return 0.0f;

		return materialInstance->GetRoughness();
	}

	void Material_SetRoughness(uint64_t entityID, Handle meshHandle, Handle materialHandle, float inRoughness)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.SetRoughness", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return;

		materialInstance->SetRoughness(inRoughness);
	}

	float Material_GetEmission(uint64_t entityID, Handle meshHandle, Handle materialHandle)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.GetEmission", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return 0.0f;

		return materialInstance->GetEmission();
	}

	void Material_SetEmission(uint64_t entityID, Handle meshHandle, Handle materialHandle, float inEmission)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.SetEmission", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return;

		materialInstance->SetEmission(inEmission);
	}

	void Material_SetFloat(uint64_t entityID, Handle meshHandle, Handle materialHandle, Coral::String inUniform, float value)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.Set", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return;

		std::string uniformName = inUniform;
		if (uniformName.empty())
		{
			WarnWithTrace("Cannot set uniform with empty name!");
			return;
		}

		materialInstance->GetMaterial()->Set(uniformName, value);
	}

	void Material_SetVector3(uint64_t entityID, Handle meshHandle, Handle materialHandle, Coral::String inUniform, glm::vec3* inValue)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.Set", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return;

		std::string uniformName = inUniform;
		if (uniformName.empty())
		{
			WarnWithTrace("Cannot set uniform with empty name!");
			return;
		}

		materialInstance->GetMaterial()->Set(uniformName, *inValue);
	}

	void Material_SetVector4(uint64_t entityID, Handle meshHandle, Handle materialHandle, Coral::String inUniform, glm::vec4* inValue)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.Set", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return;

		std::string uniformName = inUniform;
		if (uniformName.empty())
		{
			WarnWithTrace("Cannot set uniform with empty name!");
			return;
		}

		materialInstance->GetMaterial()->Set(uniformName, *inValue);
	}

	void Material_SetTexture(uint64_t entityID, Handle meshHandle, Handle materialHandle, Coral::String inUniform, Handle inTexture)
	{
		Ref<MaterialAsset> materialInstance = GetMaterialAsset("Material.Set", entityID, meshHandle, materialHandle);

		if (materialInstance == nullptr)
			return;

		std::string uniformName = inUniform;
		if (uniformName.empty())
		{
			WarnWithTrace("Cannot set uniform with empty name!");
			return;
		}

		Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(inTexture);

		if (!texture)
		{
			ErrorWithTrace("Tried to set an invalid texture instance");
			return;
		}

		materialInstance->GetMaterial()->Set(uniformName, texture);
	}
}
