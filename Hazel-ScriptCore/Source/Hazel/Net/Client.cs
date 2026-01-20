using Coral.Managed;
using Coral.Managed.Interop;
using System;
using System.Collections.Generic;
using System.Reflection.Metadata.Ecma335;

namespace Hazel.Net
{
	public enum ClientConnectionStatus
	{
		Disconnected = 0, Connected, Connecting, FailedToConnect
	}

	public class Client
	{
		public event Action<byte[]>? DataReceivedEvent;

		private UUID m_UUID;
		private ClientProxy m_Proxy;

		public UUID ID { get => m_UUID; }

		public Client()
		{
			m_UUID = new UUID();
			m_Proxy = new ClientProxy(this);
			unsafe { m_UnmanagedInstance = InternalCalls.Net_Client_Constructor(); }
		}

		~Client()
		{
			unsafe { InternalCalls.Net_Client_Destructor(m_UnmanagedInstance); }
		}

		public ClientConnectionStatus ConnectionStatus
		{ 
			get
			{
				unsafe { return InternalCalls.Net_Client_GetConnectionStatus(m_UnmanagedInstance); }
			} 
		}

		public void ConnectToServer(string serverAddress)
		{
			NativeInstance<object> proxy = m_Proxy;
			unsafe { InternalCalls.Net_Client_ConnectToServer(m_UnmanagedInstance, m_UUID.ID, &proxy, serverAddress); }
		}

		public void Disconnect()
		{
			unsafe { InternalCalls.Net_Client_Disconnect(m_UnmanagedInstance); }
		}

		public void SendString(string message)
		{
			unsafe { InternalCalls.Net_Client_SendString(m_UnmanagedInstance, message); }
		}

		public void SendBuffer(byte[] buffer)
		{
			unsafe { InternalCalls.Net_Client_SendBuffer(m_UnmanagedInstance, buffer); }
		}

		internal IntPtr m_UnmanagedInstance;

		internal void OnDataReceivedInternal(byte[] data)
		{
			DataReceivedEvent?.Invoke(data);
		}
	}

	internal class ClientProxy
	{
		private static Dictionary<UUID, Client> s_ActiveClients = new Dictionary<UUID, Client>();

		private UUID m_ClientUUID;

		internal ClientProxy(Client client)
		{
			m_ClientUUID = client.ID;
			s_ActiveClients[m_ClientUUID] = client;
		}

		~ClientProxy()
		{
			s_ActiveClients.Remove(m_ClientUUID);
		}

		private void OnDataReceivedInternal(ulong uuid, byte[] data)
		{
			UUID clientUUID = new UUID(uuid);

			if (!s_ActiveClients.ContainsKey(clientUUID))
			{
				Log.Error($"[ClientProxy] Invalid client ID! ({clientUUID.ToString()})");
				return;
			}

			Client client = s_ActiveClients[clientUUID];
			client.OnDataReceivedInternal(data);
		}
		
	}
}
