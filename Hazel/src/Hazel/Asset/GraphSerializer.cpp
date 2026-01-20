#include "hzpch.h"
#include "GraphSerializer.h"

#include "Hazel/Editor/NodeGraphEditor/NodeEditorModel.h"
#include "Hazel/Editor/NodeGraphEditor/NodeGraphUtils.h"

#include "Hazel/Utilities/SerializationMacros.h"
#include "Hazel/Utilities/YAMLSerializationHelpers.h"

#include "choc/text/choc_JSON.h"
#include "magic_enum.hpp"

namespace Hazel {

	namespace Utils {

		std::string StorageKindToString(StorageKind storageKind)
		{
			return std::string(magic_enum::enum_name<StorageKind>(storageKind));
		}


		StorageKind StorageKindFromString(const std::string_view& storageKindStr)
		{
			if (auto optValue = magic_enum::enum_cast<StorageKind>(storageKindStr))
				return *optValue;

			HZ_CORE_ASSERT(false, "Unknown Storage Kind");
			return StorageKind::Value;
		}


		std::string NodeTypeToString(NodeType nodeType)
		{
			return std::string(magic_enum::enum_name<NodeType>(nodeType));
		}


		NodeType NodeTypeFromString(const std::string_view& nodeTypeStr)
		{
			if (auto optValue = magic_enum::enum_cast<NodeType>(nodeTypeStr))
				return *optValue;

			HZ_CORE_ASSERT(false, "Unknown Node Type");
			return NodeType::Simple;
		}
	}


	void DefaultGraphSerializer::SerializeNodes(YAML::Emitter& out, const std::vector<Node*>& nodes, std::function<void(YAML::Emitter&, const Node*)> nodeCallback)
	{
		out << YAML::Key << "Nodes" << YAML::Value;
		out << YAML::BeginSeq;
		for (const auto node : nodes)
		{
			out << YAML::BeginMap; // node

			const ImVec4& nodeCol = node->Color.Value;
			const ImVec2& nodeSize = node->Size;
			const glm::vec4 nodeColOut(nodeCol.x, nodeCol.y, nodeCol.z, nodeCol.w);
			const glm::vec2 nodeSizeOut(nodeSize.x, nodeSize.y);

			HZ_SERIALIZE_PROPERTY(ID, node->ID, out);
			HZ_SERIALIZE_PROPERTY(Category, node->Category, out);
			HZ_SERIALIZE_PROPERTY(Name, node->Name, out);
			if (!node->Description.empty())
			{
				HZ_SERIALIZE_PROPERTY(Description, node->Description, out);
			}
			HZ_SERIALIZE_PROPERTY(Color, nodeColOut, out);
			HZ_SERIALIZE_PROPERTY(Type, Utils::NodeTypeToString(node->Type), out);
			HZ_SERIALIZE_PROPERTY(Size, nodeSizeOut, out);
			HZ_SERIALIZE_PROPERTY(Location, node->State, out);

			out << YAML::Key << "Inputs" << YAML::BeginSeq;
			for (auto in : node->Inputs)
			{
				out << YAML::BeginMap; // in

				HZ_SERIALIZE_PROPERTY(ID, in->ID, out);
				HZ_SERIALIZE_PROPERTY(Name, in->Name, out);
				HZ_SERIALIZE_PROPERTY(Type, std::string(in->GetTypeString()), out);
				HZ_SERIALIZE_PROPERTY(Storage, Utils::StorageKindToString(in->Storage), out);
				HZ_SERIALIZE_PROPERTY(Value, in->Value, out);

				out << YAML::EndMap; // in
			}
			out << YAML::EndSeq; // Inputs

			out << YAML::Key << "Outputs" << YAML::BeginSeq;
			for (auto outp : node->Outputs)
			{
				out << YAML::BeginMap; // outp
				HZ_SERIALIZE_PROPERTY(ID, outp->ID, out);
				HZ_SERIALIZE_PROPERTY(Name, outp->Name, out);

				HZ_SERIALIZE_PROPERTY(Type, std::string(outp->GetTypeString()), out);
				HZ_SERIALIZE_PROPERTY(Storage, Utils::StorageKindToString(outp->Storage), out);
				HZ_SERIALIZE_PROPERTY(Value, outp->Value, out);

				out << YAML::EndMap; // outp
			}
			out << YAML::EndSeq; // Outputs

			if (nodeCallback)
			{
				nodeCallback(out, node);
			}

			out << YAML::EndMap; // node
		}
		out << YAML::EndSeq; // Nodes
	}


	void DefaultGraphSerializer::SerializeLinks(YAML::Emitter& out, const std::vector<Link>& links, std::function<void(YAML::Emitter&, const Link&)> linkCallback)
	{
		out << YAML::Key << "Links" << YAML::Value;
		out << YAML::BeginSeq;
		for (const auto& link : links)
		{
			out << YAML::BeginMap; // link

			const auto& col = link.Color.Value;
			const glm::vec4 colOut(col.x, col.y, col.z, col.w);

			HZ_SERIALIZE_PROPERTY(ID, link.ID, out);
			HZ_SERIALIZE_PROPERTY(StartPinID, link.StartPinID, out);
			HZ_SERIALIZE_PROPERTY(EndPinID, link.EndPinID, out);
			HZ_SERIALIZE_PROPERTY(Color, colOut, out);

			if (linkCallback)
			{
				linkCallback(out, link);
			}

			out << YAML::EndMap; // link
		}
		out << YAML::EndSeq; // Links
	}


	using PinCandidate = DefaultGraphSerializer::DeserializationFactory::PinCandidate;
	using NodeCandidate = DefaultGraphSerializer::DeserializationFactory::NodeCandidate;

	[[nodiscard]] std::optional<std::vector<PinCandidate>> TryLoadInputs(const YAML::Node& inputs, const NodeCandidate& node)
	{
		if (!inputs.IsSequence())
			return {};

		std::vector<PinCandidate> list;

		uint32_t index = 0;
		for (const auto& in : inputs)
		{
			UUID ID;
			std::string pinName;
			//std::string valueStr;
			choc::value::Value value;
			std::string pinType;
			std::string pinStorage;

			HZ_DESERIALIZE_PROPERTY(ID, ID, in, uint64_t(0));
			HZ_DESERIALIZE_PROPERTY(Name, pinName, in, std::string());
			HZ_DESERIALIZE_PROPERTY(Type, pinType, in, std::string());
			HZ_DESERIALIZE_PROPERTY(Storage, pinStorage, in, std::string());
			//HZ_DESERIALIZE_PROPERTY(Value, valueStr, in, std::string());
			HZ_DESERIALIZE_PROPERTY(Value, value, in, choc::value::Value());

			// TODO: load legacy saved valueStr, or manually rewrite YAML files for the new format?

			PinCandidate candidate;
			candidate.ID = ID;
			candidate.Name = pinName;
			candidate.Storage = Utils::StorageKindFromString(pinStorage);
			candidate.Value = value;
			candidate.Kind = PinKind::Input;
			candidate.TypeString = pinType;

			list.push_back(candidate);
		}

		return list;
	}


	[[nodiscard]] std::optional<std::vector<PinCandidate>> TryLoadOutputs(const YAML::Node& outputs, const NodeCandidate& node)
	{
		if (!outputs.IsSequence())
			return {};

		std::vector<PinCandidate> list;

		uint32_t index = 0;
		for (const auto& out : outputs)
		{
			UUID ID;
			std::string pinName;
			//std::string valueStr;
			choc::value::Value value;
			std::string pinType;
			std::string pinStorage;

			HZ_DESERIALIZE_PROPERTY(ID, ID, out, uint64_t(0));
			HZ_DESERIALIZE_PROPERTY(Name, pinName, out, std::string());
			HZ_DESERIALIZE_PROPERTY(Type, pinType, out, std::string());
			HZ_DESERIALIZE_PROPERTY(Storage, pinStorage, out, std::string());
			//HZ_DESERIALIZE_PROPERTY(Value, valueStr, out, std::string());
			HZ_DESERIALIZE_PROPERTY(Value, value, out, choc::value::Value());

			PinCandidate candidate;
			candidate.ID = ID;
			candidate.Name = pinName;
			candidate.Storage = Utils::StorageKindFromString(pinStorage);
			candidate.Value = value;
			candidate.Kind = PinKind::Output;
			candidate.TypeString = pinType;

			list.push_back(candidate);
		}

		return list;
	}


	void DefaultGraphSerializer::TryLoadNodes(YAML::Node& data, std::vector<Node*>& nodes, const DeserializationFactory& factory)
	{
		// TODO: JP. remove exceptions when we implement a dummy "invalid" node/pin types to display to the user?
		//		for now we just stop loading the whole graph if there's any error in the YAML document and/or node fabrication
		for (auto node : data["Nodes"])
		{
			UUID nodeID;
			std::string nodeCategory;
			std::string nodeName;
			std::string nodeDesc;
			std::string location;
			std::string nodeTypeStr;
			glm::vec4 nodeColor;
			glm::vec2 nodeSize;

			HZ_DESERIALIZE_PROPERTY(ID, nodeID, node, uint64_t(0));
			HZ_DESERIALIZE_PROPERTY(Category, nodeCategory, node, std::string());
			HZ_DESERIALIZE_PROPERTY(Name, nodeName, node, std::string());
			HZ_DESERIALIZE_PROPERTY(Description, nodeDesc, node, std::string());
			if (node["Colour"])
			{
				HZ_DESERIALIZE_PROPERTY(Colour, nodeColor, node, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
			}
			else
			{
				HZ_DESERIALIZE_PROPERTY(Color, nodeColor, node, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
			}
			HZ_DESERIALIZE_PROPERTY(Type, nodeTypeStr, node, std::string());	// TODO: YAML serialization for enums to/from string
			HZ_DESERIALIZE_PROPERTY(Size, nodeSize, node, glm::vec2());
			HZ_DESERIALIZE_PROPERTY(Location, location, node, std::string());

			const NodeType nodeType = Utils::NodeTypeFromString(nodeTypeStr);	// TODO: JP. this could also be implmentation specific types

			NodeCandidate candidate;
			candidate.ID = nodeID;
			candidate.Category = nodeCategory;
			candidate.Name = nodeName;
			candidate.Description = nodeDesc;
			candidate.Type = nodeType;
			candidate.NumInputs = node["Inputs"] ? (uint32_t)node["Inputs"].size() : 0;
			candidate.NumOutputs = node["Outputs"] ? (uint32_t)node["Outputs"].size() : 0;

			std::optional<std::vector<PinCandidate>> candidateInputs;
			std::optional<std::vector<PinCandidate>> candidateOutputs;

			auto inputsNode = node["Inputs"];
			if (inputsNode)
			{
				if (!(candidateInputs = TryLoadInputs(inputsNode, candidate)))
				{
					// YAML file contains "Inputs" but we've failed to parse them
					throw std::runtime_error("Failed to load editor Node inputs '" + candidate.Name + "' inputs.");
				}
				else if (candidateInputs->size() != candidate.NumInputs)
				{
					// YAML file contains different number of entries for the Inputs than we've managed to deserialize
					throw std::runtime_error("Deserialized Node Inputs list doesn't match the number of serialized Node '" + candidate.Name + "' inputs.");
				}
			}

			auto outputsNode = node["Outputs"];
			if (outputsNode)
			{
				if (!(candidateOutputs = TryLoadOutputs(outputsNode, candidate)))
				{
					// YAML file contains "Outputs" but we've failed to parse them
					throw std::runtime_error("Failed to load editor Node '" + candidate.Name + "' outputs.");
				}
				else if (candidateOutputs->size() != candidate.NumOutputs)
				{
					// YAML file contains different number of entries for the Outputs than we've managed to deserialize
					throw std::runtime_error("Deserialized Node Outputs list doesn't match the number of serialized Node '" + candidate.Name + "' outputs.");
				}
			}

			// This is not going to load old Node configurations and enforce old to new Topology compatibility
			// TODO: JP. we might want to still load old topology as an "invalid" dummy node to display it to the user
			Node* newNode = factory.ConstructNode(candidate, candidateInputs, candidateOutputs);

			if (!newNode)
			{
				throw std::runtime_error("Failed to construct deserialized Node '" + candidate.Name + "'.");
			}

			newNode->ID = candidate.ID;
			newNode->State = location;
			newNode->Color = ImColor(nodeColor.x, nodeColor.y, nodeColor.z, nodeColor.w);
			newNode->Size = ImVec2(nodeSize.x, nodeSize.y);

			if (newNode->Inputs.size() != candidate.NumInputs || newNode->Outputs.size() != candidate.NumOutputs)
			{
				//delete newNode;

				// Factory Node might have changed and we've deserialized an old version of the Node
				//throw std::runtime_error("Deserialized Node topology doesn't match factory Node '" + candidate.Name + "'.");
				HZ_CONSOLE_LOG_WARN("Deserialized Node topology doesn't match factory Node '" + candidate.Name + "'.");
			}

			// Implementation specific construction and/or validation of Node Pins

			if (candidateInputs)
			{
				for(uint32_t i = 0; i < newNode->Inputs.size(); ++i) {
					Pin* factoryPin = newNode->Inputs[i];

					// find candidate with same name as factory pin
					PinCandidate* candidatePin = nullptr;
					for (auto& pin: *candidateInputs)
					{
						if (Utils::String::RemoveWhitespace(pin.Name) == Utils::String::RemoveWhitespace(factoryPin->Name))
						{
							candidatePin = &pin;
							break;
						}
					}

					if (candidatePin)
					{
						if (!factory.DeserializePin(*candidatePin, factoryPin, candidate))
						{
							delete newNode;
							// This error is pushed by the implementation
							throw std::runtime_error("Failed to deserialize/validate input Pin '" + candidatePin->Name + "' for a Node '" + candidate.Name + "'.");
						}

						factoryPin->ID = candidatePin->ID;
						// There could be multiple candidates with same name, so remove deserialized candidate from list
						candidateInputs->erase(std::remove_if(candidateInputs->begin(), candidateInputs->end(), [candidatePin](const PinCandidate& pin) { return pin.ID == candidatePin->ID; }), candidateInputs->end());
					}
					else
					{
						factoryPin->ID = UUID();
					}
					factoryPin->NodeID = candidate.ID;
					factoryPin->Kind = PinKind::Input;
				}
			}

			if (candidateOutputs)
			{
				for (uint32_t i = 0; i < newNode->Outputs.size(); ++i)
				{
					Pin* factoryPin = newNode->Outputs[i];
					
					// find candidate with same name as factory pin
					PinCandidate* candidatePin = nullptr;
					for (auto& pin : *candidateOutputs)
					{
						if (Utils::String::RemoveWhitespace(pin.Name) == Utils::String::RemoveWhitespace(factoryPin->Name))
						{
							candidatePin = &pin;
							break;
						}
					}

					if (candidatePin)
					{
						if (!factory.DeserializePin(*candidatePin, factoryPin, candidate))
						{
							delete newNode;
							// This error is pushed by the implementation
							throw std::runtime_error("Failed to deserialize/validate output Pin '" + candidatePin->Name + "' for a Node '" + candidate.Name + "'.");
						}

						factoryPin->ID = candidatePin->ID;
						// There could be multiple candidates with same name, so remove deserialized candidate from list
						candidateOutputs->erase(std::remove_if(candidateOutputs->begin(), candidateOutputs->end(), [candidatePin](const PinCandidate& pin) { return pin.ID == candidatePin->ID; }), candidateOutputs->end());
					}
					else
					{
						factoryPin->ID = UUID();
					}
					factoryPin->NodeID = candidate.ID;
					factoryPin->Kind = PinKind::Output;
				}
			}

			if (factory.PostConstructNode)
			{
				factory.PostConstructNode(node, newNode);
			}

			nodes.push_back(newNode);
		}
	}

	void DefaultGraphSerializer::TryLoadLinks(YAML::Node& data, std::vector<Link>& links, std::function<void(YAML::Node&, Link&)> linkCallback)
	{
		for (auto link : data["Links"])
		{
			UUID ID;
			UUID StartPinID;
			UUID EndPinID;
			glm::vec4 color;

			HZ_DESERIALIZE_PROPERTY(ID, ID, link, uint64_t(0));
			HZ_DESERIALIZE_PROPERTY(StartPinID, StartPinID, link, uint64_t(0));
			HZ_DESERIALIZE_PROPERTY(EndPinID, EndPinID, link, uint64_t(0));
			if (link["Colour"])
			{
				HZ_DESERIALIZE_PROPERTY(Colour, color, link, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
			}
			else
			{
				HZ_DESERIALIZE_PROPERTY(Color, color, link, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
			}
			links.emplace_back(StartPinID, EndPinID);
			links.back().ID = ID;
			links.back().Color = ImColor(color.x, color.y, color.z, color.w);
			if (linkCallback)
			{
				linkCallback(link, links.back());
			}
		}
	}

} // namespace Hazel
