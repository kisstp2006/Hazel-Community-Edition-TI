#pragma once

#include "Panels/ApplicationSettingsPanel.h"
#include "Panels/ContentBrowserPanel.h"
#include "Panels/ProjectSettingsWindow.h"

#include "Viewport/Viewport.h"

#include "Hazel/Editor/ECSDebugPanel.h"
#include "Hazel/Editor/EditorCamera.h"
#include "Hazel/Editor/EditorConsolePanel.h"
#include "Hazel/Editor/PanelManager.h"
#include "Hazel/Editor/SceneHierarchyPanel.h"
#include "Hazel/ImGui/ImGuiLayer.h"
#include "Hazel/Project/UserPreferences.h"
#include "Hazel/Renderer/UI/Font.h"
#include "Hazel/Serialization/AssetPack.h"

#include <filewatch/FileWatch.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>

#include <string>
#include <future>


namespace Hazel {

	class EditorLayer : public Layer
	{
	public:
		EditorLayer(const Ref<UserPreferences>& userPreferences);
		virtual ~EditorLayer() override;

		virtual void OnAttach() override;
		virtual void OnDetach() override;
		virtual void OnUpdate(Timestep ts) override;

		virtual void OnImGuiRender() override;
		virtual void OnEvent(Event& e) override;

		bool OnKeyPressedEvent(KeyPressedEvent& e);
		bool OnMouseButtonPressed(MouseButtonPressedEvent& e);

		void OpenProject();
		void OpenProject(const std::filesystem::path& filepath);

		void CreateProject(std::filesystem::path projectPath);
		void EmptyProject();
		void UpdateCurrentProject();
		void SaveProject();
		void CloseProject(bool unloadProject = true);
		void NewScene(const std::string& name = "UntitledScene");
		bool OpenScene();
		bool OpenScene(const std::filesystem::path& filepath, const bool checkAutoSave = true);
		void SaveScene();
		void SaveSceneAuto();
		void SaveSceneAs();

		void OnCreateMeshFromMeshSource(Entity entity, Ref<MeshSource> meshSource);
		void SceneHierarchyInvalidMetadataCallback(Entity entity, AssetHandle handle);
		void SceneHierarchySetEditorCameraTransform(Entity entity);
	private:
		friend class Viewport;

		std::vector<std::function<void()>> m_PostSceneUpdateQueue;

		void OnEntityDeleted(Entity e);

		void OnScenePlay();
		void OnSceneStop();
		void OnSceneStartSimulation();
		void OnSceneStopSimulation();
		void OnSceneTransition(AssetHandle scene);

		void UpdateWindowTitle(const std::string& sceneName);

		void UI_DrawMenubar();
		// Returns titlebar height
		float UI_DrawTitlebar();
		void UI_HandleManualWindowResize();
		bool UI_TitleBarHitTest(int x, int y) const;

		// Popups
		void UI_ShowNewProjectPopup();
		void UI_ShowLoadAutoSavePopup();
		void UI_ShowCreateAssetsFromMeshSourcePopup();
		void UI_ShowInvalidAssetMetadataPopup();
		void UI_ShowNoMeshPopup();
		void UI_ShowNoSkeletonPopup();
		void UI_ShowNoAnimationPopup();
		void UI_ShowNewScenePopup();
		void UI_ShowWelcomePopup();
		void UI_ShowAboutPopup();

		void UI_BuildAssetPackDialog();

		// Viewports
		Ref<Viewport> GetMainViewport();
		void SetMainViewport(const std::string& viewportName);

		// Statistics Panel Rendering
		void UI_StatisticsPanel();

		void UI_ToggleFullscreenViewport();
		bool UI_IsFullscreenViewport();
		void UI_SavePanelOpenStatus();
		void UI_LoadPanelOpenStatus();
		void UI_HideAllPanels();

		float GetSnapValue();

		void DeleteEntity(Entity entity);

		void QueueSceneTransition(AssetHandle scene);

		void BuildProjectData();
		void BuildShaderPack();
		void BuildSoundBank();
		void BuildAssetPack(EntityDomain domain = EntityDomain::Both);
		void BuildAll();
		void RegenerateProjectScriptSolution(const std::filesystem::path& projectPath);
		void ReloadCSharp();
		void FocusLogPanel();
	private:
		Ref<UserPreferences> m_UserPreferences;

		Scope<PanelManager> m_PanelManager;
		Ref<EditorConsolePanel> m_ConsolePanel;
		bool m_ShowStatisticsPanel = false;

		std::vector<Ref<Viewport>> m_EditorViewports;

		Ref<Scene> m_RuntimeScene, m_EditorScene, m_SimulationScene, m_CurrentScene;
		std::string m_SceneFilePath;

		float m_AssetUpdatePerf = 0.0f;

		bool m_TitleBarHovered = false;
		uint32_t m_TitleBarTargetColor;
		uint32_t m_TitleBarActiveColor;
		uint32_t m_TitleBarPreviousColor;
		bool m_AnimateTitleBarColor = true;

		int m_GizmoType = -1; // -1 = no gizmo
		bool m_GizmoWorldOrientation = true;

		// ImGui Tools
		bool m_ShowMetricsTool = false;
		bool m_ShowStackTool = false;
		bool m_ShowStyleEditor = false;

		bool m_EditorCameraInRuntime = false;

		std::atomic_bool m_ShouldReloadCSharp = false;

		struct LoadAutoSavePopupData
		{
			std::string FilePath;
			std::string FilePathAuto;
		} m_LoadAutoSavePopupData;

		struct CreateNewMeshPopupData
		{
			Ref<MeshSource> MeshToCreate;
			std::string CreateStaticMeshFilenameBuffer;
			std::string CreateDynamicMeshFilenameBuffer;
			std::vector<std::string> CreateAnimationFilenameBuffer;
			std::string CreateGraphFilenameBuffer;
			Entity TargetEntity;

			CreateNewMeshPopupData()
			{
				CreateStaticMeshFilenameBuffer = "";
				CreateDynamicMeshFilenameBuffer = "";
				CreateGraphFilenameBuffer = "";
				MeshToCreate = nullptr;
				TargetEntity = {};
			}

		} m_CreateNewMeshPopupData;

		struct InvalidAssetMetadataPopupData
		{
			AssetMetadata Metadata;
		} m_InvalidAssetMetadataPopupData;

		enum class SceneState
		{
			Edit = 0, Play = 1, Pause = 2, Simulate = 3
		};
		SceneState m_SceneState = SceneState::Edit;

		float m_TimeSinceLastSave = 0.0f; // time (in seconds) since scene was last saved.  Counts up only when scene is in Edit mode. If exceeds 300s then scene is automatically saved

		float m_RequiredProjectVersion = 0.0f;
		bool m_ProjectUpdateNeeded = false;
		bool m_ShowProjectUpdatedPopup = false;

		std::thread m_AssetPackThread;
	
		std::future<AssetPacks> m_AssetPackFuture;
		std::atomic<float> m_AssetPackBuildProgress = 0.0f;
		std::string m_AssetPackBuildMessage;
		bool m_BuildAllInProgress = false;
		bool m_AssetPackBuiltOK = false;

#ifdef HZ_PLATFORM_WINDOWS
		using WatcherString = std::wstring;
#else
		using WatcherString = std::string;
#endif
		std::unique_ptr<filewatch::FileWatch<WatcherString>> m_ScriptFileWatcher = nullptr;

		std::map<uint32_t, bool> m_PanelOpenStatus;
	};

}
