#pragma once
#include "Hazel/Core/Base.h"
#include "Hazel/Core/Identifier.h"
#include "Hazel/Core/UUID.h"
#include "Hazel/Serialization/Serialization.h"

#include <choc/containers/choc_Value.h>


namespace Hazel::AnimationGraph {

	struct Prototype
	{
		std::string DebugName;
		UUID ID;

		UUID MeshHandle;

		Prototype(UUID meshHandle = 0) : MeshHandle(meshHandle) {}

		struct Endpoint
		{
			Identifier ID;
			choc::value::Value DefaultValue;

			Endpoint(Identifier id, choc::value::ValueView defaultValue) : ID(id), DefaultValue(defaultValue) {}
			Endpoint() : ID(0), DefaultValue() {}
		};

		std::vector<Endpoint> Inputs;
		std::vector<Endpoint> Outputs;
		std::vector<Endpoint> LocalVariablePlugs;

		struct Node
		{
			Identifier TypeID; // Used to call Factory to create the right node type
			UUID ID;
			std::vector<Endpoint> DefaultValuePlugs;

			Scope<Prototype> Subroutine;

			Node(Identifier typeID, UUID id) : TypeID(typeID), ID(id) {}
			Node() : TypeID(0), ID(0) {}
		};

		std::vector<Node> Nodes;

		struct Connection
		{
			enum EType : uint8_t
			{
				NodeValue_NodeValue = 0,
				NodeEvent_NodeEvent = 1,
				GraphValue_NodeValue = 2,
				GraphValue_GraphOutValue = 4,
				GraphEvent_NodeEvent = 5,
				NodeValue_GraphOutValue = 6,
				NodeEvent_GraphOutEvent = 7,
				GraphEvent_GraphOutEvent = 8,  // There's nothing stopping a user from connecting a graph input of type "trigger" directly to a graph output event.
				LocalVariable_NodeValue = 9,
				//LocalVariable_NodeEvent = 10,  // not needed, as these connections get re-routed to NodeEvent_XXXX during compilation
				LocalVariable_GraphOutValue = 11,
				GraphEvent_GraphEvent = 12,  // GraphTrigger is an event that is "private" to the graph, i.e., not exposed to the outside world.
				NodeEvent_GraphEvent = 13,
			};

			struct Endpoint
			{
				UUID NodeID;
				Identifier EndpointID;
			};
			Endpoint Source;
			Endpoint Destination;

			EType Type;

			Connection(Endpoint&& source, Endpoint&& destination, EType connectionType) : Source(source), Destination(destination), Type(connectionType) {}
			Connection() : Source{ 0, 0 }, Destination{ 0, 0 }, Type(NodeValue_NodeValue) {}
		};

		std::vector<Connection> Connections;
	};

} // namespace Hazel::AnimationGraph


SERIALIZABLE(Hazel::AnimationGraph::Prototype,
	&Hazel::AnimationGraph::Prototype::DebugName,
	&Hazel::AnimationGraph::Prototype::ID,
	&Hazel::AnimationGraph::Prototype::MeshHandle,
	&Hazel::AnimationGraph::Prototype::Inputs,
	&Hazel::AnimationGraph::Prototype::Outputs,
	&Hazel::AnimationGraph::Prototype::LocalVariablePlugs,
	&Hazel::AnimationGraph::Prototype::Nodes,
	&Hazel::AnimationGraph::Prototype::Connections
);

SERIALIZABLE(Hazel::AnimationGraph::Prototype::Endpoint,
	&Hazel::AnimationGraph::Prototype::Endpoint::ID,
	&Hazel::AnimationGraph::Prototype::Endpoint::DefaultValue
);

SERIALIZABLE(Hazel::AnimationGraph::Prototype::Node,
	&Hazel::AnimationGraph::Prototype::Node::TypeID,
	&Hazel::AnimationGraph::Prototype::Node::ID,
	&Hazel::AnimationGraph::Prototype::Node::DefaultValuePlugs,
	&Hazel::AnimationGraph::Prototype::Node::Subroutine
);

SERIALIZABLE(Hazel::AnimationGraph::Prototype::Connection,
	&Hazel::AnimationGraph::Prototype::Connection::Source,
	&Hazel::AnimationGraph::Prototype::Connection::Destination,
	&Hazel::AnimationGraph::Prototype::Connection::Type
);

SERIALIZABLE(Hazel::AnimationGraph::Prototype::Connection::Endpoint,
	&Hazel::AnimationGraph::Prototype::Connection::Endpoint::NodeID,
	&Hazel::AnimationGraph::Prototype::Connection::Endpoint::EndpointID
);


namespace Hazel::Serialization::Impl {

	template<>
	HZ_EXPLICIT_STATIC inline size_t SerializedSizeImpl(const Hazel::Scope<Hazel::AnimationGraph::Prototype>& v)
	{
		if (v)
		{
			return 1 + SerializedSize(*v);
		}
		else
		{
			return 1;
		}
	}

	template<>
	HZ_EXPLICIT_STATIC inline bool SerializeImpl(Hazel::StreamWriter* writer, const Hazel::Scope<Hazel::AnimationGraph::Prototype>& v)
	{
		if (v)
		{
			writer->WriteRaw((uint8_t)1);
			Serialization::Serialize(writer, *v);
		}
		else
		{
			writer->WriteRaw((uint8_t)0);
		}

		return true;
	}

	template<>
	HZ_EXPLICIT_STATIC inline bool DeserializeImpl(Hazel::StreamReader* reader, Hazel::Scope<Hazel::AnimationGraph::Prototype>& v)
	{
		uint8_t hasValue;
		reader->ReadRaw(hasValue);
		if (hasValue)
		{
			v = Hazel::CreateScope<Hazel::AnimationGraph::Prototype>();
			Serialization::Deserialize(reader, *v);
		}
		else
		{
			v = nullptr;
		}
		return true;
	}

} // namespace Hazel::Serialization::Impl
