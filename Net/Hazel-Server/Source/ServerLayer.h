#pragma once

#include "Hazel/Core/Layer.h"
#include "Hazel/Networking/Server.h"

#include "Hazel/Asset/AssetManager.h"

#ifdef HZ_HEADLESS
#include "HeadlessConsole.h"
#else
#include "Console.h"
#endif

#include <filesystem>

namespace Hazel::Net {

	class ServerLayer : public Layer
	{
	public:
		ServerLayer(const std::filesystem::path& projectPath);

		virtual void OnAttach() override;
		virtual void OnDetach() override;
		virtual void OnEvent(Event& e) override;
		virtual void OnUpdate(Timestep ts) override;

#ifndef HZ_HEADLESS
		virtual void OnImGuiRender() override;
#endif
	private:
		bool OpenProject();

		void OnScenePlay();
		void OnSceneStop();

		void LoadScene(AssetHandle sceneHandle);
		void QueueSceneTransition(AssetHandle handle);

		// Server event callbacks
		void OnClientConnected(const ClientInfo& clientInfo);
		void OnClientDisconnected(const ClientInfo& clientInfo);
		void OnDataReceived(const ClientInfo& clientInfo, const Buffer buffer);

		////////////////////////////////////////////////////////////////////////////////
		// Handle incoming messages
		////////////////////////////////////////////////////////////////////////////////
		void OnMessageReceived(const Net::ClientInfo& clientInfo, std::string_view message);
		void OnClientConnectionRequest(const ClientInfo& clientInfo, uint32_t userColor, std::string_view username);
		void OnClientUpdate(const ClientInfo& clientInfo, uint32_t userColor, std::string_view username);
		////////////////////////////////////////////////////////////////////////////////

		////////////////////////////////////////////////////////////////////////////////
		// Commands
		////////////////////////////////////////////////////////////////////////////////
		void Quit();
		////////////////////////////////////////////////////////////////////////////////

		void OnConsoleMessageSend(std::string_view message);
		void OnCommand(std::string_view command);
		
#ifndef HZ_HEADLESS
		float UI_DrawTitlebar();
		void UI_DrawMenubar();
		bool UI_TitleBarHitTest(int /*x*/, int /*y*/) const;
		void UI_HandleManualWindowResize();
		
		void UI_ShowAboutPopup();
#endif
	private:
		std::filesystem::path m_ProjectPath;

		Ref<Scene> m_RuntimeScene;
		Ref<AssetPack> m_AssetPack;

		std::vector<std::function<void()>> m_PostSceneUpdateQueue;

#ifdef HZ_HEADLESS
		HeadlessConsole m_Console{ "Server Console" };
#else
		ImGuiEx::Console m_Console{ "Server Console" };
#endif

		// Send client list every ten seconds
		const float m_ClientListInterval = 10.0f;
		float m_ClientListTimer = m_ClientListInterval;

		bool m_TitleBarHovered = false;
		uint32_t m_TitleBarTargetColor;
		uint32_t m_TitleBarActiveColor;
		uint32_t m_TitleBarPreviousColor;
		bool m_AnimateTitleBarColor = true;

		std::string m_SceneFilePath = "Scene.hscene";
	};

}
