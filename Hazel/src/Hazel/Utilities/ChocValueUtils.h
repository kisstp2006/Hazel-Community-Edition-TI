#pragma once
#include "Hazel/Asset/Asset.h"
#include "Hazel/Asset/AssetTypes.h"

#include <choc/containers/choc_Value.h>

namespace Hazel::Utils {

	template<AssetType assetType, typename T>
	bool IsAssetHandle(const T& t)
	{
		static_assert(assetType == AssetType::Audio || assetType == AssetType::Animation, "IsAssetHandle<T, AssetType> requires AssetType::Audio or AssetType::Animation!");
		static_assert(std::is_same_v<T, choc::value::Type> || std::is_same_v<T, choc::value::Value> || std::is_same_v<T, choc::value::ValueView>, "IsAssetHandle<T, AssetType> requires T to be choc::value::Type, choc::value::Value, or choc::value::ValueView");

		if constexpr (assetType == AssetType::Audio) return t.isObjectWithClassName("AudioAsset") || t.isObjectWithClassName("UUID");
		if constexpr (assetType == AssetType::Animation) return t.isObjectWithClassName("AnimationAsset");

		return false;
	}

	template<typename T>
	bool IsAssetHandle(const T& t)
	{
		return IsAssetHandle<AssetType::Audio>(t) || IsAssetHandle<AssetType::Animation>(t);
	}


	template<AssetType assetType>
	choc::value::Type CreateAssetHandleType()
	{
		static_assert(assetType == AssetType::Audio || assetType == AssetType::Animation, "CreateAssetHandleType<AssetType> requires AssetType::Audio or AssetType::Animation!");

		choc::value::Type t;
		if constexpr (assetType == AssetType::Audio)     t = choc::value::Type::createObject("AudioAsset");
		if constexpr (assetType == AssetType::Animation) t = choc::value::Type::createObject("AnimationAsset");

		t.addObjectMember("Value", choc::value::Type::createInt64());
		return t;
	}


	template<AssetType assetType>
	choc::value::Value CreateAssetHandleValue(AssetHandle id)
	{
		static_assert(assetType == AssetType::Audio || assetType == AssetType::Animation, "CreateAssetHandleValue<AssetType> requires AssetType::Audio or AssetType::Animation!");

		if constexpr (assetType == AssetType::Audio)     return choc::value::createObject("AudioAsset", "Value", choc::value::Value((int64_t)id));
		if constexpr (assetType == AssetType::Animation) return choc::value::createObject("AnimationAsset", "Value", choc::value::Value((int64_t)id));
	}


	inline choc::value::Value CreateAssetHandleValue(AssetType assetType, AssetHandle id)
	{
		switch (assetType)
		{
			case AssetType::Audio:     return CreateAssetHandleValue<AssetType::Audio>(id);
			case AssetType::Animation: return CreateAssetHandleValue<AssetType::Animation>(id);
			default:
				HZ_CORE_ASSERT(false, "Unknown asset type!");
				return {};
		}
	}


	template<typename T>
	AssetHandle GetAssetHandleFromValue(const T& v)
	{
		static_assert(std::is_same_v<T, choc::value::Value> || std::is_same_v<T, choc::value::ValueView>, "GetAssetHandleFromValue<T> requires T to be choc::value::Value, or choc::value::ValueView");
		HZ_CORE_ASSERT(IsAssetHandle(v));

		// Assuming asset handle value stored as int64 [Data]["Value"] member in choc Value object
		return (AssetHandle)(v["Value"].getInt64());
	}


	template<typename T>
	inline void SetAssetHandleValue(T& v, AssetHandle value)
	{
		static_assert(std::is_same_v<T, choc::value::Value> || std::is_same_v<T, choc::value::ValueView>, "SetAssetHandleValue<T> requires T to be choc::value::Value, or choc::value::ValueView");
		HZ_CORE_ASSERT(IsAssetHandle(v));

		v["Value"].set((int64_t)value);
	}

}
