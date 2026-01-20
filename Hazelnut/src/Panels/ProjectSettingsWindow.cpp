#include "ProjectSettingsWindow.h"

#include "Hazel/ImGui/ImGuiEx.h"

#include "Hazel/Project/ProjectSerializer.h"
#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Physics/PhysicsSystem.h"
#include "Hazel/Physics/PhysicsLayer.h"
#include "Hazel/Core/Input.h"
#include "Hazel/Renderer/Renderer.h"

#include "Hazel/Audio/AudioEngine.h"
#include "Hazel/Audio/DSP/Reverb/Reverb.h"

namespace Hazel {

	ImFont* g_BoldFont = nullptr;

	static bool s_SerializeProject = false;

	ProjectSettingsWindow::ProjectSettingsWindow()
	{
		memset(m_NewLayerNameBuffer, 0, 255);
	}

	ProjectSettingsWindow::~ProjectSettingsWindow()
	{
	}

	void ProjectSettingsWindow::OnImGuiRender(bool& isOpen)
	{
		if (m_Project == nullptr)
		{
			isOpen = false;
			return;
		}

		if (ImGui::Begin("Project Settings", &isOpen))
		{
			RenderGeneralSettings();
			RenderRendererSettings();
			RenderAudioSettings();
			RenderScriptingSettings();
			RenderPhysicsSettings();
			RenderLogSettings();

			// TODO(Peter): We should definitely have these kinds of Physics 2D settings in the project settings
			//				But the 2D physics really needs a major overhaul at some point if we actually want to support it
			//if (m_SceneState == SceneState::Edit)
			//{
			//	float physics2DGravity = m_EditorScene->GetPhysics2DGravity();
			//	float physics2DGravityDelta = physics2DGravity / 1000;
			//	if (UI::Property("Gravity", physics2DGravity, physics2DGravityDelta, -10000.0f, 10000.0f))
			//	{
			//		m_EditorScene->SetPhysics2DGravity(physics2DGravity);
			//	}
			//}
			//else if (m_SceneState == SceneState::Play)
			//{
			//	float physics2DGravity = m_RuntimeScene->GetPhysics2DGravity();
			//	float physics2DGravityDelta = physics2DGravity / 1000;
			//	if (UI::Property("Gravity", physics2DGravity, physics2DGravityDelta, -10000.0f, 10000.0f))
			//	{
			//		m_RuntimeScene->SetPhysics2DGravity(physics2DGravity);
			//	}
			//}

			if (!isOpen)
				OnClose();
		}

		ImGui::End();

		if (s_SerializeProject)
		{
			ProjectSerializer serializer(m_Project);
			serializer.Serialize(m_Project->m_Config.ProjectDirectory + "/" + m_Project->m_Config.ProjectFileName);
			s_SerializeProject = false;
		}
	}

	void ProjectSettingsWindow::OnProjectChanged(const Ref<Project>& project)
	{
		m_Project = project;
		m_DefaultScene = Project::GetEditorAssetManager()->GetAssetHandleFromFilePath(project->GetConfig().StartScene);
	}

	void ProjectSettingsWindow::OnClose()
	{
		// Serialize on close

		ProjectSerializer serializer(m_Project);
		serializer.Serialize(m_Project->m_Config.ProjectDirectory + "/" + m_Project->m_Config.ProjectFileName);
		s_SerializeProject = false;
	}

	void ProjectSettingsWindow::RenderGeneralSettings()
	{
		ImGui::PushID("GeneralSettings");
		if (ImGuiEx::PropertyGridHeader("General"))
		{
			ImGuiEx::BeginPropertyGrid();

			{
				ImGuiEx::ScopedDisable disable;
				ImGuiEx::Property("Name", m_Project->m_Config.Name);
				ImGuiEx::Property("Asset Directory", m_Project->m_Config.AssetDirectory);
				ImGuiEx::Property("Asset Registry Path", m_Project->m_Config.AssetRegistryPath);
				ImGuiEx::Property("Audio Commands Registry Path", m_Project->m_Config.AudioCommandsRegistryPath);
				ImGuiEx::Property("Mesh Path", m_Project->m_Config.MeshPath);
				ImGuiEx::Property("Mesh Source Path", m_Project->m_Config.MeshSourcePath);
				ImGuiEx::Property("Animation Path", m_Project->m_Config.AnimationPath);
				ImGuiEx::Property("Project Directory", m_Project->m_Config.ProjectDirectory);
			}
			
			if (ImGuiEx::Property("Auto-save active scene", m_Project->m_Config.EnableAutoSave))
				s_SerializeProject = true;

			if (ImGuiEx::PropertySlider("Auto save interval (seconds)", m_Project->m_Config.AutoSaveIntervalSeconds, 60, 7200)) // 1 minute to 2 hours allowed range for auto-save.  Somewhat arbitrary...
				s_SerializeProject = true;

			if (ImGuiEx::PropertyAssetReference<Scene>("Startup Scene", m_DefaultScene))
			{
				const auto& metadata = Project::GetEditorAssetManager()->GetMetadata(m_DefaultScene);
				if (metadata.IsValid())
				{
					m_Project->m_Config.StartScene = metadata.FilePath.string();
					s_SerializeProject = true;
				}
			}

			ImGuiEx::EndPropertyGrid();
			ImGui::TreePop();
		}
		else
			ImGuiEx::ShiftCursorY(-(ImGui::GetStyle().ItemSpacing.y + 1.0f));

		ImGui::PopID();
	}

	void ProjectSettingsWindow::RenderRendererSettings()
	{
		ImGui::PushID("RendererSettings");
		if (ImGuiEx::PropertyGridHeader("Renderer", false))
		{
			ImGuiEx::BeginPropertyGrid();

			auto& rendererConfig = Renderer::GetConfig();

			ImGuiEx::Property("Compute HDR Environment Maps", rendererConfig.ComputeEnvironmentMaps);

			static const char* mapSizes[] = { "128", "256", "512", "1024", "2048", "4096" };
			int32_t currentEnvMapSize = (int32_t)glm::log2((float)rendererConfig.EnvironmentMapResolution) - 7;
			if (ImGuiEx::PropertyDropdown("Environment Map Size", mapSizes, 6, &currentEnvMapSize))
			{
				rendererConfig.EnvironmentMapResolution = (uint32_t)glm::pow(2, currentEnvMapSize + 7);
			}

			int32_t currentIrradianceMapSamples = (int32_t)glm::log2((float)rendererConfig.IrradianceMapComputeSamples) - 7;
			if (ImGuiEx::PropertyDropdown("Irradiance Map Compute Samples", mapSizes, 6, &currentIrradianceMapSamples))
			{
				rendererConfig.IrradianceMapComputeSamples = (uint32_t)glm::pow(2, currentIrradianceMapSamples + 7);
			}

			ImGuiEx::EndPropertyGrid();
			ImGui::TreePop();
		}
		else
			ImGuiEx::ShiftCursorY(-(ImGui::GetStyle().ItemSpacing.y + 1.0f));

		ImGui::PopID();
	}

	void ProjectSettingsWindow::RenderAudioSettings()
	{
		ImGui::PushID("AudioSettings");

		if (ImGuiEx::PropertyGridHeader("Audio", false))
		{
			MiniAudioEngine::UserConfig userConfig;
			bool userConfigModified = false;
			{
				userConfig = MiniAudioEngine::Get().GetUserConfiguration();
			}

			// General Audio Settings
			ImGuiEx::BeginPropertyGrid();
			{
				if (ImGuiEx::Property("Stream files longer than (seconds)", userConfig.FileStreamingDurationThreshold, 0.1f))
				{
					userConfig.FileStreamingDurationThreshold = glm::max(2.0, userConfig.FileStreamingDurationThreshold);
					userConfigModified = true;
					MiniAudioEngine::Get().SetUserConfiguration(userConfig);
				}
			}
			ImGuiEx::EndPropertyGrid();

#if HZ_HAS_SPATIAL_AUDIO
			if (ImGuiEx::PropertyGridHeader("Acoustic Materials", false))
			{
				ImGui::TextColored(ImVec4(1.0f, 0.9f, 0.1f, 1.0f), "TODO");

				ImGui::SameLine();
				if (ImGui::Button("ADD"))
				{
					// TODO: add material
				}

				int materialToDelete = -1;

				if (ImGui::BeginChildFrame(ImGui::GetID("AcousticMaterialsList"), ImVec2(ImGui::GetContentRegionAvail().x, 250.0f)))
				{
					for (uint32_t i = 0; i < userConfig.AcousticMaterials.size(); ++i)
					{
						auto& acMat = userConfig.AcousticMaterials[i];

						// TODO: if we allow renaming, everything in the whole project that had this material selected is going to have invalid name
						/*std::string name = acMat.Name;
						if (UI::Property("Name", name))
						{

						}*/

						ImGui::TextUnformatted(acMat.Name);
						ImGui::NextColumn();

						auto materialEntry = [&materialToDelete, &userConfigModified, i](const char* id, float& value)
						{
							if (ImGuiEx::InputFloat(id, &value, 0.0f, 0.0f, "%.2f"))
							{
								userConfigModified = true;
							}

							ImGui::SameLine();
							if (ImGui::Button("DEL")) // TODO: bin icon
								materialToDelete = i;
						};

						materialEntry("#Coef_125", acMat.Absorption.Coef125);
						materialEntry("#Coef_250", acMat.Absorption.Coef250);
						materialEntry("#Coef_500", acMat.Absorption.Coef500);
						materialEntry("#Coef_1k", acMat.Absorption.Coef1k);
						materialEntry("#Coef_2k", acMat.Absorption.Coef2k);
						materialEntry("#Coef_4k", acMat.Absorption.Coef4k);
					}
				}
				ImGui::EndChildFrame();

				if (materialToDelete >= 0 && materialToDelete < userConfig.AcousticMaterials.size())
				{
					userConfig.AcousticMaterials.erase(userConfig.AcousticMaterials.begin() + materialToDelete);
					userConfigModified = true;
				}

				ImGuiEx::EndTreeNode();
			}
#endif // HZ_HAS_SPATIAL_AUDIO


			if (userConfigModified)
			{
				MiniAudioEngine::Get().SetUserConfiguration(userConfig);
				s_SerializeProject = true;
			}

			// Scene Reverb Properties
			if (auto* masterReverb = MiniAudioEngine::Get().GetMasterReverb())
			{
				ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]);
				ImGui::TextUnformatted("Master Reverb");
				ImGui::PopFont();

				using namespace Audio;
			
				ImGuiEx::BeginPropertyGrid();

				float preDelay = masterReverb->GetParameter(DSP::EReverbParameters::PreDelay);
				float roomSize = masterReverb->GetParameter(DSP::EReverbParameters::RoomSize) / 0.98f; // Reverb algorithm requirment
				float damping = masterReverb->GetParameter(DSP::EReverbParameters::Damp);
				float width = masterReverb->GetParameter(DSP::EReverbParameters::Width);
				
				if (ImGuiEx::Property(masterReverb->GetParameterName(DSP::EReverbParameters::PreDelay), preDelay, 1.0f, 0.0f, 1000.0f))
				{
					preDelay = std::min(preDelay, 1000.0f);
					masterReverb->SetParameter(DSP::EReverbParameters::PreDelay, preDelay);
				}
				
				if (ImGuiEx::Property(masterReverb->GetParameterName(DSP::EReverbParameters::RoomSize), roomSize, 0.0f, 0.0f, 1.0f))
					masterReverb->SetParameter(DSP::EReverbParameters::RoomSize, roomSize * 0.98f);
				
				if (ImGuiEx::Property(masterReverb->GetParameterName(DSP::EReverbParameters::Damp), damping, 0.0f, 0.0f, 2.0f))
				{
					damping = std::min(damping, 2.0f);  // Reverb algorithm requirment
					masterReverb->SetParameter(DSP::EReverbParameters::Damp, damping);
				}
				
				if (ImGuiEx::Property(masterReverb->GetParameterName(DSP::EReverbParameters::Width), width, 0.0f, 0.0f, 1.0f))
					masterReverb->SetParameter(DSP::EReverbParameters::Width, width);

				ImGuiEx::EndPropertyGrid();
			}

			ImGuiEx::EndTreeNode();
		}
		else
			ImGuiEx::ShiftCursorY(-(ImGui::GetStyle().ItemSpacing.y + 1.0f));

		ImGui::PopID();
	}

	void ProjectSettingsWindow::RenderScriptingSettings()
	{
		ImGui::PushID("ScriptingSettings");
		if (ImGuiEx::PropertyGridHeader("Scripting", false))
		{
			ImGuiEx::BeginPropertyGrid();
			s_SerializeProject |= ImGuiEx::Property("Script Module Path", m_Project->m_Config.ScriptModulePath);
			s_SerializeProject |= ImGuiEx::Property("Default Namespace", m_Project->m_Config.DefaultNamespace);
			s_SerializeProject |= ImGuiEx::Property("Automatically Reload Assembly", m_Project->m_Config.AutomaticallyReloadAssembly);
			ImGuiEx::EndPropertyGrid();

			ImGui::TreePop();
		}
		else
			ImGuiEx::ShiftCursorY(-(ImGui::GetStyle().ItemSpacing.y + 1.0f));

		ImGui::PopID();
	}

	void ProjectSettingsWindow::RenderPhysicsSettings()
	{
		ImGui::PushID("PhysicsSettings");
		if (ImGuiEx::PropertyGridHeader("Physics", false))
		{
			ImGuiEx::BeginPropertyGrid();

			{
				auto& settings = PhysicsSystem::GetSettings();

				PhysicsAPIType physicsAPIType = Project::GetActive()->m_Config.CurrentPhysicsAPI;

				static const char* physicsAPINames[] = { "Jolt", "PhysX" };
				if (ImGuiEx::PropertyDropdown<PhysicsAPIType, int32_t>("Physics API", physicsAPINames, 2, physicsAPIType))
				{
					PhysicsSystem::Shutdown();
					PhysicsAPI::SetCurrentAPI(physicsAPIType);
					Project::GetActive()->m_Config.CurrentPhysicsAPI = physicsAPIType;
					PhysicsSystem::Init();
				}

				ImGuiEx::Property("Fixed Timestep (Default: 0.02)", settings.FixedTimestep);
				ImGuiEx::Property("Gravity (Default: -9.81)", settings.Gravity.y);

				ImGuiEx::PropertySlider("Position Solver Iterations", (int&)settings.PositionSolverIterations, 2, 20);
				ImGuiEx::PropertySlider("Velocity Solver Iterations", (int&)settings.VelocitySolverIterations, 2, 20);

				ImGuiEx::Property("Max Bodies (Hard Limit)", settings.MaxBodies, 1, 100000);

				ImGuiEx::Property("Capture on Play", settings.CaptureOnPlay);

				ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::Theme::backgroundDark);
				ImGui::PushStyleColor(ImGuiCol_Border, Colors::Theme::backgroundDark);

				auto singleColumnSeparator = []
				{
					ImDrawList* draw_list = ImGui::GetWindowDrawList();
					ImVec2 p = ImGui::GetCursorScreenPos();
					draw_list->AddLine(ImVec2(p.x - 9999, p.y), ImVec2(p.x + 9999, p.y), ImGui::GetColorU32(ImGuiCol_Border));
				};

				ImGui::Spacing();

				auto GetUniqueName = []()
				{
					int counter = 0;
					auto checkID = [&counter](auto checkID) -> std::string
					{
						++counter;
						const std::string counterStr = [&counter] {
							if (counter < 10)
								return "0" + std::to_string(counter);
							else
								return std::to_string(counter);
						}();

						std::string idstr = "NewLayer_" + counterStr;
						if (PhysicsLayerManager::GetLayer(idstr).IsValid())
							return checkID(checkID);
						else
							return idstr;
					};

					return checkID(checkID);
				};

				bool renameSelectedLayer = false;

				if (ImGui::Button("New Layer", { 80.0f, 28.0f }))
				{
					std::string name = GetUniqueName();
					m_SelectedLayer = PhysicsLayerManager::AddLayer(name);
					renameSelectedLayer = true;
					s_SerializeProject = true;
				}

				ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 100.0f), ImVec2(9999.0f, 9999.0f));
				ImGui::BeginChild("LayersList");
				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, { 8.0f, 0.0f });

				int32_t layerToDelete = -1;

				for (const auto& layer : PhysicsLayerManager::GetLayers())
				{
					ImGui::PushID(layer.Name.c_str());

					ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_Leaf;
					bool selected = m_SelectedLayer == layer.LayerID;

					if (selected)
					{
						ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);
						flags |= ImGuiTreeNodeFlags_Selected;
					}

					if (ImGui::TreeNodeEx(layer.Name.c_str(), flags))
						ImGui::TreePop();

					bool itemClicked = ImGui::IsMouseReleased(ImGuiMouseButton_Left) && ImGui::IsItemHovered(ImGuiHoveredFlags_None) &&
						ImGui::GetMouseDragDelta(ImGuiMouseButton_Left, 1.0f).x == 0.0f &&
						ImGui::GetMouseDragDelta(ImGuiMouseButton_Left, 1.0f).y == 0.0f;

					if (itemClicked)
						m_SelectedLayer = layer.LayerID;

					if (selected)
						ImGui::PopStyleColor();

					if (layer.LayerID > 0 && ImGui::BeginPopupContextItem())
					{
						if (ImGui::MenuItem("Rename", "F2"))
						{
							m_SelectedLayer = layer.LayerID;
							renameSelectedLayer = true;
						}

						if (ImGui::MenuItem("Delete", "Delete"))
						{
							if (selected)
								m_SelectedLayer = -1;

							layerToDelete = layer.LayerID;
							s_SerializeProject = true;
						}

						ImGui::EndPopup();
					}

					ImGui::PopID();
				}

				if (Input::IsKeyDown(KeyCode::F2) && m_SelectedLayer != -1)
					renameSelectedLayer = true;

				if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered())
					m_SelectedLayer = -1;

				ImGui::PopStyleVar();
				ImGui::EndChild();
				ImGui::PopStyleColor(2);

				ImGui::NextColumn();

				if (m_SelectedLayer != -1)
				{
					PhysicsLayer& layerInfo = PhysicsLayerManager::GetLayer(m_SelectedLayer);

					auto propertyGridSpacing = []
					{
						ImGui::Spacing();
						ImGui::NextColumn();
						ImGui::NextColumn();
					};

					ImGui::Spacing();
					ImGui::Spacing();
					ImGui::Spacing();
					ImGui::Spacing();
					ImGui::Spacing();
					
					singleColumnSeparator();

					ImGui::Spacing();
					ImGui::Spacing();

					static char buffer[256 + 1] {};
					strncpy(buffer, layerInfo.Name.c_str(), 256);
					ImGui::Text("Layer Name: ");

					ImGui::SameLine();
					ImGui::PushStyleColor(ImGuiCol_FrameBg, { 0.08f,0.08f,0.08f,1.0f });

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 3.0f);

					ImGuiInputTextFlags text_flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll;

					if (layerInfo.Name == "Default")
						text_flags |= ImGuiInputTextFlags_ReadOnly;

					ImGui::PushID("selected_layer_name");
					if (renameSelectedLayer)
						ImGui::SetKeyboardFocusHere();
					float maxWidth = ImGui::GetContentRegionAvail().x;
					if (ImGui::InputText("##selected_layer_name", buffer, 256, text_flags))
					{
						PhysicsLayerManager::UpdateLayerName(layerInfo.LayerID, buffer);
						s_SerializeProject = true;
					}
					ImGui::PopID();

					ImGui::Text("Collides with Self: ");
					ImGui::SameLine();
					ImGui::Checkbox("##collides_with_self_ID", &layerInfo.CollidesWithSelf);

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 3.0f);

					ImGui::PopStyleColor();

					const float width = ImGui::GetColumnWidth();
					const float borderOffset = 7.0f;
					const float bottomAreaHeight = 50.0f;
					auto layersBounds = ImGui::GetContentRegionAvail();
					layersBounds.x = width - borderOffset;
					//layersBounds.y -= bottomAreaHeight;

					ImGui::BeginChild("Collides With", layersBounds, false);
					ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, { 0.0f, 1.0f });
					ImGui::Dummy({ width, 0.0f }); // 1px space offset

					ImGuiEx::BeginPropertyGrid();
					for (const auto& layer : PhysicsLayerManager::GetLayers())
					{
						if (layer.LayerID == m_SelectedLayer)
							continue;

						ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 1.0f); // adding 1px "border"

						bool shouldCollide = layerInfo.CollidesWith & layer.BitValue;
						if (ImGuiEx::Property(layer.Name.c_str(), shouldCollide))
						{
							PhysicsLayerManager::SetLayerCollision(m_SelectedLayer, layer.LayerID, shouldCollide);
							s_SerializeProject = true;
						}
					}

					ImGuiEx::EndPropertyGrid();
					ImGui::PopStyleVar();
					ImGui::EndChild();
				}

				if (layerToDelete > 0)
					PhysicsLayerManager::RemoveLayer(layerToDelete);
			}
			ImGuiEx::EndPropertyGrid();

			ImGuiEx::BeginPropertyGrid();

			if (ImGui::Button("Rebuild Collider Cache"))
				PhysicsSystem::GetMeshCache().Rebuild();

			ImGuiEx::EndPropertyGrid();

			ImGui::TreePop();
		}
		else
			ImGuiEx::ShiftCursorY(-(ImGui::GetStyle().ItemSpacing.y + 1.0f));

		ImGui::PopID();
	}

	void ProjectSettingsWindow::RenderLogSettings()
	{
		ImGui::PushID("LogSettings");
		if (ImGuiEx::PropertyGridHeader("Log", false))
		{
			if (ImGuiEx::Button("Reset to Default", ImVec2(0, 28)))
				Log::SetDefaultTagSettings(); 

			ImGuiEx::BeginPropertyGrid(3);
			auto& tags = Log::EnabledTags();
			for (auto& [name, details] : tags)
			{
				// Don't show untagged log
				if (!name.empty())
				{
					ImGui::PushID(name.c_str());

					ImGuiEx::Property(name.c_str(), details.Enabled);

					const char* levelStrings[] = { "Trace", "Info", "Warn", "Error", "Fatal"};
					int currentLevel = (int)details.LevelFilter;
					if (ImGuiEx::PropertyDropdownNoLabel("LevelFilter", levelStrings, 5, &currentLevel))
						details.LevelFilter = (Log::Level)currentLevel;

					ImGui::PopID();
				}
			}
			ImGuiEx::EndPropertyGrid();
			ImGui::TreePop();
		}
		ImGui::PopID();
	}
}

