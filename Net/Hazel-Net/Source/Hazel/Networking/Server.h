#pragma once

#include "Hazel/Core/Buffer.h"

#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#ifndef STEAMNETWORKINGSOCKETS_OPENSOURCE
#include <steam/steam_api.h>
#endif

#include <string>
#include <map>
#include <thread>
#include <functional>

namespace Hazel::Net {

	using ClientID = HSteamNetConnection;

	struct ClientInfo
	{
		ClientID ID;
		std::string ConnectionDesc;
	};

	class Server
	{
	public:
		using DataReceivedCallback = std::function<void(const ClientInfo&, const Buffer)>;
		using ClientConnectedCallback = std::function<void(const ClientInfo&)>;
		using ClientDisconnectedCallback = std::function<void(const ClientInfo&)>;
		using ConsoleMessageCallback = std::function<void(std::string_view)>;
	public:
		Server() = default;
		~Server();

		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		// Start and Stop the server
		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		void Start(int port);
		void Stop();

		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		// Set callbacks for server events
		// These callbacks will be called from the server thread
		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		void SetDataReceivedCallback(const DataReceivedCallback& function);
		void SetClientConnectedCallback(const ClientConnectedCallback& function);
		void SetClientDisconnectedCallback(const ClientDisconnectedCallback& function);
		void SetConsoleMessageCallback(const ConsoleMessageCallback& function);

		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		// Send Data
		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		void SendBufferToClient(ClientID clientID, Buffer buffer, bool reliable = true);
		void SendBufferToAllClients(Buffer buffer, ClientID excludeClientID = 0, bool reliable = true);

		void SendStringToClient(ClientID clientID, const std::string& string, bool reliable = true);
		void SendStringToAllClients(const std::string& string, ClientID excludeClientID = 0, bool reliable = true);

		template<typename T>
		void SendDataToClient(ClientID clientID, const T& data, bool reliable = true)
		{
			SendBufferToClient(clientID, Buffer(&data, sizeof(T)), reliable);
		}

		template<typename T>
		void SendDataToAllClients(const T& data, ClientID excludeClientID = 0, bool reliable = true)
		{
			SendBufferToAllClients(Buffer(&data, sizeof(T)), excludeClientID, reliable);
		}
		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		void KickClient(ClientID clientID);

		bool IsRunning() const { return m_Running; }
		const std::map<ClientID, ClientInfo>& GetConnectedClients() const { return m_ConnectedClients; }

		void OnConsoleMessage(std::string_view message);
	private:
		void NetworkThreadFunc(); // Server thread

		static void ConnectionStatusChangedCallback(SteamNetConnectionStatusChangedCallback_t* info);
		void OnConnectionStatusChanged(SteamNetConnectionStatusChangedCallback_t* info);

		// Server functionality
		void PollIncomingMessages();
		void SetClientNick(ClientID hConn, const char* nick);
		void PollConnectionStateChanges();

		void OnFatalError(const std::string& message);
	private:
		std::thread m_NetworkThread;
		DataReceivedCallback m_DataReceivedCallback;
		ClientConnectedCallback m_ClientConnectedCallback;
		ClientDisconnectedCallback m_ClientDisconnectedCallback;
		ConsoleMessageCallback m_ConsoleMessageCallback;

		int m_Port = 0;
		bool m_Running = false;
		std::map<ClientID, ClientInfo> m_ConnectedClients;

		ISteamNetworkingSockets* m_Interface = nullptr;
		HSteamListenSocket m_ListenSocket = 0u;
		HSteamNetPollGroup m_PollGroup = 0u;
	};

}
