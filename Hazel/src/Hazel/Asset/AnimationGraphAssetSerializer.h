#pragma once

#include "Hazel/Asset/AssetSerializer.h"

namespace Hazel {

	class AnimationGraphAsset;

	// There are two different implementations of AnimationGraphAssetSerializer.
	// One for the no-editor build (found in ../AnimationGraphAssetSerializer.cpp):  This one can deserialize from native binary format only,
	// and the full editor version (found in ../Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAssetSerializer.cpp):  This one can serialize and deserialize from both native binary and YAML formats.
	class AnimationGraphAssetSerializer : public AssetSerializer
	{
	public:
		virtual void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
		virtual bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;
		virtual void RegisterDependencies(const AssetMetadata& metadata) const override;

		virtual bool SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream, AssetSerializationInfo& outInfo) const override;
		virtual Ref<Asset> DeserializeFromAssetPack(FileStreamReader& stream, const AssetPackFile::AssetInfo& assetInfo) const override;

		static bool TryLoadData(const std::filesystem::path& path, Ref<AnimationGraphAsset>& asset);
	};

}
