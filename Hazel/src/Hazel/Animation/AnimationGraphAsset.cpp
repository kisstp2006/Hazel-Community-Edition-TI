#include <hzpch.h>

#ifdef HZ_HEADLESS

#include "AnimationGraphAsset.h"

#include "Hazel/Animation/AnimationGraphFactory.h"
#include "Hazel/Utilities/ChocValueUtils.h"
#include "Hazel/Utilities/ContainerUtils.h"

namespace Hazel {

	Hazel::AssetHandle AnimationGraphAsset::GetMeshHandle() const
	{
		return Prototype ? Prototype->MeshHandle: AssetHandle{0};
	}


	void AppendAnimationAsset(const choc::value::ValueView& value, std::vector<AssetHandle>& animationHandles)
	{
		Hazel::AssetHandle assetHandle = Hazel::Utils::GetAssetHandleFromValue(value);
		if (assetHandle != 0)
		{
			Hazel::Utils::AppendIfNotPresent(animationHandles, assetHandle);
		}
	};


	void AppendAnimationHandles(const Scope<AnimationGraph::Prototype>& Prototype, std::vector<Hazel::AssetHandle>& animationHandles)
	{
		for (const auto& input : Prototype->Inputs)
		{
			choc::value::ValueView value = input.DefaultValue;
			const bool isArray = value.isArray();

			if (isArray && Utils::IsAssetHandle<AssetType::Animation>(value[0]))
			{
				for (const auto& animation : value)
				{
					AppendAnimationAsset(animation, animationHandles);
				}
			}
			else if (Utils::IsAssetHandle<AssetType::Animation>(value))
			{
				AppendAnimationAsset(value, animationHandles);
			}
		}

		for (const auto& localVariable : Prototype->LocalVariablePlugs)
		{
			choc::value::ValueView value = localVariable.DefaultValue;
			const bool isArray = value.isArray();

			if (isArray && Utils::IsAssetHandle<AssetType::Animation>(value[0]))
			{
				for (const auto& animation : value)
				{
					AppendAnimationAsset(animation, animationHandles);
				}
			}
			else if (Utils::IsAssetHandle<AssetType::Animation>(value))
			{
				AppendAnimationAsset(value, animationHandles);
			}
		}

		auto isEndpointConnected = [&Prototype](UUID nodeID, Identifier endpointID)
		{
			for (const auto& connection : Prototype->Connections)
			{
				if (connection.Source.NodeID == nodeID && connection.Source.EndpointID == endpointID) return true;
			}

			return false;
		};

		for (const auto& node : Prototype->Nodes)
		{
			for (const auto& plug : node.DefaultValuePlugs)
			{
				if (isEndpointConnected(node.ID, plug.ID)) continue;

				if (plug.DefaultValue.isArray())
				{
					for (const auto& value : plug.DefaultValue)
					{
						if (Utils::IsAssetHandle<AssetType::Animation>(value))
						{
							AppendAnimationAsset(value, animationHandles);
						}
					}
				}
				else if (Utils::IsAssetHandle<AssetType::Animation>(plug.DefaultValue))
				{
					AppendAnimationAsset(plug.DefaultValue, animationHandles);
				}
			}

			if (node.Subroutine)
			{
				AppendAnimationHandles(node.Subroutine, animationHandles);
			}
		}
	}


	std::vector<Hazel::AssetHandle> AnimationGraphAsset::GetAnimationHandles() const
	{
		if (!Prototype) return {};

		std::vector<Hazel::AssetHandle> animationHandles;
		AppendAnimationHandles(Prototype, animationHandles);
		return animationHandles;
	}


	Ref<AnimationGraph::AnimationGraph> AnimationGraphAsset::CreateInstance(AssetHandle meshHandle, Ref<AnimationGraph::AnimationGraph> oldGraph)
	{
		Ref<AnimationGraph::AnimationGraph> instance;
		if (Prototype)
		{
			instance = AnimationGraph::CreateInstance(*Prototype, meshHandle);
			if (instance)
			{
				instance->Init(oldGraph);
			}
		}
		return instance;
	}

}
#endif
