#pragma once
#include "Hazel/Core/UUID.h"
#include "Hazel/Core/Identifier.h"
#include "containers/choc_Value.h"

#include "Hazel/Serialization/Serialization.h"

namespace Hazel
{
	class StreamWriter;
	class StreamReader;
}

namespace Hazel::SoundGraph
{
	//==============================================================================
	/// SoundGraph Prototype, used to construct instances of SoundGraph for playback
	struct Prototype : public RefCounted
	{
		std::string DebugName;
		UUID ID;

		struct Endpoint
		{
			Identifier EndpointID;
			choc::value::Value DefaultValue;

			Endpoint(Identifier ID, choc::value::ValueView defaultValue)
				: EndpointID(ID), DefaultValue(defaultValue) {}

			Endpoint()
				: EndpointID(0), DefaultValue() {}

			static void Serialize(Hazel::StreamWriter* writer, const Endpoint& endpoint);
			static void Deserialize(Hazel::StreamReader* reader, Endpoint& endpoint);
		};

		//==============================================================================
		/// Graph IO
		std::vector<Endpoint> Inputs, Outputs;

		// TODO: this should be removed and output channels should have hardcoded ids
		std::vector<Identifier> OutputChannelIDs;

		std::vector<Endpoint> LocalVariablePlugs;

		//==============================================================================
		/// Nodes
		struct Node
		{
			Identifier NodeTypeID; // Used to call Factory to create the right node type
			UUID ID;
			std::vector<Endpoint> DefaultValuePlugs;

			Node(Identifier typeID, UUID uniqueID) : NodeTypeID(typeID), ID(uniqueID) {}
			Node() : NodeTypeID(0), ID(0) {}

			static void Serialize(Hazel::StreamWriter* writer, const Node& endpoint);
			static void Deserialize(Hazel::StreamReader* reader, Node& endpoint);
		};

		std::vector<Node> Nodes;

		//==============================================================================
		/// Connections
		struct Connection
		{
			enum EType
			{
				NodeValue_NodeValue = 0,
				NodeEvent_NodeEvent = 1,
				GraphValue_NodeValue = 2,
				GraphEvent_NodeEvent = 3,
				NodeValue_GraphValue = 4,
				NodeEvent_GraphEvent = 5,
				LocalVariable_NodeValue = 6,
			};

			struct Endpoint
			{
				UUID NodeID;
				Identifier EndpointID;
			};

			Endpoint Source, Destination;
			EType Type;

			Connection(Endpoint&& source, Endpoint&& destination, EType connectionType)
				: Source(source), Destination(destination), Type(connectionType)
			{}

			Connection()
				: Source{ 0, 0 }, Destination{ 0, 0 }, Type(NodeValue_NodeValue) {}

			static void Serialize(Hazel::StreamWriter* writer, const Connection& endpoint);
			static void Deserialize(Hazel::StreamReader* reader, Connection& endpoint);
		};

		// Used to create a copy of the graph
		std::vector<Connection> Connections;

		static void Serialize(Hazel::StreamWriter* writer, const Prototype& prototype);
		static void Deserialize(Hazel::StreamReader* reader, Prototype& prototype);
	};

} // namspace Hazel::SoundGraph


SERIALIZABLE(Hazel::SoundGraph::Prototype,
	&Hazel::SoundGraph::Prototype::DebugName,
	&Hazel::SoundGraph::Prototype::ID,
	&Hazel::SoundGraph::Prototype::Inputs,
	&Hazel::SoundGraph::Prototype::Outputs,
	&Hazel::SoundGraph::Prototype::OutputChannelIDs,
	&Hazel::SoundGraph::Prototype::LocalVariablePlugs,
	&Hazel::SoundGraph::Prototype::Nodes,
	&Hazel::SoundGraph::Prototype::Connections);

SERIALIZABLE(Hazel::SoundGraph::Prototype::Node,
	&Hazel::SoundGraph::Prototype::Node::NodeTypeID,
	&Hazel::SoundGraph::Prototype::Node::ID,
	&Hazel::SoundGraph::Prototype::Node::DefaultValuePlugs);


namespace Hazel::Serialization::Impl {

	template<>
	HZ_EXPLICIT_STATIC inline bool SerializeImpl(Hazel::StreamWriter* writer, const Hazel::SoundGraph::Prototype::Connection& v)
	{
		writer->WriteRaw(v);
		return true;
	}

	template<>
	HZ_EXPLICIT_STATIC inline bool DeserializeImpl(Hazel::StreamReader* reader, Hazel::SoundGraph::Prototype::Connection& v)
	{
		reader->ReadRaw(v);
		return true;
	}

} // namespace Hazel::Serialization::Impl
