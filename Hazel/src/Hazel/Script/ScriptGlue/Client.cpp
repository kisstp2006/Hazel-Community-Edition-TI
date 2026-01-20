#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Net::Client* Net_Client_Constructor()
	{
		Net::Client* client = hnew Net::Client();
		ScriptEngine::SetActiveClient(client);
		return client;
	}

	void Net_Client_Destructor(Net::Client* _this)
	{
		HZ_CORE_VERIFY(_this);
		hdelete _this;
		ScriptEngine::SetActiveClient(nullptr);
	}

	void Net_Client_ConnectToServer(Net::Client* _this, uint64_t clientUUID, Coral::ManagedObject* clientProxy, Coral::String serverAddress)
	{
		HZ_CORE_VERIFY(_this);
		_this->SetDataReceivedCallback([_this, clientUUID, proxy = *clientProxy](const Buffer data)
		{
			Coral::Array<uint8_t> buffer = Coral::Array<uint8_t>::New(data.Data, data.Size);
			proxy.InvokeMethod("OnDataReceivedInternal", clientUUID, buffer);
		});

		_this->ConnectToServer(serverAddress);

#if 0
		const auto& scriptEngine = ScriptEngine::GetInstance();
		const Coral::Type* type = scriptEngine.GetTypeByName("Hazel.Net.Client");
		auto instance = type->CreateInstance();
		instance.InvokeMethod("OnCreate");

		_this->SetDataReceivedCallback([managedObject](const Buffer data)
		{
			Coral::Array<uint8_t> buffer = Coral::Array<uint8_t>::New(data.Data, data.Size);
			managedObject.InvokeMethod("OnDataReceivedInternal", buffer);
		});
#endif
	}

	void Net_Client_Disconnect(Net::Client* _this)
	{
		HZ_CORE_VERIFY(_this);
		_this->Disconnect();
	}

	Net::Client::ConnectionStatus Net_Client_GetConnectionStatus(Net::Client* _this)
	{
		HZ_CORE_VERIFY(_this);
		return _this->GetConnectionStatus();
	}

	void Net_Client_SendString(Net::Client* _this, Coral::String message)
	{
		HZ_CORE_VERIFY(_this);
		_this->SendString(message);
	}

	void Net_Client_SendBuffer(Net::Client* _this, Coral::Array<uint8_t> buffer)
	{
		HZ_CORE_VERIFY(_this);
		_this->SendBuffer(Buffer(buffer.Data(), buffer.Length()));
	}

}
