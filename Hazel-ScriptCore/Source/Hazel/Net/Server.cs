using Coral.Managed.Interop;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;

namespace Hazel.Net
{
	public class Server
	{
		public event Action<uint, byte[]>? DataReceivedEvent;
		public event Action<uint>? ClientConnectedEvent;
		public event Action<uint>? ClientDisconnectedEvent;
		public event Action<string>? ConsoleMessageEvent;

		private UUID m_UUID;
		private ServerProxy m_Proxy;

		public UUID ID { get => m_UUID; }

		public Server()
		{
			m_UUID = new UUID();
			m_Proxy = new ServerProxy(this);
			unsafe { m_UnmanagedInstance = InternalCalls.Net_Server_Constructor(); }
		}

		~Server()
		{
			unsafe { InternalCalls.Net_Server_Destructor(m_UnmanagedInstance); }
		}

		public void Start(int port)
		{
			NativeInstance<object> proxy = m_Proxy;
			unsafe { InternalCalls.Net_Server_Start(m_UnmanagedInstance, port, m_UUID.ID, &proxy); }
		}

		public void Stop()
		{
			unsafe { InternalCalls.Net_Server_Stop(m_UnmanagedInstance); }
		}

		public void SendStringToAllClients(string message)
		{
			unsafe { InternalCalls.Net_Server_SendStringToAllClients(m_UnmanagedInstance, message, 0, true); }
		}

		public void SendBufferToAllClients(byte[] buffer)
		{
			unsafe { InternalCalls.Net_Server_SendBufferToAllClients(m_UnmanagedInstance, buffer); }
		}

		public string GetClientDescription(uint clientID)
		{
			unsafe { return InternalCalls.Net_Server_GetClientDescription(m_UnmanagedInstance, clientID); }
		}

		internal IntPtr m_UnmanagedInstance;

		internal void OnDataReceivedInternal(uint clientID, byte[] data) => DataReceivedEvent?.Invoke(clientID, data);
		internal void OnClientConnectedInternal(uint clientID) => ClientConnectedEvent?.Invoke(clientID);
		internal void OnClientDisconnectedInternal(uint clientID) => ClientDisconnectedEvent?.Invoke(clientID);
		internal void OnConsoleMessageInternal(string message) => ConsoleMessageEvent?.Invoke(message);

	}

	internal class ServerProxy
	{
		private static Dictionary<UUID, Server> s_ActiveServers = new Dictionary<UUID, Server>();

		private UUID m_ServerUUID;

		internal ServerProxy(Server server)
		{
			m_ServerUUID = server.ID;
			s_ActiveServers[m_ServerUUID] = server;
		}

		~ServerProxy()
		{
			s_ActiveServers.Remove(m_ServerUUID);
		}

		private void OnDataReceivedInternal(ulong uuid, uint clientID, byte[] data)
		{
			UUID serverUUID = new UUID(uuid);

			if (!s_ActiveServers.ContainsKey(serverUUID))
			{
				Log.Error($"[ClientProxy] Invalid server ID! ({serverUUID.ToString()})");
				return;
			}

			Server server = s_ActiveServers[serverUUID];
			server.OnDataReceivedInternal(clientID, data);
		}

		private void OnClientConnectedInternal(ulong uuid, uint clientID)
		{
			UUID serverUUID = new UUID(uuid);

			if (!s_ActiveServers.ContainsKey(serverUUID))
			{
				Log.Error($"[ClientProxy] Invalid server ID! ({serverUUID.ToString()})");
				return;
			}

			Server server = s_ActiveServers[serverUUID];
			server.OnClientConnectedInternal(clientID);
		}

		private void OnClientDisconnectedInternal(ulong uuid, uint clientID)
		{
			UUID serverUUID = new UUID(uuid);

			if (!s_ActiveServers.ContainsKey(serverUUID))
			{
				Log.Error($"[ClientProxy] Invalid server ID! ({serverUUID.ToString()})");
				return;
			}

			Server server = s_ActiveServers[serverUUID];
			server.OnClientDisconnectedInternal(clientID);
		}

		private void OnConsoleMessageInternal(ulong uuid, string message)
		{
			UUID serverUUID = new UUID(uuid);

			if (!s_ActiveServers.ContainsKey(serverUUID))
			{
				Log.Error($"[ClientProxy] Invalid server ID! ({serverUUID.ToString()})");
				return;
			}

			Server server = s_ActiveServers[serverUUID];
			server.OnConsoleMessageInternal(message);
		}

	}
}
