#include "hzpch.h"

#ifdef HZ_HEADLESS

#include "AnimationGraphAssetSerializer.h"

#include "Hazel/Animation/AnimationGraphAsset.h"
#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Serialization/FileStream.h"
#include "Hazel/Serialization/MemoryStream.h"
#include "Hazel/Utilities/SerializationMacros.h"
#include "Hazel/Utilities/YAMLSerializationHelpers.h"

#include <choc/text/choc_JSON.h>
#include <yaml-cpp/yaml.h>

#include <base64.hpp>

namespace AG = Hazel::AnimationGraph;


namespace Hazel {

	//
	// This is the headless implementation.  For non-headless, see AnimationGraphAssetSerializer_editor.cpp
	//

	std::string SerializeToYAML(Ref<AnimationGraphAsset> graph)
	{
		HZ_CORE_ASSERT(false, "Serialization of AnimationGraphAsset is not supported in headless build!");
		return {};
	}


	bool DeserializeFromYAML(const std::string& yamlString, Ref<AnimationGraphAsset>& graph)
	{
		YAML::Node data;

		try
		{
			data = YAML::Load(yamlString);
		}
		catch (const std::exception& e)
		{
			HZ_CONSOLE_LOG_FATAL(e.what());
			return false;
		}

		if (!data["Prototype"])
		{
			HZ_CONSOLE_LOG_ERROR("Compiled prototype not found in animation graph asset!");
			return false;
		}

		graph->Prototype = CreateScope<AG::Prototype>();
		auto binary = base64::from_base64(data["Prototype"].as<std::string>());
		Buffer buffer(binary.data(), binary.size());
		MemoryStreamReader reader(buffer);
		if (!Serialization::Deserialize(&reader, *graph->Prototype))
		{
			HZ_CONSOLE_LOG_ERROR("Failed to deserialize animation graph prototype!");
			graph->Prototype = nullptr;
			return false;
		}

		return true;
	}


	void AnimationGraphAssetSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		HZ_CORE_ASSERT(false, "Serialization of assets is only supported in full editor build!");
	}


	bool AnimationGraphAssetSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		HZ_CORE_ASSERT(false, "Deserialization of assets from file is only supported in full editor build!");
		return false;
	}


	bool AnimationGraphAssetSerializer::TryLoadData(const std::filesystem::path& path, Ref<AnimationGraphAsset>& asset)
	{
		HZ_CORE_ASSERT(false, "Deserialization of assets from file is only supported in full editor build!");
		return false;
	}


	void AnimationGraphAssetSerializer::RegisterDependencies(const AssetMetadata& metadata) const
	{
		AssetManager::DeregisterDependencies(metadata.Handle);

		std::string yamlString = GetYAML(metadata);
		Ref<AnimationGraphAsset> graph;
		if (!DeserializeFromYAML(yamlString, graph))
		{
			// must always register something, even if it is 0
			AssetManager::RegisterDependency(0, metadata.Handle);
			return;
		}

		AssetManager::RegisterDependency(graph->GetMeshHandle(), metadata.Handle);

		for (const auto& animationHandle : graph->GetAnimationHandles())
		{
			AssetManager::RegisterDependency(animationHandle, metadata.Handle);
		}
	}

	bool AnimationGraphAssetSerializer::SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream, AssetSerializationInfo& outInfo) const
	{
		HZ_CORE_ASSERT(false, "Serialization to asset pack is only supported in full editor build!");
		return true;
	}


	Ref<Asset> AnimationGraphAssetSerializer::DeserializeFromAssetPack(FileStreamReader& stream, const AssetPackFile::AssetInfo& assetInfo) const
	{
		stream.SetStreamPosition(assetInfo.PackedOffset);

		Ref<AnimationGraphAsset> animationGraph = Ref<AnimationGraphAsset>::Create();
		animationGraph->Prototype = CreateScope<AG::Prototype>();
		if (!Serialization::Deserialize(&stream, *animationGraph->Prototype))
		{
			HZ_CONSOLE_LOG_ERROR("Failed to deserialize animation graph prototype!");
			return nullptr;
		}

		return animationGraph;
	}

}

#endif
