#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Net::Server* Net_Server_Constructor()
	{
		Net::Server* server = hnew Net::Server();
		ScriptEngine::SetActiveServer(server);
		return server;
	}

	void Net_Server_Destructor(Net::Server* _this)
	{
		HZ_CORE_VERIFY(_this);
		hdelete _this;
		ScriptEngine::SetActiveServer(nullptr);
	}

	void Net_Server_Start(Net::Server* _this, int port, uint64_t serverUUID, Coral::ManagedObject* serverProxy)
	{
		HZ_CORE_VERIFY(_this);
		_this->Start(port);

		_this->SetDataReceivedCallback([_this, serverUUID, proxy = *serverProxy](const Net::ClientInfo& clientInfo, const Buffer data)
		{
			Coral::Array<uint8_t> buffer = Coral::Array<uint8_t>::New(data.Data, data.Size);
			proxy.InvokeMethod("OnDataReceivedInternal", serverUUID, (uint32_t)clientInfo.ID, buffer);
		});

		_this->SetClientConnectedCallback([_this, serverUUID, proxy = *serverProxy](const Net::ClientInfo& clientInfo)
		{
			proxy.InvokeMethod("OnClientConnectedInternal", serverUUID, (uint32_t)clientInfo.ID);
		});

		_this->SetClientDisconnectedCallback([_this, serverUUID, proxy = *serverProxy](const Net::ClientInfo& clientInfo)
		{
			proxy.InvokeMethod("OnClientDisconnectedInternal", serverUUID, (uint32_t)clientInfo.ID);
		});

		_this->SetConsoleMessageCallback([_this, serverUUID, proxy = *serverProxy](std::string_view message)
		{
			proxy.InvokeMethod("OnConsoleMessageInternal", serverUUID, Coral::String::New(message));
		});
	}

	void Net_Server_Stop(Net::Server* _this)
	{
		HZ_CORE_VERIFY(_this);
		_this->Stop();
	}

	void Net_Server_SendStringToAllClients(Net::Server* _this, Coral::String message, uint32_t excludeClientID, bool reliable)
	{
		HZ_CORE_VERIFY(_this);
		_this->SendStringToAllClients(message, excludeClientID, reliable);
	}

	void Net_Server_SendBufferToAllClients(Net::Server* _this, Coral::Array<uint8_t> buffer)
	{
		HZ_CORE_VERIFY(_this);
		_this->SendBufferToAllClients(Buffer(buffer.Data(), buffer.Length()));
	}

	Coral::String Net_Server_GetClientDescription(Net::Server* _this, uint32_t clientID)
	{
		HZ_CORE_VERIFY(_this);

		if (!_this->GetConnectedClients().contains(clientID))
			return Coral::String::New("");

		const std::string& desc = _this->GetConnectedClients().at(clientID).ConnectionDesc;
		return Coral::String::New(desc);
	}

}
