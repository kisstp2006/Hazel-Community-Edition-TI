#pragma once

#include "Hazel/Asset/Asset.h"

#include "Hazel/Animation/AnimationGraph.h"
#include "Hazel/Animation/AnimationGraphPrototype.h"

#include "Hazel/Editor/NodeGraphEditor/Nodes.h"
#include "Hazel/Editor/NodeGraphEditor/PropertySet.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace Hazel {

	// Wraps AnimationGraph::Prototype as an Asset
	// This asset can be used to create instances of AnimationGraph (from the Prototype)
	//
	// For now this also contains the editor representation of the animation graph.
	// Technically only the prototype is needed for the runtime.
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

		// The compiled animation graph prototype.
		// May be null (e.g. if the graph fails to compile)
		Scope<AnimationGraph::Prototype> Prototype;

		// Create an instance of the animation graph from the compiled prototype.
		// You can instantiate it on a different mesh to the one used to compiled the prototype.
		// If oldGraph is provided, the graph inputs will be copied (as far as that is possible) to the new instance.
		Ref<AnimationGraph::AnimationGraph> CreateInstance(AssetHandle meshHandle, Ref<AnimationGraph::AnimationGraph> oldGraph = {});

		void RegisterDependencies();

		Utils::PropertySet Inputs;
		Utils::PropertySet Outputs;
		Utils::PropertySet LocalVariables;

	private:
		// The mesh that this animation graph animates
		// Why do we need this when the Prototype contains mesh handle?
		// Because if the graph has errors, we cannot compile it.
		// Prototype will be null in that case.
		AssetHandle m_MeshHandle = 0;

		// Editor representation of the animation graph //? This should not be in the runtime asset
		std::unordered_map<UUID, std::string> m_GraphState = { {0, {}} };
		std::unordered_map<UUID, std::vector<Node*>> m_Nodes = { {0, {}} };
		std::unordered_map<UUID, std::vector<Link>> m_Links = { {0, {}} };

		friend class AnimationGraphNodeEditorModel;
		friend std::string SerializeToYAML(Ref<AnimationGraphAsset>);
		friend bool DeserializeFromYAML(const std::string&, const std::string&, Ref<AnimationGraphAsset>&);
		friend class AnimationGraphAssetSerializer;
	};

} // namespace Hazel
