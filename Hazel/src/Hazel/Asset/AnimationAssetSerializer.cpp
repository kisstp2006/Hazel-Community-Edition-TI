#include "hzpch.h"
#include "AnimationAssetSerializer.h"

#include "Hazel/Animation/Animation.h"
#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Renderer/Mesh.h"
#include "Hazel/Serialization/FileStream.h"
#include "Hazel/Utilities/YAMLSerializationHelpers.h"

#include <choc/text/choc_JSON.h>
#include <yaml-cpp/yaml.h>


namespace Hazel {

	//////////////////////////////////////////////////////////////////////////////////
	// AnimationAssetSerializer
	//////////////////////////////////////////////////////////////////////////////////

	std::string SerializeToYAML(Ref<AnimationAsset> animationAsset)
	{
		YAML::Emitter out;
		out << YAML::BeginMap;
		{
			out << YAML::Key << "Animation" << YAML::Value;
			out << YAML::BeginMap;
			{
				out << YAML::Key << "AnimationSource" << YAML::Value << animationAsset->GetAnimationSource();
				out << YAML::Key << "Mesh" << YAML::Value << animationAsset->GetMeshHandle();
				out << YAML::Key << "AnimationName" << YAML::Value << animationAsset->GetAnimationName();
				out << YAML::Key << "ExtractRootMotion" << YAML::Value << animationAsset->IsExtractRootMotion();
				out << YAML::Key << "RootBoneIndex" << YAML::Value << animationAsset->RootBoneIndex();
				out << YAML::Key << "RootTranslationMask" << YAML::Value << animationAsset->GetRootTranslationMask();
				out << YAML::Key << "RootRotationMask" << YAML::Value << animationAsset->GetRootRotationMask();
				out << YAML::Key << "DiscardRootMotion" << YAML::Value << animationAsset->IsDiscardRootMotion();
			}
			out << YAML::EndMap;
		}
		out << YAML::EndMap;

		return std::string(out.c_str());
	}


	// find mesh that has this given meshSource
	AssetHandle GetMeshHandle(AssetHandle meshSourceHandle)
	{
		for (auto meshHandle : AssetManager::GetAllAssetsWithType<Mesh>())
		{
			auto mesh = AssetManager::GetAsset<Mesh>(meshHandle);
			if (mesh && mesh->GetMeshSource() == meshSourceHandle)
			{
				return meshHandle;
			}
		}

		return 0;
	}


	void RegisterAnimationDependenciesFromYAML(const YAML::Node& data, const AssetHandle handle)
	{
		AssetManager::DeregisterDependencies(handle);

		AssetHandle animationHandle = 0;
		AssetHandle meshHandle = 0;
		AssetHandle meshSourceHandle = 0;
		if (auto rootNode = data["Animation"]; rootNode)
		{
			animationHandle = rootNode["AnimationSource"].as<uint64_t>(0);
			meshHandle = rootNode["Mesh"].as<uint64_t>(0);
			if (meshHandle == 0)
			{
				AssetHandle meshSourceHandle = rootNode["SkeletonSource"].as<uint64_t>(0);
				if (meshSourceHandle != 0)
				{
					meshHandle = GetMeshHandle(meshSourceHandle);
				}
			}
			meshSourceHandle = rootNode["MeshSource"].as<uint64_t>(0);
		}

		// must always register something, even if it is 0
		AssetManager::RegisterDependency(animationHandle, handle);
		AssetManager::RegisterDependency(meshHandle, handle);
		AssetManager::RegisterDependency(meshSourceHandle, handle);
	}


	bool DeserializeFromYAML(const YAML::Node& data, Ref<AnimationAsset>& animationAsset)
	{
		if (!data["Animation"])
			return false;

		YAML::Node rootNode = data["Animation"];

		// Current format: Animation asset has "AnimationSource" (a mesh source containing the animation data), and "Mesh" (a mesh asset containing the skin)
		// OLD:  Animation asset had "AnimationSource" and "SkeletonSource"  (both mesh source handles)
		// OLDER: Animation asset had only "MeshSource", a mesh source handle of an asset that must contain both the animation data and the skin.

		AssetHandle animationHandle = 0;
		AssetHandle meshHandle = 0;
		if (rootNode["AnimationSource"] && rootNode["Mesh"])
		{
			animationHandle = rootNode["AnimationSource"].as<uint64_t>(0);
			meshHandle = rootNode["Mesh"].as<uint64_t>(0);
		}
		else if (rootNode["AnimationSource"] && rootNode["SkeletonSource"])
		{
			animationHandle = rootNode["AnimationSource"].as<uint64_t>(0);
			meshHandle = GetMeshHandle(rootNode["SkeletonSource"].as<uint64_t>(0));
		}
		else if (rootNode["MeshSource"])
		{
			animationHandle = rootNode["MeshSource"].as<uint64_t>(animationHandle);
			meshHandle = GetMeshHandle(animationHandle);
		}
		else
		{
			return false;
		}

		auto animationSource = AssetManager::GetAsset<MeshSource>(animationHandle);
		auto mesh = AssetManager::GetAsset<Mesh>(meshHandle);

		if (!animationSource || !mesh)
			return false;

		auto sourceAnimationNames = animationSource->GetAnimationNames();
		std::string animationName = rootNode["AnimationName"].as<std::string>("");
		if (animationName.empty())
		{
			if (uint32_t animationIndex = rootNode["AnimationIndex"].as<uint32_t>(~0); animationIndex != ~0)
			{
				if (animationIndex < sourceAnimationNames.size())
					animationName = sourceAnimationNames[animationIndex];
			}
		}
		if (animationName.empty())
			return false;

		bool extractRootMotion = false;
		int rootBoneIndex = 0;
		glm::bvec3 rootRotationMask = { false, false, false };
		glm::bvec3 rootTranslationMask = { false, false, false };
		bool discardRootMotion = false;
		if (rootNode["FilterRootMotion"])
		{
			// This is an old version of the asset.
			extractRootMotion = rootNode["FilterRootMotion"].as<bool>(true);
			if (!extractRootMotion)
			{
				// old "FilterRootMotion" = false => extract root motion is true, and all components are extracted
				// i.e. no filtering.
				extractRootMotion = true;
				rootTranslationMask = { true, true, true };
				rootRotationMask = { true, true, true };
			}
			else
			{
				glm::vec3 rootTranslationMaskFloat = rootNode["RootTranslationMask"].as<glm::vec3>(rootTranslationMask);
				rootTranslationMask = glm::bvec3{ rootTranslationMaskFloat.x != 0.0f,  rootTranslationMaskFloat.y != 0.0f,  rootTranslationMaskFloat.z != 0.0f };

				// If RootRotationMask is a vector, this particular asset is bugged, and the RootRotationMask was not serialized correctly.
				// We will just assume RootRotationMask is zero in that case.
				// If RootRotationMask is a scalar, it's the Y-component of the mask.
				if (auto node = rootNode["RootRotationMask"]; node.IsScalar())
				{
					rootRotationMask = glm::bvec3{ false, node.as<float>(0.0f) == 0.0f ? false : true, false };
				}
			}
		}
		else
		{
			extractRootMotion = rootNode["ExtractRootMotion"].as<bool>(extractRootMotion);
			rootTranslationMask = rootNode["RootTranslationMask"].as<glm::bvec3>(rootTranslationMask);
			rootRotationMask = rootNode["RootRotationMask"].as<glm::bvec3>(rootRotationMask);
		}
		rootBoneIndex = rootNode["RootBoneIndex"].as<uint32_t>(rootBoneIndex);
		discardRootMotion = rootNode["DiscardRootMotion"].as<bool>(discardRootMotion);

		animationAsset = Ref<AnimationAsset>::Create(animationHandle, meshHandle, animationName, extractRootMotion, rootBoneIndex, rootTranslationMask, rootRotationMask, discardRootMotion);
		return true;
	}


	void AnimationAssetSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		Ref<AnimationAsset> animationAsset = asset.As<AnimationAsset>();

		std::ofstream fout(Project::GetEditorAssetManager()->GetFileSystemPath(metadata));
		HZ_CORE_VERIFY(fout.good());
		std::string yamlString = SerializeToYAML(animationAsset);
		fout << yamlString;
	}


	bool AnimationAssetSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		Ref<AnimationAsset> animationAsset;
		YAML::Node data = YAML::Load(GetYAML(metadata));
		bool result = DeserializeFromYAML(data, animationAsset);
		if (!result)
			return false;

		asset = animationAsset;
		asset->Handle = metadata.Handle;
		RegisterAnimationDependenciesFromYAML(data, asset->Handle);
		return true;
	}


	void AnimationAssetSerializer::RegisterDependencies(const AssetMetadata& metadata) const
	{
		std::string yamlString = GetYAML(metadata);
		YAML::Node data = YAML::Load(yamlString);
		RegisterAnimationDependenciesFromYAML(data, metadata.Handle);
	}


	bool AnimationAssetSerializer::SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream, AssetSerializationInfo& outInfo) const
	{
		Ref<AnimationAsset> animationAsset = AssetManager::GetAsset<AnimationAsset>(handle);
		std::string yamlString = SerializeToYAML(animationAsset);

		outInfo.Offset = stream.GetStreamPosition();
		stream.WriteString(yamlString);
		outInfo.Size = stream.GetStreamPosition() - outInfo.Offset;
		return true;
	}


	Ref<Asset> AnimationAssetSerializer::DeserializeFromAssetPack(FileStreamReader& stream, const AssetPackFile::AssetInfo& assetInfo) const
	{
		stream.SetStreamPosition(assetInfo.PackedOffset);
		std::string yamlString;
		stream.ReadString(yamlString);

		Ref<AnimationAsset> animationAsset;
		YAML::Node data = YAML::Load(yamlString);
		bool result = DeserializeFromYAML(data, animationAsset);
		if (!result)
			return nullptr;

		return animationAsset;
	}

}
