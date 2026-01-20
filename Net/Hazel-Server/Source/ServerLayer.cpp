#include "hzpch.h"
#include "ServerLayer.h"

#include "Hazel/Audio/SoundObject.h"
#include "Hazel/Core/Application.h"
#include "Hazel/Core/Input.h"
#include "Hazel/Editor/EditorResources.h"
#include "Hazel/Project/Project.h"
#include "Hazel/Project/ProjectSerializer.h"
#include "Hazel/Scene/Prefab.h"
#include "Hazel/Scene/SceneSerializer.h"
#include "Hazel/Script/ScriptEngine.h"
#include "Hazel/Serialization/AssetPack.h"
#include "Hazel/Serialization/MemoryStream.h"
#include "Hazel/Utilities/StringUtils.h"

#ifndef HZ_HEADLESS
#include "Hazel/ImGui/ImGuiEx.h"
#include "Hazel/ImGui/ImGuiFonts.h"
#include "Hazel/ImGui/ImGuiUtilities.h"
#endif

#include <GLFW/include/GLFW/glfw3.h>
#include <imgui/imgui.h>
#include <yaml-cpp/yaml.h>

#include <fstream>
#include <iostream>

namespace Hazel::Net {

	ServerLayer::ServerLayer(const std::filesystem::path& projectPath)
		: m_ProjectPath(projectPath)
	{
	}

	void ServerLayer::OnAttach()
	{
		if (!OpenProject())
		{
#ifdef HZ_HEADLESS
			m_Console.AddMessage("Press <Enter> key to exit...");
#endif
			Application::Get().Close();
			return;
		}

		OnScenePlay();

		const int Port = 8192;

		// m_Server = std::make_unique<Server>();
		// m_Server->SetClientConnectedCallback([this](const ClientInfo& clientInfo) { OnClientConnected(clientInfo); });
		// m_Server->SetClientDisconnectedCallback([this](const ClientInfo& clientInfo) { OnClientDisconnected(clientInfo); });
		// m_Server->SetDataReceivedCallback([this](const ClientInfo& clientInfo, const Buffer data) { OnDataReceived(clientInfo, data); });
		// m_Server->Start();

		m_Console.AddTaggedMessage("Info", "Started server on port {}", Port);
		m_Console.SetMessageSendCallback([this](std::string_view message) { OnConsoleMessageSend(message); });

		HZ_NOT_HEADLESS(m_TitleBarActiveColor = m_TitleBarTargetColor = Colors::Theme::titlebarGreen);

		EditorResources::Init();
	}

	void ServerLayer::OnDetach()
	{
		if (m_RuntimeScene)
		{
			OnSceneStop();
		}

		ScriptEngine::GetMutable().SetCurrentScene(nullptr);
		ScriptEngine::GetMutable().SetSceneRenderer(nullptr);

		HZ_CORE_VERIFY(!m_RuntimeScene || m_RuntimeScene->GetRefCount() == 1);
		m_RuntimeScene = nullptr;

		//m_Server->Stop();
		// wait for server to stop here?
	}

	void ServerLayer::OnEvent(Event& e)
	{
		m_RuntimeScene->OnEvent(e);

		EventDispatcher dispatcher(e);
#ifndef HZ_HEADLESS
		dispatcher.Dispatch<WindowTitleBarHitTestEvent>([this](WindowTitleBarHitTestEvent& event)
		{
			event.SetHit(UI_TitleBarHitTest(event.GetX(), event.GetY()));
			return true;
		});
#endif
	}

	void ServerLayer::OnUpdate(Timestep ts)
	{
		AssetManager::SyncWithAssetThread();

		m_RuntimeScene->OnUpdateRuntime(ts);

		auto sceneUpdateQueue = m_PostSceneUpdateQueue;
		m_PostSceneUpdateQueue.clear();
		for (auto& fn : sceneUpdateQueue)
			fn();
	}

	bool ServerLayer::OpenProject()
	{
		Ref<Project> project = Ref<Project>::Create();
		ProjectSerializer serializer(project);
		serializer.DeserializeRuntime(m_ProjectPath / project->GetConfig().AssetDirectory / "Project.hdat");

		// Load asset pack
		m_AssetPack = AssetPack::Load(std::filesystem::path(project->GetConfig().ProjectDirectory) / "ServerAssetPack.hap");
		if (!m_AssetPack)
		{
			m_Console.AddTaggedMessage("Error", "Failed to load AssetPack from {0}", std::filesystem::path(project->GetConfig().ProjectDirectory) / "ServerAssetPack.hap");
			HZ_NOT_HEADLESS(HZ_CORE_ERROR("Failed to load AssetPack from {0}", std::filesystem::path(project->GetConfig().ProjectDirectory) / "ServerAssetPack.hap"));
			return false;
		}

		m_Console.AddTaggedMessage("Info", std::format("AssetPack {0}", m_AssetPack->GetBuildVersion()));
		Project::SetActiveRuntime(project, m_AssetPack);

		Buffer appBinary = m_AssetPack->ReadAppBinary();
		ScriptEngine::GetMutable().LoadProjectAssemblyServerRuntime(appBinary);
		appBinary.Release();

		LoadScene(project->GetConfig().StartSceneHandle);
		if (!m_RuntimeScene)
		{
			m_Console.AddTaggedMessage("Error", "Failed to load start scene");
			HZ_NOT_HEADLESS(HZ_CORE_ERROR("Failed to load start scene"));
			return false;
		}

		return true;
	}

	void ServerLayer::OnScenePlay()
	{
		m_RuntimeScene->SetSceneTransitionCallback([this](AssetHandle scene) { QueueSceneTransition(scene); });
		ScriptEngine::GetMutable().SetCurrentScene(m_RuntimeScene);
		m_RuntimeScene->OnRuntimeStart();
	}

	void ServerLayer::OnSceneStop()
	{
		m_RuntimeScene->OnRuntimeStop();
	}

	void ServerLayer::LoadScene(AssetHandle sceneHandle)
	{
		m_RuntimeScene = Project::GetRuntimeAssetManager()->LoadScene(sceneHandle);
		m_RuntimeScene->SetSceneTransitionCallback([this](AssetHandle handle) { QueueSceneTransition(handle); });

		ScriptEngine::GetMutable().SetCurrentScene(m_RuntimeScene);
	}

	void ServerLayer::QueueSceneTransition(AssetHandle handle)
	{
		m_PostSceneUpdateQueue.push_back([this, handle]()
		{
			m_RuntimeScene->OnRuntimeStop();
			LoadScene(handle);
			m_RuntimeScene->OnRuntimeStart();
		});
	}

#ifndef HZ_HEADLESS
	void ServerLayer::OnImGuiRender()
	{
		// ImGui + Dockspace Setup ------------------------------------------------------------------------------
		ImGuiIO& io = ImGui::GetIO();
		ImGuiStyle& style = ImGui::GetStyle();
		auto boldFont = io.Fonts->Fonts[0];
		auto largeFont = io.Fonts->Fonts[1];

		io.ConfigWindowsResizeFromEdges = io.BackendFlags & ImGuiBackendFlags_HasMouseCursors;

		// We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
		// because it would be confusing to have two docking targets within each others.
		ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDocking;

		ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(viewport->Pos);
		ImGui::SetNextWindowSize(viewport->Size);
		ImGui::SetNextWindowViewport(viewport->ID);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
		window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

		auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow()->GetNativeWindow());
		bool isMaximized = (bool)glfwGetWindowAttrib(window, GLFW_MAXIMIZED);

#ifdef HZ_PLATFORM_WINDOWS
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, isMaximized ? ImVec2(6.0f, 6.0f) : ImVec2(1.0f, 1.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 3.0f);
#else
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
#endif

		ImGui::PushStyleColor(ImGuiCol_MenuBarBg, ImVec4{ 0.0f, 0.0f, 0.0f, 0.0f });
		ImGui::Begin("DockSpace Demo", nullptr, window_flags);
		ImGui::PopStyleColor(); // MenuBarBg
		ImGui::PopStyleVar(2);

		ImGui::PopStyleVar(2);

		{
			ImGuiEx::ScopedColour windowBorder(ImGuiCol_Border, IM_COL32(50, 50, 50, 255));
			// Draw window border if the window is not maximized
			if (!isMaximized)
				ImGuiEx::RenderWindowOuterBorders(ImGui::GetCurrentWindow());
		}
		UI_HandleManualWindowResize();

		const float titlebarHeight = UI_DrawTitlebar();
		ImGui::SetCursorPosY(titlebarHeight + ImGui::GetCurrentWindow()->WindowPadding.y);

		// Dockspace
		float minWinSizeX = style.WindowMinSize.x;
		style.WindowMinSize.x = 370.0f;
		ImGui::DockSpace(ImGui::GetID("MyDockspace"));
		style.WindowMinSize.x = minWinSizeX;


#ifndef WL_HEADLESS
		{
			Server* server = ScriptEngine::GetActiveServer();
			if (server)
			{
				const auto& connectedClients = server->GetConnectedClients();

				ImGui::Begin("Client Info");
				ImGui::Text("Connected clients: %d", connectedClients.size());

				static bool selected = false;
				for (const auto& [id, info] : connectedClients)
				{
					auto idString = std::to_string(id);
					ImGui::Selectable(idString.c_str(), &selected);
					if (ImGui::IsItemHovered())
					{
						// Get some more info about client from server
						const auto& clientInfo = server->GetConnectedClients().at(id);

						ImGui::BeginTooltip();
						ImGui::SetTooltip(clientInfo.ConnectionDesc.c_str());
						ImGui::EndTooltip();
					}
				}
			}
			ImGui::End();
		}

		m_Console.OnUIRender();

		// ImGui::ShowDemoWindow();
#endif

		ImGui::End();
	}

	float ServerLayer::UI_DrawTitlebar()
	{
		const float titlebarHeight = 57.0f;
		const ImVec2 windowPadding = ImGui::GetCurrentWindow()->WindowPadding;

		ImGui::SetCursorPos(ImVec2(windowPadding.x, windowPadding.y));
		const ImVec2 titlebarMin = ImGui::GetCursorScreenPos();
		const ImVec2 titlebarMax = { ImGui::GetCursorScreenPos().x + ImGui::GetWindowWidth() - windowPadding.y * 2.0f,
									 ImGui::GetCursorScreenPos().y + titlebarHeight };
		auto* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(titlebarMin, titlebarMax, Colors::Theme::titlebar);

		const float c_AnimationTime = 0.15f;
		static float s_CurrentAnimationTimer = c_AnimationTime;

		if (m_AnimateTitleBarColor)
		{
			float animationPercentage = 1.0f - (s_CurrentAnimationTimer / c_AnimationTime);

			s_CurrentAnimationTimer -= Application::Get().GetTimestep();

			auto activeColor = ImColor(m_TitleBarTargetColor).Value;
			auto prevColor = ImColor(m_TitleBarPreviousColor).Value;

			float r = std::lerp(prevColor.x, activeColor.x, animationPercentage);
			float g = std::lerp(prevColor.y, activeColor.y, animationPercentage);
			float b = std::lerp(prevColor.z, activeColor.z, animationPercentage);

			m_TitleBarActiveColor = IM_COL32(r * 255.0f, g * 255.0f, b * 255.0f, 255.0f);

			if (s_CurrentAnimationTimer <= 0.0f)
			{
				s_CurrentAnimationTimer = c_AnimationTime;
				m_TitleBarActiveColor = m_TitleBarTargetColor;
				m_AnimateTitleBarColor = false;
			}
		}

		drawList->AddRectFilledMultiColor(titlebarMin, ImVec2(titlebarMin.x + 380.0f, titlebarMax.y), m_TitleBarActiveColor, Colors::Theme::titlebar, Colors::Theme::titlebar, m_TitleBarActiveColor);

		// Logo
		{
			const int logoWidth = EditorResources::HazelLogoTexture->GetWidth();
			const int logoHeight = EditorResources::HazelLogoTexture->GetHeight();
			const ImVec2 logoOffset(14.0f + windowPadding.x, 6.0f + windowPadding.y);
			const ImVec2 logoRectStart = { ImGui::GetItemRectMin().x + logoOffset.x, ImGui::GetItemRectMin().y + logoOffset.y };
			const ImVec2 logoRectMax = { logoRectStart.x + logoWidth, logoRectStart.y + logoHeight };
			drawList->AddImage(ImGuiEx::GetTextureID(EditorResources::HazelLogoTexture), logoRectStart, logoRectMax);
		}

		ImGui::BeginHorizontal("Titlebar", { ImGui::GetWindowWidth() - windowPadding.y * 2.0f, ImGui::GetFrameHeightWithSpacing() });

		static float moveOffsetX;
		static float moveOffsetY;
		const float w = ImGui::GetContentRegionAvail().x;
		const float buttonsAreaWidth = 94;

		// Title bar drag area

		// On Windows we hook into the GLFW win32 window internals
#ifdef HZ_PLATFORM_WINDOWS

		ImGui::InvisibleButton("##titleBarDragZone", ImVec2(w - buttonsAreaWidth, titlebarHeight));
		m_TitleBarHovered = ImGui::IsItemHovered() && (Input::GetCursorMode() != CursorMode::Locked);

#else
		auto* rootWindow = ImGui::GetCurrentWindow()->RootWindow;
		const float windowWidth = (int)rootWindow->RootWindow->Size.x;

		if (ImGui::InvisibleButton("##titleBarDragZone", ImVec2(w - buttonsAreaWidth, titlebarHeight), ImGuiButtonFlags_PressedOnClick))
		{
			ImVec2 point = ImGui::GetMousePos();
			ImRect rect = rootWindow->Rect();
			// Calculate the difference between the cursor pos and window pos
			moveOffsetX = point.x - rect.Min.x;
			moveOffsetY = point.y - rect.Min.y;

		}

		if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && ImGui::IsItemHovered())
		{
			auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow()->GetNativeWindow());
			bool maximized = (bool)glfwGetWindowAttrib(window, GLFW_MAXIMIZED);
			if (maximized)
				glfwRestoreWindow(window);
			else
				Application::Get().GetWindow()->Maximize();
		}
		else if (ImGui::IsItemActive())
		{
			// TODO: move this stuff to a better place, like Window class
			if (ImGui::IsMouseDragging(ImGuiMouseButton_Left))
			{
				auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow()->GetNativeWindow());
				int maximized = glfwGetWindowAttrib(window, GLFW_MAXIMIZED);
				if (maximized)
				{
					glfwRestoreWindow(window);

					int newWidth, newHeight;
					glfwGetWindowSize(window, &newWidth, &newHeight);

					// Offset position proportionally to mouse position on titlebar
					// This ensures we dragging window relatively to cursor position on titlebar
					// correctly when window size changes
					if (windowWidth - (float)newWidth > 0.0f)
						moveOffsetX *= (float)newWidth / windowWidth;
				}

				ImVec2 point = ImGui::GetMousePos();
				glfwSetWindowPos(window, point.x - moveOffsetX, point.y - moveOffsetY);

			}
		}
#endif

		// Draw Menubar
		ImGui::SuspendLayout();
		{
			ImGui::SetItemAllowOverlap();
			const float logoOffset = 16.0f * 2.0f + 41.0f + windowPadding.x;
			ImGui::SetCursorPos(ImVec2(logoOffset, 4.0f));
			UI_DrawMenubar();

			if (ImGui::IsItemHovered())
				m_TitleBarHovered = false;
		}

		const float menuBarRight = ImGui::GetItemRectMax().x - ImGui::GetCurrentWindow()->Pos.x;

		// Project name
		{
			ImGuiEx::ScopedColour textColour(ImGuiCol_Text, Colors::Theme::textDarker);
			ImGuiEx::ScopedColour border(ImGuiCol_Border, IM_COL32(40, 40, 40, 255));

			// TODO(Yan): const std::string title = Project::GetActive()->GetConfig().Name;
			const std::string title = m_ProjectPath.filename().string();
			const ImVec2 textSize = ImGui::CalcTextSize(title.c_str());
			const float rightOffset = ImGui::GetWindowWidth() / 5.0f;
			ImGui::SameLine();
			ImGui::SetCursorPosX(ImGui::GetWindowWidth() - rightOffset - textSize.x);
			ImGuiEx::ShiftCursorY(1.0f + windowPadding.y);

			{
				ImGuiEx::ScopedFont boldFont(ImGui::GetIO().Fonts->Fonts[0]);
				ImGui::Text(title.c_str());
			}
			// ImGuiEx::SetTooltip("Current project (" + Project::GetActive()->GetConfig().ProjectFileName + ")");

			ImGuiEx::DrawBorder(ImGuiEx::RectExpanded(ImGuiEx::GetItemRect(), 24.0f, 68.0f), 1.0f, 3.0f, 0.0f, -60.0f);
		}

		{
			// Centered Window title
			ImVec2 currentCursorPos = ImGui::GetCursorPos();
			const char* title = Application::Get().GetSpecification().Name.c_str();
			ImVec2 textSize = ImGui::CalcTextSize(title);
			ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() * 0.5f - textSize.x * 0.5f, 2.0f + windowPadding.y + 6.0f));
			ImGuiEx::ScopedFont titleBoldFont(ImGuiEx::Fonts::Get("BoldTitle"));
			ImGui::Text("%s", title); // Draw title
			ImGui::SetCursorPos(currentCursorPos);
		}

		// Current Scene name
		{
			ImGuiEx::ScopedColour textColour(ImGuiCol_Text, Colors::Theme::text);
			//const std::string sceneName = m_CurrentScene->GetName();
			const std::string sceneName = Utils::RemoveExtension(std::filesystem::path(m_SceneFilePath).filename().string());

			ImGui::SetCursorPosX(menuBarRight);
			ImGuiEx::ShiftCursorX(50.0f);

			{
				ImGuiEx::ScopedFont boldFont(ImGui::GetIO().Fonts->Fonts[0]);
				ImGui::Text(sceneName.c_str());
			}
			ImGuiEx::SetTooltip("Current scene (" + m_SceneFilePath + ")");

			const float underlineThickness = 2.0f;
			const float underlineExpandWidth = 4.0f;
			ImRect itemRect = ImGuiEx::RectExpanded(ImGuiEx::GetItemRect(), underlineExpandWidth, 0.0f);

			// Horizontal line
			//itemRect.Min.y = itemRect.Max.y - underlineThickness;
			//itemRect = ImGuiEx::RectOffset(itemRect, 0.0f, underlineThickness * 2.0f);

			// Vertical line
			itemRect.Max.x = itemRect.Min.x + underlineThickness;
			itemRect = ImGuiEx::RectOffset(itemRect, -underlineThickness * 2.0f, 0.0f);

			drawList->AddRectFilled(itemRect.Min, itemRect.Max, Colors::Theme::muted, 2.0f);
		}
		ImGui::ResumeLayout();

		// Window buttons
		const ImU32 buttonColN = ImGuiEx::ColourWithMultipliedValue(Colors::Theme::text, 0.9f);
		const ImU32 buttonColH = ImGuiEx::ColourWithMultipliedValue(Colors::Theme::text, 1.2f);
		const ImU32 buttonColP = Colors::Theme::textDarker;
		const float buttonWidth = 14.0f;
		const float buttonHeight = 14.0f;

		// Minimize Button

		ImGui::Spring();
		ImGuiEx::ShiftCursorY(8.0f);
		{
			const int iconWidth = EditorResources::MinimizeIcon->GetWidth();
			const int iconHeight = EditorResources::MinimizeIcon->GetHeight();
			const float padY = (buttonHeight - (float)iconHeight) / 2.0f;
			if (ImGui::InvisibleButton("Minimize", ImVec2(buttonWidth, buttonHeight)))
			{
				// TODO: move this stuff to a better place, like Window class
				if (auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow()->GetNativeWindow()))
				{
					Application::Get().QueueEvent([window]() { glfwIconifyWindow(window); });
				}
			}

			ImGuiEx::DrawButtonImage(EditorResources::MinimizeIcon, buttonColN, buttonColH, buttonColP, ImGuiEx::RectExpanded(ImGuiEx::GetItemRect(), 0.0f, -padY));
		}


		// Maximize Button

		ImGui::Spring(-1.0f, 17.0f);
		ImGuiEx::ShiftCursorY(8.0f);
		{
			const int iconWidth = EditorResources::MaximizeIcon->GetWidth();
			const int iconHeight = EditorResources::MaximizeIcon->GetHeight();

			auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow()->GetNativeWindow());
			bool isMaximized = (bool)glfwGetWindowAttrib(window, GLFW_MAXIMIZED);

			if (ImGui::InvisibleButton("Maximize", ImVec2(buttonWidth, buttonHeight)))
			{
				// TODO: move this stuff to a better place, like Window class
				if (isMaximized)
				{
					Application::Get().QueueEvent([window]() { glfwRestoreWindow(window); });
				}
				else
				{
					Application::Get().QueueEvent([]() { Application::Get().GetWindow()->Maximize(); });
				}
			}

			ImGuiEx::DrawButtonImage(isMaximized ? EditorResources::RestoreIcon : EditorResources::MaximizeIcon, buttonColN, buttonColH, buttonColP);
		}


		// Close Button

		ImGui::Spring(-1.0f, 15.0f);
		ImGuiEx::ShiftCursorY(8.0f);
		{
			const int iconWidth = EditorResources::CloseIcon->GetWidth();
			const int iconHeight = EditorResources::CloseIcon->GetHeight();
			if (ImGui::InvisibleButton("Close", ImVec2(buttonWidth, buttonHeight)))
			{
				Application::Get().DispatchEvent<WindowCloseEvent>();
			}

			ImGuiEx::DrawButtonImage(EditorResources::CloseIcon, Colors::Theme::text, ImGuiEx::ColourWithMultipliedValue(Colors::Theme::text, 1.4f), buttonColP);
		}

		ImGui::Spring(-1.0f, 18.0f);
		ImGui::EndHorizontal();

		return titlebarHeight;
	}

	bool ServerLayer::UI_TitleBarHitTest(int /*x*/, int /*y*/) const
	{
		return m_TitleBarHovered;
	}

	
	void ServerLayer::UI_DrawMenubar()
	{
		const ImRect menuBarRect = { ImGui::GetCursorPos(), { ImGui::GetContentRegionAvail().x + ImGui::GetCursorScreenPos().x, ImGui::GetFrameHeightWithSpacing() } };

		ImGui::BeginGroup();

		if (ImGuiEx::BeginMenuBar(menuBarRect))
		{
			bool menuOpen = ImGui::IsPopupOpen("##menubar", ImGuiPopupFlags_AnyPopupId);

			if (menuOpen)
			{
				const ImU32 colActive = ImGuiEx::ColourWithSaturation(Colors::Theme::accent, 0.5f);
				ImGui::PushStyleColor(ImGuiCol_Header, colActive);
				ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colActive);
			}

			auto popItemHighlight = [&menuOpen]
			{
				if (menuOpen)
				{
					ImGui::PopStyleColor(3);
					menuOpen = false;
				}
			};

			auto pushDarkTextIfActive = [](const char* menuName)
			{
				if (ImGui::IsPopupOpen(menuName))
				{
					ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);
					return true;
				}
				return false;
			};

			const ImU32 colHovered = IM_COL32(0, 0, 0, 80);

			{
				bool colourPushed = pushDarkTextIfActive("File");

				if (ImGui::BeginMenu("File"))
				{
					popItemHighlight();
					colourPushed = false;

					ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colHovered);

					ImGui::Separator();
					if (ImGui::MenuItem("Exit", "Alt + F4"))
						Application::Get().Close();

					ImGui::PopStyleColor();
					ImGui::EndMenu();
				}

				if (colourPushed)
					ImGui::PopStyleColor();
			}

			{
				bool colourPushed = pushDarkTextIfActive("Tools");

				if (ImGui::BeginMenu("Tools"))
				{
					popItemHighlight();
					colourPushed = false;

					ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colHovered);

					ImGui::PopStyleColor();
					ImGui::EndMenu();
				}

				if (colourPushed)
					ImGui::PopStyleColor();
			}

			{
				bool colourPushed = pushDarkTextIfActive("Help");

				if (ImGui::BeginMenu("Help"))
				{
					popItemHighlight();
					colourPushed = false;

					ImGui::PushStyleColor(ImGuiCol_HeaderHovered, colHovered);

					if (ImGui::MenuItem("About"))
						UI_ShowAboutPopup();

					ImGui::PopStyleColor();
					ImGui::EndMenu();
				}

				if (colourPushed)
					ImGui::PopStyleColor();
			}

			if (menuOpen)
				ImGui::PopStyleColor(2);
		}
		ImGuiEx::EndMenuBar();

		ImGui::EndGroup();
	}


	void ServerLayer::UI_HandleManualWindowResize()
	{
		auto* window = static_cast<GLFWwindow*>(Application::Get().GetWindow()->GetNativeWindow());
		const bool maximized = (bool)glfwGetWindowAttrib(window, GLFW_MAXIMIZED);

		ImVec2 newSize, newPosition;
		if (!maximized && ImGuiEx::UpdateWindowManualResize(ImGui::GetCurrentWindow(), newSize, newPosition))
		{
			// On Windows we hook into the GLFW win32 window internals
#ifndef HZ_PLATFORM_WINDOWS

			glfwSetWindowPos(window, newPosition.x, newPosition.y);
			glfwSetWindowSize(window, newSize.x, newSize.y);
#endif
		}
	}

	void ServerLayer::UI_ShowAboutPopup()
	{
		ImGuiEx::ShowMessageBox("About Hazel", []()
		{
			ImGuiEx::Fonts::PushFont("Large");
			ImGui::Text("Hazel Engine " HZ_VERSION);
			ImGuiEx::Fonts::PopFont();

			ImGui::Separator();
			ImGui::TextWrapped("Hazel is an interactive 3D development platform made by Studio Cherno and community volunteers.");
			ImGui::Separator();

			ImGuiEx::Fonts::PushFont("Bold");
			ImGui::Text("Hazel Core Team");
			ImGuiEx::Fonts::PopFont();
			ImGui::Text("Yan Chernikov");
			ImGui::Text("Jim Waite");
			ImGui::Text("Jaroslav Pevno");
			ImGui::Text("Emily Banerjee");
			ImGui::Separator();
			ImGui::Text("Peter Nilsson");
			ImGui::Text("Tim Kireenko");
			ImGui::Separator();

			ImGui::TextUnformatted("For more info, visit: https://hazelengine.com/");

			ImGui::Separator();

			ImGuiEx::Fonts::PushFont("Bold");
			ImGui::TextUnformatted("Third-Party Info");
			ImGuiEx::Fonts::PopFont();

			ImGui::Text("ImGui Version: %s (%d)", IMGUI_VERSION, IMGUI_VERSION_NUM);
			ImGui::TextColored(ImVec4{ 0.7f, 0.7f, 0.7f, 1.0f }, "This software contains source code provided by NVIDIA Corporation.");

			ImGui::Separator();
			//const auto coreAssemblyInfo = ScriptEngine::GetCoreAssemblyInfo();
			//ImGui::Text("Script Library Version: %d.%d.%d.%d", coreAssemblyInfo->Metadata.MajorVersion, coreAssemblyInfo->Metadata.MinorVersion, coreAssemblyInfo->Metadata.BuildVersion, coreAssemblyInfo->Metadata.RevisionVersion);

			if (ImGui::Button("OK"))
				ImGui::CloseCurrentPopup();
		});
	}
#endif

	void ServerLayer::OnClientConnected(const ClientInfo& clientInfo)
	{
		m_Console.AddMessage("Client connected! Desc: " + clientInfo.ConnectionDesc);
	}

	void ServerLayer::OnClientDisconnected(const ClientInfo& clientInfo)
	{
#if 0
		if (m_ConnectedClients.contains(clientInfo.ID))
		{
			m_ConnectedClients.erase(clientInfo.ID);
		}
		else
		{
			std::cout << "[ERROR] OnClientDisconnected - Could not find client with ID=" << clientInfo.ID << std::endl;
			std::cout << "  ConnectionDesc=" << clientInfo.ConnectionDesc << std::endl;
		}
#endif

		m_Console.AddMessage("Client disconnected! Desc: " + clientInfo.ConnectionDesc);
	}

	void ServerLayer::OnDataReceived(const ClientInfo& clientInfo, const Buffer buffer)
	{
		MemoryStreamReader stream(buffer);

		m_Console.AddMessage(std::string(buffer.As<char>(), buffer.Size));
	}

	void ServerLayer::OnMessageReceived(const ClientInfo& clientInfo, std::string_view message)
	{

	}

	void ServerLayer::OnClientConnectionRequest(const ClientInfo& clientInfo, uint32_t userColor, std::string_view username)
	{

	}

	void ServerLayer::OnClientUpdate(const ClientInfo& clientInfo, uint32_t userColor, std::string_view username)
	{

	}

	void ServerLayer::Quit()
	{
		//SendServerShutdownToAllClients();
	}

	void ServerLayer::OnCommand(std::string_view command)
	{
		if (command.size() < 2 || command[0] != '/')
			return;

		std::string_view commandStr(&command[1], command.size() - 1);

		auto tokens = Utils::SplitString(commandStr, ' ');
		if (tokens[0] == "kick")
		{
			if (tokens.size() == 2 || tokens.size() == 3)
			{
				std::string_view reason = tokens.size() == 3 ? tokens[2] : "";
				if (false)//if (KickUser(tokens[1], reason))
				{
					m_Console.AddItalicMessage("User {} has been kicked.", tokens[1]);
					if (!reason.empty())
						m_Console.AddItalicMessage("  Reason: {}", reason);
				}
				else
				{
					m_Console.AddItalicMessage("Could not kick user {}; user not found.", tokens[1]);
				}
			}
			else
			{
				m_Console.AddItalicMessage("Kick command requires single argument, eg. /kick <username>");
			}
		}
	}

	void ServerLayer::OnConsoleMessageSend(std::string_view message)
	{
		if (message.empty())
			return;

		m_Console.AddTaggedMessage("[SERVER]", message);

		Server* server = ScriptEngine::GetActiveServer();
		if (server)
			server->OnConsoleMessage(message);
	}

}
