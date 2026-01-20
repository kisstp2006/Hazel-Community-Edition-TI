#include <hzpch.h>
#include "AnimationGraphAsset.h"

#include "AnimationGraphEditorTypes.h"
#include "Hazel/Animation/AnimationGraphFactory.h"
#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Utilities/ContainerUtils.h"

namespace AG = Hazel::AnimationGraph;

namespace Hazel {

	AssetHandle AnimationGraphAsset::GetMeshHandle() const
	{
		return m_MeshHandle;
	}


	std::vector<AssetHandle> AnimationGraphAsset::GetAnimationHandles() const
	{
		std::vector<AssetHandle> animationHandles;

		// TODO (0x): this doesn't belong here, but I don't want to pull in AnimationGraphEditorModel.
		auto isPinLinked = [this](UUID id)
		{
			if (!id) return false;

			for (const auto& [subGraphId, links] : m_Links)
			{
				for (const auto& link : links)
				{
					if (link.StartPinID == id || link.EndPinID == id) return true;
				}
			}

			return false;
		};

		auto appendAnimationAsset = [&animationHandles](const choc::value::ValueView& value)
		{
			AssetHandle assetHandle = Utils::GetAssetHandleFromValue(value);
			if (assetHandle != 0)
			{
				Utils::AppendIfNotPresent(animationHandles, assetHandle);
			}
		};

		for (const auto& [subGraphId, nodes] : m_Nodes)
		{
			for (const auto& node : nodes)
			{
				for (const auto& input : node->Inputs)
				{
					if (input->GetType() != AG::Types::EPinType::AnimationAsset || isPinLinked(input->ID))
						continue;

					appendAnimationAsset(input->Value);
				}
			}
		}

		for (const auto& inputName : Inputs.GetNames())
		{
			choc::value::ValueView value = Inputs.GetValue(inputName);
			const bool isArray = value.isArray();

			if (isArray && Utils::IsAssetHandle<AssetType::Animation>(value[0]))
			{
				for (const auto& animation : value)
				{
					appendAnimationAsset(animation);
				}
			}
			else if (Utils::IsAssetHandle<AssetType::Animation>(value))
			{
				appendAnimationAsset(value);
			}
		}

		for (const auto& localVariableName : LocalVariables.GetNames())
		{
			choc::value::Value value = LocalVariables.GetValue(localVariableName);
			const bool isArray = value.isArray();

			if (isArray && Utils::IsAssetHandle<AssetType::Animation>(value[0]))
			{
				for (const auto& animation : value)
				{
					appendAnimationAsset(animation);
				}
			}
			else if (Utils::IsAssetHandle<AssetType::Animation>(value))
			{
				appendAnimationAsset(value);
			}
		}

		return animationHandles;
	}


	Ref<AnimationGraph::AnimationGraph> AnimationGraphAsset::CreateInstance(AssetHandle meshHandle, Ref<AnimationGraph::AnimationGraph> oldGraph)
	{
		Ref<AnimationGraph::AnimationGraph> instance;
		if (Prototype)
		{
			instance = AnimationGraph::CreateInstance(*Prototype, meshHandle);

			// If there is a non-null Prototype, then the graph was compiled correctly and it should be possible to instantiate it.
			// However, if you trying to instantiate it on a mesh other than the one it was originally authored (and compiled) for,
			// it may fail to instantiate if bone node inputs cannot be mapped between the instantiation mesh and the original mesh.
			if (instance)
			{
				instance->Init(oldGraph);
			}
			else
			{
				HZ_CORE_ASSERT(Prototype->MeshHandle != meshHandle); // It should always be possible to instantiate a compiled graph on its original mesh!
				HZ_CONSOLE_LOG_ERROR("Failed to instantiate AnimationGraph {} on mesh {}.  If this mesh is different to the one the graph was originally authored for, please check any nodes with bone inputs to see if those bones exist in new mesh!", Handle, meshHandle);
			}
		}

		return instance;
	}


	void AnimationGraphAsset::RegisterDependencies()
	{
		AssetManager::DeregisterDependencies(Handle);

		AssetManager::RegisterDependency(m_MeshHandle, Handle);

		for (const auto& [id, nodes] : m_Nodes)
		{
			for (const auto& node : nodes)
			{
				for (const auto& pin : node->Inputs)
				{
					if (Utils::IsAssetHandle(pin->Value))
					{
						AssetHandle handle = Utils::GetAssetHandleFromValue(pin->Value);
						AssetManager::RegisterDependency(handle, Handle);
					}
				}
			}
		}
	}

}
