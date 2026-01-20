#pragma once

// This is the no-editor version of AnimationGraphAsset.
// It supports instantiation of the Animation Graph Prototype only.
//
// For the full editor version, see Hazel/src/Hazel/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAsset.h

#ifdef HZ_HEADLESS

#include "Hazel/Asset/Asset.h"

#include "Hazel/Animation/AnimationGraph.h"
#include "Hazel/Animation/AnimationGraphPrototype.h"

namespace Hazel {

	// Wraps AnimationGraph::Prototype as an Asset
	// This asset can be used to create instances of AnimationGraph (from the Prototype)
	class AnimationGraphAsset : public Asset
	{
	public:
		virtual ~AnimationGraphAsset() = default;

		static AssetType GetStaticType() { return AssetType::AnimationGraph; }
		virtual AssetType GetAssetType() const override { return GetStaticType(); }

		// Get the mesh that this animation graph is intended to animate
		AssetHandle GetMeshHandle() const;

		// Get the animation assets referenced by this animation graph
		std::vector<AssetHandle> GetAnimationHandles() const;

		// Create an instance of this animation graph from the prototype
		// You can instantiate it on a different mesh to the one used to compiled the prototype.
		// If oldGraph is provided, the graph inputs will be copied (as far as that is possible) to the new instance.
		Ref<AnimationGraph::AnimationGraph> CreateInstance(AssetHandle meshHandle, Ref<AnimationGraph::AnimationGraph> oldGraph = {});

		Scope<AnimationGraph::Prototype> Prototype;
	};

} // namespace Hazel

#endif
