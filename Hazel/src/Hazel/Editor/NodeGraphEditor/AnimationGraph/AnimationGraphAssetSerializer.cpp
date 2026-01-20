#include "hzpch.h"

#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Asset/AnimationGraphAssetSerializer.h"
#include "Hazel/Asset/GraphSerializer.h"
#include "Hazel/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAsset.h"
#include "Hazel/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphEditorTypes.h"
#include "Hazel/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphNodeEditorModel.h"
#include "Hazel/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphNodes.h"
#include "Hazel/Serialization/FileStream.h"
#include "Hazel/Serialization/MemoryStream.h"
#include "Hazel/Utilities/SerializationMacros.h"
#include "Hazel/Utilities/YAMLSerializationHelpers.h"

#include <choc/text/choc_JSON.h>
#include <yaml-cpp/yaml.h>

#include <base64.hpp>

namespace AG = Hazel::AnimationGraph;


namespace Hazel {

	//////////////////////////////////////////////////////////////////////////////////
	// AnimationGraphAssetSerializer
	//////////////////////////////////////////////////////////////////////////////////

	std::string SerializeToYAML(Ref<AnimationGraphAsset> graph)
	{
		// Create an ordered set of ids.
		// We will serialize the nodes in order of id (so that we do not get spurious changes in the serialized asset due to ordering)
		std::set<UUID> ids;
		for (const auto& [id, nodes] : graph->m_Nodes)
		{
			ids.insert(id);
		}

		YAML::Emitter out;
		out << YAML::BeginMap;
		{
			HZ_SERIALIZE_PROPERTY(Mesh, graph->m_MeshHandle, out);
			for (const auto id : ids)
			{
				const auto& nodes = graph->m_Nodes.at(id);
				out << YAML::Key << id << YAML::Value;
				out << YAML::BeginMap;
				{
					DefaultGraphSerializer::SerializeNodes(out, nodes, [](YAML::Emitter& out, const Node* node) {
						if (node->Name.starts_with("Blend Space"))
						{
							const auto* agNode = static_cast<const AG::Types::Node*>(node);
							out << YAML::Key << "Offset" << YAML::Value << glm::vec2(agNode->Offset.x, agNode->Offset.y);
							if (node->Name == "Blend Space")
							{
								out << YAML::Key << "Scale" << YAML::Value << glm::vec2(agNode->Scale.x, agNode->Scale.y);
								out << YAML::Key << "LerpSecondsPerUnit" << YAML::Value << glm::vec2(agNode->LerpSecondsPerUnit.x, agNode->LerpSecondsPerUnit.y);
								out << YAML::Key << "ShowDetails" << YAML::Value << agNode->ShowDetails;
							}
						}
					});
					DefaultGraphSerializer::SerializeLinks(out, graph->m_Links.at(id));
					HZ_SERIALIZE_PROPERTY(GraphState, graph->m_GraphState.at(id), out);
				}
				out << YAML::EndMap;
			}
			HZ_SERIALIZE_PROPERTY(GraphInputs, graph->Inputs.ToExternalValue(), out);
			HZ_SERIALIZE_PROPERTY(GraphOutputs, graph->Outputs.ToExternalValue(), out);
			HZ_SERIALIZE_PROPERTY(LocalVariables, graph->LocalVariables.ToExternalValue(), out);
		}

		if (graph->Prototype)
		{
			Buffer buffer;
			MemoryStreamWriter writer(buffer, Serialization::SerializedSize(*graph->Prototype));
			Serialization::Serialize(&writer, *graph->Prototype);
			out << YAML::Key << "Prototype" << YAML::Value << base64::to_base64({ (char*)buffer.Data, buffer.Size });
		}

		return std::string(out.c_str());
	}


	bool DeserializeFromYAML(const std::string& yamlString, const std::string& name, Ref<AnimationGraphAsset>& graph)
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

		graph = Ref<AnimationGraphAsset>::Create();

		// Graph IO (must be deserialized before nodes to be able to spawn IO nodes)
		{
			choc::value::Value graphInputsValue;
			choc::value::Value graphOutputsValue;
			choc::value::Value graphLocalVariablesValue;

			HZ_DESERIALIZE_PROPERTY(Mesh, graph->m_MeshHandle, data, uint64_t(-1));
			if (graph->m_MeshHandle == -1)
			{
				HZ_CONSOLE_LOG_ERROR("Old animation graph asset format detected.  Please re-initialize the mesh for animation graph '{}'!", name);
				graph->m_MeshHandle = 0;
			}
			HZ_DESERIALIZE_PROPERTY(GraphInputs, graphInputsValue, data, choc::value::Value());
			HZ_DESERIALIZE_PROPERTY(GraphOutputs, graphOutputsValue, data, choc::value::Value());
			HZ_DESERIALIZE_PROPERTY(LocalVariables, graphLocalVariablesValue, data, choc::value::Value());

			graph->Inputs = Utils::PropertySet::FromExternalValue(graphInputsValue);
			graph->Outputs = Utils::PropertySet::FromExternalValue(graphOutputsValue);
			graph->LocalVariables = Utils::PropertySet::FromExternalValue(graphLocalVariablesValue);
		}

		using PinCandidate = DefaultGraphSerializer::DeserializationFactory::PinCandidate;
		using NodeCandidate = DefaultGraphSerializer::DeserializationFactory::NodeCandidate;

		// Nodes
		auto constructNode = [&graph](const NodeCandidate& candidate, const std::optional<std::vector<PinCandidate>>& inputs, const std::optional<std::vector<PinCandidate>>& outputs)
		{
			// graph IO, Local Variables
			auto optType = magic_enum::enum_cast<EPropertyType>(choc::text::replace(candidate.Category, " ", ""));

			Node* newNode = nullptr;

			if (optType.has_value())
			{
				auto getVariableName = [&]()
				{
					HZ_CORE_ASSERT(inputs.has_value() || outputs.has_value());
					std::string name;
					if (outputs && !outputs->empty())
						name = outputs->at(0).Name;
					else if (inputs && !inputs->empty())
						name = inputs->at(0).Name;
					HZ_CORE_ASSERT(!name.empty());
					return name;
				};

				switch (*optType)
				{
					case EPropertyType::Input: newNode = AG::AnimationGraphNodeFactory::SpawnGraphPropertyNode(graph, getVariableName(), *optType); break;
					case EPropertyType::Output: newNode = AG::AnimationGraphNodeFactory::SpawnGraphPropertyNode(graph, getVariableName(), *optType); break;
					case EPropertyType::LocalVariable: newNode = AG::AnimationGraphNodeFactory::SpawnGraphPropertyNode(graph, getVariableName(), *optType, (bool)candidate.NumOutputs); break;
					default:
						HZ_CORE_ASSERT(false, "Deserialized invalid AnimationGraph property type.");
						break;
				}
			}
			else
			{
				if (candidate.Type == NodeType::Comment)
				{
					// Comments are special case where the name is editable and is displayed in the comment header
					//! Alternatively we could make a special pin to use as the header for the comment node, just to keep this logic more generic.
					newNode = AG::AnimationGraphNodeFactory::SpawnNodeStatic(candidate.Category, magic_enum::enum_name<NodeType::Comment>());
					newNode->Name = candidate.Name;
				}
				else
				{
					if (candidate.Category == "BlendSpace")
					{
						newNode = AG::BlendSpaceNodeFactory::SpawnNodeStatic(candidate.Category, candidate.Name);
					}
					else if (candidate.Category == "Transition")
					{
						newNode = AG::TransitionGraphNodeFactory::SpawnNodeStatic(candidate.Category, candidate.Name);
					}
					else if (candidate.Category == "StateMachine")
					{
						if (candidate.Name == "Transition")
						{
							// Transition nodes are not registered. Need to create them directly.
							newNode = AG::StateMachineNodeFactory::CreateTransitionNode();
							newNode->Category = candidate.Category;
						}
						else
						{
							newNode = AG::StateMachineNodeFactory::SpawnNodeStatic(candidate.Category, candidate.Name);
						}

						// State machine nodes can have dynamic number of "transition" inputs/outputs.
						// Create them all here.
						for (const PinCandidate& in : *inputs)
						{
							if (in.Name == "Transition")
							{
								auto pin = newNode->Inputs.emplace_back(AG::Types::CreatePinForType(AG::Types::EPinType::Flow, "Transition"));
								pin->ID = in.ID;
								pin->NodeID = newNode->ID;
								pin->Kind = PinKind::Input;
							}
						}

						for (const PinCandidate& out : *outputs)
						{
							if (out.Name == "Transition")
							{
								auto pin = newNode->Outputs.emplace_back(AG::Types::CreatePinForType(AG::Types::EPinType::Flow, "Transition"));
								pin->ID = out.ID;
								pin->NodeID = newNode->ID;
								pin->Kind = PinKind::Output;
							}
						}
					}
					else
					{
						newNode = AG::AnimationGraphNodeFactory::SpawnNodeStatic(candidate.Category, candidate.Name);
					}
				}
			}

			HZ_CORE_ASSERT(!newNode || (newNode->Type == candidate.Type));
			if (newNode)
			{
				newNode->Description = candidate.Description;
			}

			return newNode;
		};

		auto deserializePin = [](const PinCandidate& candidate, Pin* factoryPin, const NodeCandidate& node)
		{
			auto optType = magic_enum::enum_cast<AG::Types::EPinType>(candidate.GetTypeString());

			if (!optType.has_value())
				return false;


			// Check the type is correct
			const AG::Types::EPinType candidateType = *optType;

			if (candidateType != factoryPin->GetType())
			{
				const std::string_view candidateTypeStr = magic_enum::enum_name<AG::Types::EPinType>(candidateType);
				const std::string_view factoryPinTypeStr = factoryPin->GetTypeString();

				HZ_CONSOLE_LOG_WARN(
					"Pin type of the deserialized Node Pin ({0} - '{1}' ({2})) does not match the Pin type of the factory Node Pin ({0} - '{3}' ({4})).",
					node.Name, candidate.Name, candidateTypeStr, factoryPin->Name, factoryPinTypeStr
				);
				return true;
			}

			// Flow types are not serialized
			if (factoryPin->IsType(AG::Types::Flow))
				return true;

			//? Warn if name does not match
			if (candidate.Name != factoryPin->Name)
			{
				HZ_CONSOLE_LOG_WARN(
					"Pin name of the deserialized Node Pin ({0} - '{1}') does not match the Pin name of the factory Node Pin ({0} - '{2}').",
					node.Name, candidate.Name, factoryPin->Name
				);
			}

			// TODO: JP. for now we use 'void' and 'string' for connected pins (this is needed for graph parsing,
			//           but perhaps we could assign 'void' type for the compilation step only?)
			//           note: AnimationAsset is "AnimationAsset" type in the asset, but int64_t in the factory
			if (candidate.Value.getType() == factoryPin->Value.getType() || Utils::IsAssetHandle<AssetType::Animation>(candidate.Value) || candidate.Value.isVoid() || candidate.Value.isString())
			{
				factoryPin->Value = candidate.Value;
				return true;
			}

			// Can get here for local variable nodes with array values if the value was set via the model API (e.g. model->GetLocalVariables().Set("thing", value) after the graph was created.
			// (in this case the factory pin value might have a different number of elements to the candidate pin, and so fails the value type check.  It does not matter, so ignore it here)
			if (node.Category == "Local Variable" && node.NumInputs == 0 && node.NumOutputs == 1)
			{
				return true;
			}

			// This can trigger if we've trying to load old version of a Node.
			HZ_CONSOLE_LOG_WARN(
				"Value type of the deserialized Node Pin ({0} - '{1}') does not match the Value type of the factory Node Pin ({0} - '{2}').",
				node.Name, candidate.Name, factoryPin->Name
			);

			return true;
		};

		auto nodeCallback = [](YAML::Node& node, Node* newNode) {
			if (newNode->Name.starts_with("Blend Space"))
			{
				auto* agNode = static_cast<AG::Types::Node*>(newNode);
				glm::vec2 offset;
				HZ_DESERIALIZE_PROPERTY(Offset, offset, node, glm::vec2(agNode->Offset.x, agNode->Offset.y));
				agNode->Offset = { offset.x, offset.y };
				if (newNode->Name == "Blend Space")
				{
					glm::vec2 scale;
					HZ_DESERIALIZE_PROPERTY(Scale, scale, node, glm::vec2(agNode->Scale.x, agNode->Scale.y));
					agNode->Scale = { scale.x, scale.y };
					glm::vec2 lerpSecondsPerUnit;
					HZ_DESERIALIZE_PROPERTY(LerpSecondsPerUnit, lerpSecondsPerUnit, node, glm::vec2(agNode->LerpSecondsPerUnit.x, agNode->LerpSecondsPerUnit.y));
					agNode->LerpSecondsPerUnit = { lerpSecondsPerUnit.x, lerpSecondsPerUnit.y };
					HZ_DESERIALIZE_PROPERTY(ShowDetails, agNode->ShowDetails, node, false);
				}
			}
		};

		DefaultGraphSerializer::DeserializationFactory factory{ constructNode, deserializePin, nodeCallback };

		auto deserializeGraph = [&graph, &factory](UUID id, YAML::Node& node) {
			if (!node["Nodes"] || !node["Links"]) return false;

			try
			{
				DefaultGraphSerializer::TryLoadNodes(node, graph->m_Nodes[id], factory);
			}
			catch (const std::exception& e)
			{
				HZ_CONSOLE_LOG_FATAL(e.what());
				return false;
			}

			// Assign enum tokens to pins
			for (auto& node : graph->m_Nodes[id])
			{
				for (auto& pin : node->Inputs)
				{
					if (pin->IsType(AG::Types::EPinType::Enum))
					{
						if (const auto* tokens = AG::AnimationGraphNodeFactory::GetEnumTokens(node->Name, pin->Name))
							pin->EnumTokens = tokens;
					}
				}
			}

			// Links
			DefaultGraphSerializer::TryLoadLinks(node, graph->m_Links[id]);

			// Graph State
			HZ_DESERIALIZE_PROPERTY(GraphState, graph->m_GraphState[id], node, std::string());
			return true;
		};

		if (data["Nodes"])
		{
			if (!deserializeGraph(0, data))
			{
				graph = Ref<AnimationGraphAsset>::Create();
				return false;
			}
		}
		else
		{
			for (auto element : data)
			{
				auto key = element.first.as<std::string>();
				if (key != "Prototype" && key != "Mesh" && key != "Rig" && key != "Skeleton" && key != "GraphInputs" && key != "LocalVariables" && key != "GraphOutputs" && key != "GraphState")
				{
					if (!deserializeGraph(element.first.as<UUID>(), element.second))
					{
						graph = Ref<AnimationGraphAsset>::Create();
						return false;
					}
				}
			}
		}

#if 0
		// This can be used to test de-serialization of the prototype in the editor
		// But for typical use, we will always re-compile the graph on load.
		// (this may change in the future, but for now, this always-recompile approach allows us to change things
		// (i.e. change the inputs/outputs of existing nodes) without having to worry about breaking already-serialized graphs)
		if (data["Prototype"])
		{
			graph->Prototype = CreateScope<AG::Prototype>();
			auto binary = base64::from_base64(data["Prototype"].as<std::string>());
			Buffer buffer(binary.data(), binary.size());
			MemoryStreamReader reader(buffer);
			if (!Serialization::Deserialize(&reader, *graph->Prototype))
			{
				HZ_CONSOLE_LOG_WARN("Failed to deserialize animation graph prototype!");
				graph->Prototype = nullptr;
			}
		}
#endif

		return true;
	}


	void AnimationGraphAssetSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
	{
		Ref<AnimationGraphAsset> animationGraph = asset.As<AnimationGraphAsset>();

		std::ofstream fout(Project::GetEditorAssetManager()->GetFileSystemPath(metadata));
		HZ_CORE_VERIFY(fout.good());

		std::string yamlString = SerializeToYAML(animationGraph);
		fout << yamlString;
	}


	bool AnimationGraphAssetSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
	{
		Ref<AnimationGraphAsset> animationGraph;
		if (TryLoadData(Project::GetEditorAssetManager()->GetFileSystemPath(metadata), animationGraph))
		{
			asset = animationGraph;
			asset->Handle = metadata.Handle;

			if (!animationGraph->Prototype)
			{
				AnimationGraphNodeEditorModel model(animationGraph);
				if (!model.GetNodes().empty())
				{
					// Ensure that every state machine node in the graph has an entry state set.
					// This sets the first state in each state machine as the entry state.
					// When state machine nodes are serialized, we make sure that the entry state is serialized first.
					model.EnsureEntryStates();

					// Ensure transitions are triggered by triggers.
					// (older version graphs used boolean inputs)
					model.EnsureTriggerTransitions();

					model.CompileGraph(); // It could fail to compile.  That's OK, we've still successfully loaded something
				}
			}

			return true;
		}
		return false;
	}


	bool AnimationGraphAssetSerializer::TryLoadData(const std::filesystem::path& path, Ref<AnimationGraphAsset>& asset)
	{
		std::ifstream stream(path);
		if (!stream.is_open())
			return false;

		std::stringstream strStream;
		strStream << stream.rdbuf();

		Ref<AnimationGraphAsset> animationGraph;
		if (DeserializeFromYAML(strStream.str(), path.filename().string(), animationGraph))
		{
			if (asset)
				animationGraph->Handle = asset->Handle;

			asset = animationGraph;
			return true;  // We have loaded something.  It could be invalid.
		}
		return false;
	}


	void AnimationGraphAssetSerializer::RegisterDependencies(const AssetMetadata& metadata) const
	{
		AssetManager::DeregisterDependencies(metadata.Handle);

		std::string yamlString = GetYAML(metadata);
		Ref<AnimationGraphAsset> graph;
		if (!DeserializeFromYAML(yamlString, metadata.FilePath.filename().string(), graph))
		{
			// must always register something, even if it is 0
			AssetManager::RegisterDependency(0, metadata.Handle);
			return;
		}

		AssetManager::RegisterDependency(graph->m_MeshHandle, metadata.Handle);

		for (const auto& [id, nodes] : graph->m_Nodes)
		{
			for (const auto& node : nodes)
			{
				for (const auto& pin : node->Inputs)
				{
					if (Utils::IsAssetHandle(pin->Value))
					{
						AssetHandle handle = Utils::GetAssetHandleFromValue(pin->Value);
						AssetManager::RegisterDependency(handle, metadata.Handle);
					}
				}
			}
		}
	}


	bool AnimationGraphAssetSerializer::SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream, AssetSerializationInfo& outInfo) const
	{
		Ref<AnimationGraphAsset> animationGraph = AssetManager::GetAsset<AnimationGraphAsset>(handle);

		if (!animationGraph->Prototype)
		{
			HZ_CONSOLE_LOG_ERROR("AnimationGraph has not been successfully compiled.  Cannot serialize to AssetPack!");
			return false;
		}

		outInfo.Offset = stream.GetStreamPosition();
		Serialization::Serialize(&stream, *animationGraph->Prototype);
		outInfo.Size = stream.GetStreamPosition() - outInfo.Offset;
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
