#include "hzpch.h"
#include "SceneHierarchyPanel.h"

#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Audio/AudioComponent.h"
#include "Hazel/Audio/AudioEngine.h"
#include "Hazel/Audio/Editor/ReverbEffectProperties.h"
#include "Hazel/Audio/Editor/AudioComponentProperties.h"
#include "Hazel/Audio/Editor/AudioListenerComponentProperties.h"
#include "Hazel/Core/Events/SceneEvents.h"
#include "Hazel/Core/Input.h"

#include "Hazel/Debug/Profiler.h"

#include "Hazel/Editor/EditorApplicationSettings.h"
#include "Hazel/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphEditor.h"
#include "Hazel/Editor/Properties/GenericPropertyEdit.h"
#include "Hazel/ImGui/CustomTreeNode.h"
#include "Hazel/ImGui/ImGuiEx.h"
#include "Hazel/ImGui/ImGuiWidgets.h"
#include "Hazel/Physics/PhysicsLayer.h"
#include "Hazel/Physics/PhysicsScene.h"
#include "Hazel/Physics/PhysicsSystem.h"
#include "Hazel/Script/ScriptEngine.h"
#include "Hazel/Script/ScriptAsset.h"
#include "Hazel/Renderer/MeshFactory.h"
#include "Hazel/Renderer/Renderer.h"
#include "Hazel/Renderer/UI/Font.h"
#include "Hazel/Scene/Prefab.h"
#include "Hazel/Utilities/AnimationUtils.h"

#include "Hazel/Reflection/TypeDescriptor.h"

#include <format>
#include <imgui.h>
#include <imgui/imgui_internal.h>

using namespace magic_enum::bitwise_operators; // out-of-the-box bitwise operators for enums.

namespace Hazel {

	static ImRect s_WindowBounds;
	static bool s_ActivateSearchWidget = false;

	SceneHierarchyPanel::SceneHierarchyPanel(const Ref<Scene>& context, bool isWindow)
		: m_Context(context), m_IsWindow(isWindow)
	{
		if (m_Context)
			m_Context->SetEntityDestroyedCallback([this](Entity entity) { OnExternalEntityDestroyed(entity); });

		m_ComponentCopyScene = Scene::CreateEmpty();
		m_ComponentCopyEntity = m_ComponentCopyScene->CreateEntity();
	}

	void SceneHierarchyPanel::SetSceneContext(const Ref<Scene>& scene)
	{
		m_Context = scene;
		if (m_Context)
			m_Context->SetEntityDestroyedCallback([this](Entity entity) { OnExternalEntityDestroyed(entity); });
	}

	void SceneHierarchyPanel::OnImGuiRender(bool& isOpen)
	{
		HZ_PROFILE_FUNC();
		if (m_IsWindow)
		{
			ImGuiEx::ScopedStyle padding(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
			ImGui::Begin("Scene Hierarchy", &isOpen);
		}

		m_IsWindowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

		ImRect windowRect = { ImGui::GetWindowContentRegionMin(), ImGui::GetWindowContentRegionMax() };

		{
			const float edgeOffset = 4.0f;
			ImGuiEx::ShiftCursorX(edgeOffset * 3.0f);
			ImGuiEx::ShiftCursorY(edgeOffset * 2.0f);

			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - edgeOffset * 3.0f);

			static std::string searchedString;

			if (s_ActivateSearchWidget)
			{
				ImGui::SetKeyboardFocusHere();
				s_ActivateSearchWidget = false;
			}

			ImGuiEx::Widgets::SearchWidget(searchedString);

			ImGui::Spacing();
			ImGuiEx::ShiftCursorX(edgeOffset * 3.0f);
			ImGui::Text("%d entities", (int)m_Context->GetEntityMap().size());
			ImGui::Spacing();

			// Entity list
			//------------

			ImGuiEx::ScopedStyle cellPadding(ImGuiStyleVar_CellPadding, ImVec2(4.0f, 0.0f));

			// Alt row colour
			const ImU32 colRowAlt = ImGuiEx::ColourWithMultipliedValue(Colors::Theme::backgroundDark, 1.3f);
			ImGuiEx::ScopedColour tableBGAlt(ImGuiCol_TableRowBgAlt, colRowAlt);

			// Table
			{
				// Scrollable Table uses child window internally
				ImGuiEx::ScopedColour tableBg(ImGuiCol_ChildBg, Colors::Theme::backgroundDark);

				ImGuiTableFlags tableFlags = ImGuiTableFlags_NoPadInnerX
					| ImGuiTableFlags_Resizable
					| ImGuiTableFlags_Reorderable
					| ImGuiTableFlags_ScrollY
					/*| ImGuiTableFlags_RowBg *//*| ImGuiTableFlags_Sortable*/;

				const int numColumns = 3;
				if (ImGui::BeginTable("##SceneHierarchy-Table", numColumns, tableFlags, ImVec2(ImGui::GetContentRegionAvail())))
				{

					ImGui::TableSetupColumn("Label");
					ImGui::TableSetupColumn("Type");
					ImGui::TableSetupColumn("Visibility");

					// Headers
					{
						const ImU32 colActive = ImGuiEx::ColourWithMultipliedValue(Colors::Theme::groupHeader, 1.2f);
						ImGuiEx::ScopedColourStack headerColours(ImGuiCol_HeaderHovered, colActive,
															ImGuiCol_HeaderActive, colActive);

						ImGui::TableSetupScrollFreeze(ImGui::TableGetColumnCount(), 1);

						ImGui::TableNextRow(ImGuiTableRowFlags_Headers, 22.0f);
						for (int column = 0; column < ImGui::TableGetColumnCount(); column++)
						{
							ImGui::TableSetColumnIndex(column);
							const char* column_name = ImGui::TableGetColumnName(column);
							ImGuiEx::ScopedID columnID(column);

							ImGuiEx::ShiftCursor(edgeOffset * 3.0f, edgeOffset * 2.0f);
							ImGui::TableHeader(column_name);
							ImGuiEx::ShiftCursor(-edgeOffset * 3.0f, -edgeOffset * 2.0f);
						}
						ImGui::SetCursorPosX(ImGui::GetCurrentTable()->OuterRect.Min.x);
						ImGuiEx::Draw::Underline(true, 0.0f, 5.0f);
					}

					// List
					{
						ImGuiEx::ScopedColourStack entitySelection(ImGuiCol_Header, IM_COL32_DISABLE,
															  ImGuiCol_HeaderHovered, IM_COL32_DISABLE,
															  ImGuiCol_HeaderActive, IM_COL32_DISABLE);

						auto view = m_Context->GetAllEntitiesWith<IDComponent, RelationshipComponent>();
						for (auto entity : view)
						{
							Entity e(entity, m_Context.Raw());
							if (e.GetParentUUID() == 0)
								DrawEntityNode({ entity, m_Context.Raw() }, searchedString);
						}
					}

					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Spacing();
					ImGui::Dummy(ImVec2(0, 50.0f));

					if (ImGui::BeginPopupContextWindow(nullptr, ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
					{
						DrawEntityCreateMenu({});
						ImGui::EndPopup();
					}


					ImGui::EndTable();
				}
			}

			s_WindowBounds = ImGui::GetCurrentWindow()->Rect();
		}

		if (ImGui::BeginDragDropTargetCustom(windowRect, ImGui::GetCurrentWindow()->ID))
		{
			const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("scene_entity_hierarchy", ImGuiDragDropFlags_AcceptNoDrawDefaultRect);

			if (payload)
			{
				size_t count = payload->DataSize / sizeof(UUID);

				bool canDrop = true;
				for (size_t i = 0; i < count; i++)
				{
					UUID entityID = *(((UUID*)payload->Data) + i);
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					if (entity.HasComponent<MeshTagComponent>())
					{
						canDrop = false;
						break;
					}
				}

				if (canDrop)
				{
					for (size_t i = 0; i < count; i++)
					{
						UUID entityID = *(((UUID*)payload->Data) + i);
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						m_Context->UnparentEntity(entity);
					}
				}
			}

			ImGui::EndDragDropTarget();
		}

		{
			ImGuiEx::ScopedStyle windowPadding(ImGuiStyleVar_WindowPadding, ImVec2(2.0, 4.0f));
			ImGui::Begin("Properties");
			m_IsHierarchyOrPropertiesFocused = m_IsWindowFocused || ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
			DrawComponents(SelectionManager::GetSelections(m_Context->GetUUID()));
			ImGui::End();
		}

		if (m_IsWindow)
			ImGui::End();
	}

	void SceneHierarchyPanel::OnEvent(Event& event)
	{
		if (!m_IsWindowFocused)
			return;

		EventDispatcher dispatcher(event);
		dispatcher.Dispatch<MouseButtonReleasedEvent>([&](MouseButtonReleasedEvent& e)
		{
			if (ImGui::IsMouseHoveringRect(s_WindowBounds.Min, s_WindowBounds.Max, false) && !ImGui::IsAnyItemHovered())
			{
				m_FirstSelectedRow = -1;
				m_LastSelectedRow = -1;
				SelectionManager::DeselectAll();
				return true;
			}

			return false;
		});

		dispatcher.Dispatch<KeyPressedEvent>([&](KeyPressedEvent& e)
		{
			if (!m_IsWindowFocused)
				return false;

			switch (e.GetKeyCode())
			{
				case KeyCode::F:
				{
					s_ActivateSearchWidget = true;
					return true;
				}
				case KeyCode::Escape:
				{
					m_FirstSelectedRow = -1;
					m_LastSelectedRow = -1;
					break;
				}
			}

			return false;
		});
	}

	void SceneHierarchyPanel::DrawEntityCreateMenu(Entity parent)
	{
		if (!ImGui::BeginMenu("Create"))
			return;

		Entity newEntity;

		if (ImGui::MenuItem("Empty Entity"))
		{
			newEntity = m_Context->CreateEntity("Empty Entity");
		}

		if (ImGui::BeginMenu("Camera"))
		{
			if (ImGui::MenuItem("From View"))
			{
				newEntity = m_Context->CreateEntity("Camera");
				newEntity.AddComponent<CameraComponent>();

				for (auto& func : m_EntityContextMenuPlugins)
					func(newEntity);
			}

			if (ImGui::MenuItem("At World Origin"))
			{
				newEntity = m_Context->CreateEntity("Camera");
				newEntity.AddComponent<CameraComponent>();
			}

			ImGui::EndMenu();
		}

		if (ImGui::MenuItem("Text"))
		{
			newEntity = m_Context->CreateEntity("Text");
			auto& textComp = newEntity.AddComponent<TextComponent>();
			textComp.FontHandle = Font::GetDefaultFont()->Handle;
		}
		
		if (ImGui::MenuItem("Sprite"))
		{
			newEntity = m_Context->CreateEntity("Sprite");
			auto& spriteComp = newEntity.AddComponent<SpriteRendererComponent>();
		}

		if (ImGui::BeginMenu("3D"))
		{
			auto create3DEntity = [this](const char* entityName, const char* targetAssetName, const char* sourceAssetName)
			{
				Entity entity = m_Context->CreateEntity(entityName);
				std::filesystem::path sourcePath = "Meshes/Default/Source";
				std::filesystem::path targetPath = "Meshes/Default";
				auto mesh = Project::GetEditorAssetManager()->GetAssetHandleFromFilePath(targetPath / targetAssetName);
				if (mesh != 0)
				{
					entity.AddComponent<StaticMeshComponent>(mesh);
				}
				else
				{
					if (std::filesystem::exists(Project::GetActiveAssetDirectory() / sourcePath / sourceAssetName))
					{
						AssetHandle assetHandle = Project::GetEditorAssetManager()->GetAssetHandleFromFilePath(sourcePath / sourceAssetName);
						if (AssetManager::GetAsset<Asset>(assetHandle))
						{
							Ref<StaticMesh> mesh = Project::GetEditorAssetManager()->CreateOrReplaceAsset<StaticMesh>(targetPath / targetAssetName, assetHandle, /*generateColliders=*/false);
							entity.AddComponent<StaticMeshComponent>(mesh->Handle);
						}
					}
					else
						HZ_CONSOLE_LOG_WARN("Please import the default mesh source files to the following path: {0}", Project::GetActiveAssetDirectory() / sourcePath);
				}
				return entity;
			};

			if (ImGui::MenuItem("Cube"))
			{
				newEntity = create3DEntity("Cube", "Cube.hsmesh", "Cube.gltf");
				newEntity.AddComponent<BoxColliderComponent>();
			}

			if (ImGui::MenuItem("Sphere"))
			{
				newEntity = create3DEntity("Sphere", "Sphere.hsmesh", "Sphere.gltf");
				newEntity.AddComponent<SphereColliderComponent>();
			}

			if (ImGui::MenuItem("Capsule"))
			{
				newEntity = create3DEntity("Capsule", "Capsule.hsmesh", "Capsule.gltf");
				newEntity.AddComponent<CapsuleColliderComponent>();
			}

			if (ImGui::MenuItem("Cylinder"))
			{
				newEntity = create3DEntity("Cylinder", "Cylinder.hsmesh", "Cylinder.gltf");
				newEntity.AddComponent<MeshColliderComponent>();
				PhysicsSystem::GetOrCreateColliderAsset(newEntity, newEntity.GetComponent<MeshColliderComponent>());
			}

			if (ImGui::MenuItem("Torus"))
			{
				newEntity = create3DEntity("Torus", "Torus.hsmesh", "Torus.gltf");
				newEntity.AddComponent<MeshColliderComponent>();
				PhysicsSystem::GetOrCreateColliderAsset(newEntity, newEntity.GetComponent<MeshColliderComponent>());
			}

			if (ImGui::MenuItem("Plane"))
			{
				newEntity = create3DEntity("Plane", "Plane.hsmesh", "Plane.gltf");
				
				// A mesh collider won't work for a plane since it has zero height.
				// This leads to crashes in the Physics system.
				// We have two choices. Either:
				// * Don't create any collider at all
				// * Create a box collider with a small, non-zero height
				// I've chosen the latter.
				auto& boxCollider = newEntity.AddComponent<BoxColliderComponent>();
				boxCollider.HalfSize = glm::vec3(0.5f, 0.02f, 0.5f); // 0.02 is smallest the height can be before Jolt Physics gives up.
				boxCollider.Offset = glm::vec3(0.0f, -0.02f, 0.0f);
			}

			if (ImGui::MenuItem("Cone"))
			{
				newEntity = create3DEntity("Cone", "Cone.hsmesh", "Cone.gltf");
				newEntity.AddComponent<MeshColliderComponent>();
				PhysicsSystem::GetOrCreateColliderAsset(newEntity, newEntity.GetComponent<MeshColliderComponent>());
			}

			ImGui::EndMenu();
		}

		ImGui::Separator();

		if (ImGui::MenuItem("Directional Light"))
		{
			newEntity = m_Context->CreateEntity("Directional Light");
			newEntity.AddComponent<DirectionalLightComponent>();
			newEntity.GetComponent<TransformComponent>().SetRotationEuler(glm::radians(glm::vec3{80.0f, 10.0f, 0.0f}));
		}

		if (ImGui::MenuItem("Point Light"))
		{
			newEntity = m_Context->CreateEntity("Point Light");
			newEntity.AddComponent<PointLightComponent>();
		}

		if (ImGui::MenuItem("Spot Light"))
		{
			newEntity = m_Context->CreateEntity("Spot Light");
			newEntity.AddComponent<SpotLightComponent>();
			newEntity.GetComponent<TransformComponent>().Translation = glm::vec3{ 0 };
			newEntity.GetComponent<TransformComponent>().SetRotationEuler(glm::radians(glm::vec3{90.0f, 0.0f, 0.0f}));
		}

		if (ImGui::MenuItem("Sky Light"))
		{
			newEntity = m_Context->CreateEntity("Sky Light");
			newEntity.AddComponent<SkyLightComponent>();
		}

		ImGui::Separator();

		if (ImGui::MenuItem("Ambient Sound"))
		{
			newEntity = m_Context->CreateEntity("Ambient Sound");
			newEntity.AddComponent<AudioComponent>();
		}

#if HZ_HAS_SPATIAL_AUDIO
		if (ImGui::MenuItem("Reverb Volume"))
		{
			newEntity = m_Context->CreateEntity("Reverb Volume");
			newEntity.AddComponent<BoxColliderComponent>().HalfSize = glm::vec3(2.0f, 2.0f, 2.0f);
			newEntity.AddComponent<RigidBodyComponent>().IsTrigger = true;
			newEntity.AddComponent<LateReverbComponent>();
		}

		if (ImGui::MenuItem("Spatial Audio Volume"))
		{
			newEntity = m_Context->CreateEntity("Spatial Audio Volume");
			newEntity.AddComponent<BoxColliderComponent>().HalfSize = glm::vec3(2.0f, 2.0f, 2.0f);
			newEntity.AddComponent<RigidBodyComponent>().IsTrigger = true;
			newEntity.AddComponent<RoomSpaceComponent>();
		}
#endif // HZ_HAS_SPATIAL_AUDIO


		if (newEntity)
		{
			if (parent)
			{
				m_Context->ParentEntity(newEntity, parent);
				newEntity.Transform().Translation = glm::vec3(0.0f);
			}

			SelectionManager::DeselectAll();
			SelectionManager::Select(m_Context->GetUUID(), newEntity.GetUUID());
		}

		ImGui::EndMenu();
	}

	bool SceneHierarchyPanel::TagSearchRecursive(Entity entity, std::string_view searchFilter, uint32_t maxSearchDepth, uint32_t currentDepth)
	{
		if (searchFilter.empty())
			return false;

		for (auto child : entity.Children())
		{
			Entity e = m_Context->GetEntityWithUUID(child);
			if (e.HasComponent<TagComponent>())
			{
				if (ImGuiEx::IsMatchingSearch(e.GetComponent<TagComponent>().Tag, searchFilter))
					return true;
			}

			bool found = TagSearchRecursive(e, searchFilter, maxSearchDepth, currentDepth + 1);
			if (found)
				return true;
		}
		return false;
	}


	void SceneHierarchyPanel::DrawEntityNode(Entity entity, const std::string& searchFilter)
	{
		const char* name = "Unnamed Entity";
		if (entity.HasComponent<TagComponent>())
			name = entity.GetComponent<TagComponent>().Tag.c_str();

		const uint32_t maxSearchDepth = 10;
		bool hasChildMatchingSearch = TagSearchRecursive(entity, searchFilter, maxSearchDepth);

		if (!ImGuiEx::IsMatchingSearch(name, searchFilter) && !hasChildMatchingSearch)
			return;

		const float edgeOffset = 4.0f;
		const float rowHeight = 21.0f;

		// ImGui item height tweaks
		auto* window = ImGui::GetCurrentWindow();
		window->DC.CurrLineSize.y = rowHeight;
		//---------------------------------------------
		ImGui::TableNextRow(0, rowHeight);

		// Label column
		//-------------

		ImGui::TableNextColumn();

		window->DC.CurrLineTextBaseOffset = 3.0f;

		const ImVec2 rowAreaMin = ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), 0).Min;
		const ImVec2 rowAreaMax = { ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), ImGui::TableGetColumnCount() - 1).Max.x - 20,
									rowAreaMin.y + rowHeight };

		const bool isSelected = SelectionManager::IsSelected(m_Context->GetUUID(), entity.GetUUID());

		ImGuiTreeNodeFlags flags = (isSelected ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_OpenOnArrow;
		flags |= ImGuiTreeNodeFlags_SpanAvailWidth;

		if (hasChildMatchingSearch)
			flags |= ImGuiTreeNodeFlags_DefaultOpen;

		if (entity.Children().empty())
			flags |= ImGuiTreeNodeFlags_Leaf;


		const std::string strID = std::format("{0}{1}", name, (uint64_t)entity.GetUUID());

		ImGui::PushClipRect(rowAreaMin, rowAreaMax, false);
		bool isRowHovered, held;
		bool isRowClicked = ImGui::ButtonBehavior(ImRect(rowAreaMin, rowAreaMax), ImGui::GetID(strID.c_str()),
												  &isRowHovered, &held, ImGuiButtonFlags_AllowItemOverlap | ImGuiButtonFlags_PressedOnClickRelease | ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
		bool wasRowRightClicked = ImGui::IsMouseReleased(ImGuiMouseButton_Right);

		ImGui::SetItemAllowOverlap();

		ImGui::PopClipRect();

		const bool isWindowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

		const auto& editorSettings = EditorApplicationSettings::Get();
		// Row colouring
		//--------------

		// Fill with light selection colour if any of the child entities selected
		auto isAnyDescendantSelected = [&](Entity ent, auto isAnyDescendantSelected) -> bool
		{
			if (SelectionManager::IsSelected(m_Context->GetUUID(), ent.GetUUID()))
				return true;

			if (!ent.Children().empty())
			{
				for (auto& childEntityID : ent.Children())
				{
					Entity childEntity = m_Context->GetEntityWithUUID(childEntityID);
					if (isAnyDescendantSelected(childEntity, isAnyDescendantSelected))
						return true;
				}
			}

			return false;
		};

		auto fillRowWithColour = [](const ImColor& colour)
		{
			for (int column = 0; column < ImGui::TableGetColumnCount(); column++)
				ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, colour, column);
		};

		if (isSelected)
		{
			if (isWindowFocused || ImGuiEx::NavigatedTo())
				fillRowWithColour(Colors::Theme::selection);
			else
			{
				const ImColor col = ImGuiEx::ColourWithMultipliedValue(Colors::Theme::selection, 0.9f);
				fillRowWithColour(ImGuiEx::ColourWithMultipliedSaturation(col, 0.7f));
			}
		}
		else if (isRowHovered)
		{
			fillRowWithColour(Colors::Theme::groupHeader);
		}
		else if (isAnyDescendantSelected(entity, isAnyDescendantSelected))
		{
			fillRowWithColour(Colors::Theme::selectionMuted);
		}

		// Text colouring
		//---------------

		if (isSelected)
			ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);

		bool isPrefab = entity.HasComponent<PrefabComponent>();
		EntityDomain entityDomain = entity.Domain();
		bool isMeshChild = entity.HasComponent<MeshTagComponent>();
		bool isValidPrefab = false;
		if (isPrefab)
			isValidPrefab = AssetManager::IsAssetHandleValid(entity.GetComponent<PrefabComponent>().PrefabID);

		if (isPrefab && !isSelected)
			ImGui::PushStyleColor(ImGuiCol_Text, isValidPrefab ? Colors::Theme::validPrefab : Colors::Theme::invalidPrefab);

		if(isMeshChild && !isPrefab && !isSelected)
			ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::validPrefab);

		if (entityDomain == EntityDomain::Server && !isSelected && !isPrefab)
			ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::serverDomain);

		bool isMeshValid = true;
		if (editorSettings.HighlightUnsetMeshes && !isSelected && !isPrefab)
		{
			if (entity.HasComponent<MeshComponent>())
				isMeshValid = AssetManager::IsAssetHandleValid(entity.GetComponent<MeshComponent>().Mesh);
			else if (entity.HasComponent<StaticMeshComponent>())
				isMeshValid = AssetManager::IsAssetHandleValid(entity.GetComponent<StaticMeshComponent>().StaticMesh);

			if (!isMeshValid)
				ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::meshNotSet);
		}

		// Tree node
		//----------
		// TODO: clean up this mess
		ImGuiContext& g = *GImGui;
		auto& style = ImGui::GetStyle();
		const ImVec2 label_size = ImGui::CalcTextSize(strID.c_str(), nullptr, false);
		const ImVec2 padding = ((flags & ImGuiTreeNodeFlags_FramePadding)) ? style.FramePadding : ImVec2(style.FramePadding.x, ImMin(window->DC.CurrLineTextBaseOffset, style.FramePadding.y));
		const float text_offset_x = g.FontSize + padding.x * 2;           // Collapser arrow width + Spacing
		const float text_offset_y = ImMax(padding.y, window->DC.CurrLineTextBaseOffset);                    // Latch before ItemSize changes it
		const float text_width = g.FontSize + (label_size.x > 0.0f ? label_size.x + padding.x * 2 : 0.0f);  // Include collapser
		ImVec2 text_pos(window->DC.CursorPos.x + text_offset_x, window->DC.CursorPos.y + text_offset_y);
		const float arrow_hit_x1 = (text_pos.x - text_offset_x) - style.TouchExtraPadding.x;
		const float arrow_hit_x2 = (text_pos.x - text_offset_x) + (g.FontSize + padding.x * 2.0f) + style.TouchExtraPadding.x;
		const bool is_mouse_x_over_arrow = (g.IO.MousePos.x >= arrow_hit_x1 && g.IO.MousePos.x < arrow_hit_x2);

		bool previousState = ImGui::TreeNodeBehaviorIsOpen(ImGui::GetID(strID.c_str()));

		if (is_mouse_x_over_arrow && isRowClicked)
			ImGui::SetNextItemOpen(!previousState);

		if (!isSelected && isAnyDescendantSelected(entity, isAnyDescendantSelected))
			ImGui::SetNextItemOpen(true);

		const bool opened = ImGui::TreeNodeWithIcon(nullptr, ImGui::GetID(strID.c_str()), flags, name, nullptr);

		int32_t rowIndex = ImGui::TableGetRowIndex();
		if (rowIndex >= m_FirstSelectedRow && rowIndex <= m_LastSelectedRow && !SelectionManager::IsSelected(entity.GetUUID()) && m_ShiftSelectionRunning)
		{
			SelectionManager::Select(m_Context->GetUUID(), entity.GetUUID());

			if (SelectionManager::GetSelectionCount(m_Context->GetUUID()) == (m_LastSelectedRow - m_FirstSelectedRow) + 1)
			{
				m_ShiftSelectionRunning = false;
			}
		}

		const std::string rightClickPopupID = std::format("{0}-ContextMenu", strID);

		bool entityDeleted = false;
		if (ImGui::BeginPopupContextItem(rightClickPopupID.c_str()))
		{
			{
				ImGuiEx::ScopedColour colText(ImGuiCol_Text, Colors::Theme::text);
				ImGuiEx::ScopedColourStack entitySelection(ImGuiCol_Header, Colors::Theme::groupHeader,
													  ImGuiCol_HeaderHovered, Colors::Theme::groupHeader,
													  ImGuiCol_HeaderActive, Colors::Theme::groupHeader);

				bool isMeshChild = entity.HasComponent<MeshTagComponent>();
				if (!isSelected)
				{
					if (!Input::IsKeyDown(KeyCode::LeftControl))
						SelectionManager::DeselectAll();

					SelectionManager::Select(m_Context->GetUUID(), entity.GetUUID());
				}

				{
					ImGuiEx::ScopedDisable disable(!entity.GetParent() || isMeshChild);
					if (ImGui::MenuItem("Unparent"))
						m_Context->UnparentEntity(entity, true);
				}

				if (isPrefab && isValidPrefab)
				{
					if (ImGui::MenuItem("Update Prefab"))
					{
						AssetHandle prefabAssetHandle = entity.GetComponent<PrefabComponent>().PrefabID;
						Ref<Prefab> prefab = AssetManager::GetAsset<Prefab>(prefabAssetHandle);
						if (prefab)
							prefab->Create(entity);
						else
							HZ_ERROR("Prefab has invalid asset handle: {0}", prefabAssetHandle);
					}
				}

				DrawEntityCreateMenu(entity);

				{
					ImGuiEx::ScopedDisable disable(isMeshChild);
					if (ImGui::MenuItem("Delete"))
						entityDeleted = true;
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Reset Transform to Mesh"))
					m_Context->ResetTransformsToMesh(entity, false);

				if (ImGui::MenuItem("Reset All Transforms to Mesh"))
					m_Context->ResetTransformsToMesh(entity, true);


				if (!m_EntityContextMenuPlugins.empty())
				{
					ImGui::Separator();

					if (ImGui::MenuItem("Set Transform to Editor Camera Transform"))
					{
						for (auto& func : m_EntityContextMenuPlugins)
						{
							func(entity);
						}
					}
				}
			}

			ImGui::EndPopup();
		}

		// Type column
		//------------
		if (isRowClicked)
		{
			if (wasRowRightClicked)
			{
				ImGui::OpenPopup(rightClickPopupID.c_str());
			}
			else
			{
				bool ctrlDown = Input::IsKeyDown(KeyCode::LeftControl) || Input::IsKeyDown(KeyCode::RightControl);
				bool shiftDown = Input::IsKeyDown(KeyCode::LeftShift) || Input::IsKeyDown(KeyCode::RightShift);
				if (shiftDown && SelectionManager::GetSelectionCount(m_Context->GetUUID()) > 0)
				{
					SelectionManager::DeselectAll(m_Context->GetUUID());

					if (rowIndex < m_FirstSelectedRow)
					{
						m_LastSelectedRow = m_FirstSelectedRow;
						m_FirstSelectedRow = rowIndex;
					}
					else
					{
						m_LastSelectedRow = rowIndex;
					}

					m_ShiftSelectionRunning = true;
				}
				else if (!ctrlDown || shiftDown)
				{
					SelectionManager::DeselectAll();
					SelectionManager::Select(m_Context->GetUUID(), entity.GetUUID());
					m_FirstSelectedRow = rowIndex;
					m_LastSelectedRow = -1;
				}
				else
				{
					if (isSelected)
						SelectionManager::Deselect(m_Context->GetUUID(), entity.GetUUID());
					else
						SelectionManager::Select(m_Context->GetUUID(), entity.GetUUID());
				}
			}

			ImGui::FocusWindow(ImGui::GetCurrentWindow());
		}

		if (isSelected || isPrefab || isMeshChild || (entityDomain == EntityDomain::Server) || (editorSettings.HighlightUnsetMeshes && !isMeshValid))
			ImGui::PopStyleColor();

		// Drag & Drop
		//------------
		if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
		{
			const auto& selectedEntities = SelectionManager::GetSelections(m_Context->GetUUID());
			UUID entityID = entity.GetUUID();

			if (!SelectionManager::IsSelected(m_Context->GetUUID(), entityID))
			{
				const char* name = entity.Name().c_str();
				ImGui::TextUnformatted(name);
				ImGui::SetDragDropPayload("scene_entity_hierarchy", &entityID, 1 * sizeof(UUID));
			}
			else
			{
				for (const auto& selectedEntity : selectedEntities)
				{
					Entity e = m_Context->GetEntityWithUUID(selectedEntity);
					const char* name = e.Name().c_str();
					ImGui::TextUnformatted(name);
				}

				ImGui::SetDragDropPayload("scene_entity_hierarchy", selectedEntities.data(), selectedEntities.size() * sizeof(UUID));
			}

			ImGui::EndDragDropSource();
		}

		if (ImGui::BeginDragDropTarget())
		{
			const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("scene_entity_hierarchy", ImGuiDragDropFlags_AcceptNoDrawDefaultRect);

			if (payload)
			{
				size_t count = payload->DataSize / sizeof(UUID);

				// Do not allow user to rearrange the hierarchy of a mesh entity
				bool canDrop = true;
				for (size_t i = 0; i < count; i++)
				{
					UUID droppedEntityID = *(((UUID*)payload->Data) + i);
					Entity droppedEntity = m_Context->GetEntityWithUUID(droppedEntityID);
					if (droppedEntity.HasComponent<MeshTagComponent>()) canDrop = false;

					if (canDrop && entity.HasComponent<MeshTagComponent>())
					{
						for(auto parent = entity.GetParent(); parent; parent = parent.GetParent())
						{
							if (parent == droppedEntity)
							{
								canDrop = false;
								break;
							}
						}
					}

					if (!canDrop) break;
				}

				if (canDrop)
				{
					for (size_t i = 0; i < count; i++)
					{
						UUID droppedEntityID = *(((UUID*)payload->Data) + i);
						Entity droppedEntity = m_Context->GetEntityWithUUID(droppedEntityID);
						m_Context->ParentEntity(droppedEntity, entity);
					}
				}
			}

			ImGui::EndDragDropTarget();
		}


		ImGui::TableNextColumn();
		if (isPrefab)
		{
			ImGuiEx::ShiftCursorX(edgeOffset * 3.0f);

			if (isSelected)
				ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);

			ImGui::TextUnformatted("Prefab");

			if (isSelected)
				ImGui::PopStyleColor();
		}
		else if (isMeshChild)
		{
			ImGuiEx::ShiftCursorX(edgeOffset * 3.0f);

			if (isSelected)
				ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);

			ImGui::TextUnformatted("Submesh");

			if (isSelected)
				ImGui::PopStyleColor();
		}

		// Draw children
		//--------------

		if (opened)
		{
			for (auto child : entity.Children())
				DrawEntityNode(m_Context->GetEntityWithUUID(child), "");

			ImGui::TreePop();
		}

		// Defer deletion until end of node UI
		if (entityDeleted)
		{
			// NOTE(Peter): Intentional copy since DestroyEntity would call EditorLayer::OnEntityDeleted which deselects the entity
			auto selectedEntities = SelectionManager::GetSelections(m_Context->GetUUID());
			for (auto entityID : selectedEntities)
				m_Context->DestroyEntity(m_Context->GetEntityWithUUID(entityID));
		}
	}

	static bool DrawVec3Control(const std::string_view label, glm::vec3& value, bool& manuallyEdited, float resetValue = 0.0f, float columnWidth = 100.0f, ImGuiEx::VectorAxis renderMultiSelectAxes = ImGuiEx::VectorAxis::None)
	{
		bool modified = false;

		ImGuiEx::PushID();
		ImGui::TableSetColumnIndex(0);
		ImGuiEx::ShiftCursor(17.0f, 7.0f);

		ImGui::Text(label.data());
		ImGuiEx::Draw::Underline(false, 0.0f, 2.0f);

		ImGui::TableSetColumnIndex(1);
		ImGuiEx::ShiftCursor(7.0f, 0.0f);

		modified = ImGuiEx::Widgets::EditVec3(label, ImVec2(ImGui::GetContentRegionAvail().x - 8.0f, ImGui::GetFrameHeightWithSpacing() + 8.0f), resetValue, manuallyEdited, value, renderMultiSelectAxes);
		ImGuiEx::PopID();

		return modified;
	}

	template<typename TComponent>
	void DrawMaterialTable(SceneHierarchyPanel* _this, const std::vector<UUID>& entities, Ref<MaterialTable> meshMaterialTable, Ref<MaterialTable> localMaterialTable)
	{
		if (ImGuiEx::BeginTreeNode("Materials"))
		{
			ImGuiEx::BeginPropertyGrid();

			if (localMaterialTable->GetMaterialCount() != meshMaterialTable->GetMaterialCount())
				localMaterialTable->SetMaterialCount(meshMaterialTable->GetMaterialCount());

			for (uint32_t i = 0; i < (uint32_t)localMaterialTable->GetMaterialCount(); i++)
			{
				if (i == meshMaterialTable->GetMaterialCount())
					ImGui::Separator();

				bool hasLocalMaterial = localMaterialTable->HasMaterial(i);
				bool hasMeshMaterial = meshMaterialTable->HasMaterial(i);

				std::string label = std::format("[Material {0}]", i);

				// NOTE(Peter): Fix for weird ImGui ID bug...
				std::string id = std::format("{0}-{1}", label, i);
				ImGui::PushID(id.c_str());

				ImGuiEx::PropertyAssetReferenceSettings settings;
				if (hasMeshMaterial && !hasLocalMaterial)
				{
					AssetHandle meshMaterialAssetHandle = meshMaterialTable->GetMaterial(i);
					Ref<MaterialAsset> meshMaterialAsset = AssetManager::GetAsset<MaterialAsset>(meshMaterialAssetHandle);
					std::string meshMaterialName = meshMaterialAsset->GetMaterial()->GetName();
					if (meshMaterialName.empty())
						meshMaterialName = "Unnamed Material";

					AssetHandle materialAssetHandle = meshMaterialAsset->Handle;

					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, entities.size() > 1 && _this->IsInconsistentPrimitive<AssetHandle, TComponent>([i](const TComponent& component)
					{
						Ref<MaterialTable> materialTable = nullptr;
						if constexpr (std::is_same_v<TComponent, SubmeshComponent>)
							materialTable = AssetManager::GetAsset<Mesh>(component.Mesh)->GetMaterials();
						else
							materialTable = AssetManager::GetAsset<StaticMesh>(component.StaticMesh)->GetMaterials();

						if (!materialTable || i >= materialTable->GetMaterialCount())
							return (AssetHandle)0;

						return materialTable->GetMaterial(i);
					}));

					ImGuiEx::PropertyAssetReferenceTarget<MaterialAsset>(label.c_str(), meshMaterialName.c_str(), materialAssetHandle, [_this, &entities, i, localMaterialTable](Ref<MaterialAsset> materialAsset) mutable
					{
						Ref<Scene> context = _this->GetSceneContext();

						for (auto entityID : entities)
						{
							Entity entity = context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<TComponent>();

							if (materialAsset == UUID(0))
								component.MaterialTable->ClearMaterial(i);
							else
								component.MaterialTable->SetMaterial(i, materialAsset->Handle);
						}
					}, "", settings);

					ImGui::PopItemFlag();
				}
				else
				{
					// hasMeshMaterial is false, hasLocalMaterial could be true or false
					AssetHandle materialAssetHandle = 0;
					if (hasLocalMaterial)
					{
						materialAssetHandle = localMaterialTable->GetMaterial(i);
						settings.AdvanceToNextColumn = false;
						settings.WidthOffset = ImGui::GetStyle().ItemSpacing.x + 28.0f;
					}

					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, entities.size() > 1 && _this->IsInconsistentPrimitive<AssetHandle, TComponent>([i, localMaterialTable](const TComponent& component)
					{
						Ref<MaterialTable> materialTable = component.MaterialTable;

						if (!materialTable || i >= materialTable->GetMaterialCount())
							return (AssetHandle)0;

						if (!materialTable->HasMaterial(i))
							return (AssetHandle)0;

						return materialTable->GetMaterial(i);
					}));

					ImGuiEx::PropertyAssetReferenceTarget<MaterialAsset>(label.c_str(), nullptr, materialAssetHandle, [_this, &entities, i, localMaterialTable](Ref<MaterialAsset> materialAsset) mutable
					{
						Ref<Scene> context = _this->GetSceneContext();

						for (auto entityID : entities)
						{
							Entity entity = context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<TComponent>();

							if (materialAsset == UUID(0))
								component.MaterialTable->ClearMaterial(i);
							else
								component.MaterialTable->SetMaterial(i, materialAsset->Handle);
						}
					}, "", settings);

					ImGui::PopItemFlag();
				}

				if (hasLocalMaterial)
				{
					ImGui::SameLine();
					float prevItemHeight = ImGui::GetItemRectSize().y;
					if (ImGui::Button(ImGuiEx::GenerateLabelID("X"), { prevItemHeight, prevItemHeight }))
					{
						Ref<Scene> context = _this->GetSceneContext();

						for (auto entityID : entities)
						{
							Entity entity = context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<TComponent>();

							component.MaterialTable->ClearMaterial(i);
						}
					}
					ImGui::NextColumn();
				}

				ImGui::PopID();
			}

			ImGuiEx::EndPropertyGrid();
			ImGuiEx::EndTreeNode();
		}
	}

	template<typename TComponent>
	void DrawMaterialTableFunc(SceneHierarchyPanel* _this, const std::vector<UUID>& entities, Ref<MaterialTable> meshMaterialTable, Ref<MaterialTable> localMaterialTable, const std::function<Ref<MaterialTable>(const TComponent&)>& componentMaterialTable)
	{
		if (ImGuiEx::BeginTreeNode("Materials"))
		{
			ImGuiEx::BeginPropertyGrid();

			if (localMaterialTable->GetMaterialCount() != meshMaterialTable->GetMaterialCount())
				localMaterialTable->SetMaterialCount(meshMaterialTable->GetMaterialCount());

			for (uint32_t i = 0; i < (uint32_t)localMaterialTable->GetMaterialCount(); i++)
			{
				if (i == meshMaterialTable->GetMaterialCount())
					ImGui::Separator();

				bool hasLocalMaterial = localMaterialTable->HasMaterial(i);
				bool hasMeshMaterial = meshMaterialTable->HasMaterial(i);

				std::string label = std::format("[Material {0}]", i);

				// NOTE(Peter): Fix for weird ImGui ID bug...
				std::string id = std::format("{0}-{1}", label, i);
				ImGui::PushID(id.c_str());

				ImGuiEx::PropertyAssetReferenceSettings settings;
				if (hasMeshMaterial && !hasLocalMaterial)
				{
					AssetHandle meshMaterialAssetHandle = meshMaterialTable->GetMaterial(i);
					Ref<MaterialAsset> meshMaterialAsset = AssetManager::GetAsset<MaterialAsset>(meshMaterialAssetHandle);
					std::string meshMaterialName = meshMaterialAsset->GetMaterial()->GetName();
					if (meshMaterialName.empty())
						meshMaterialName = "Unnamed Material";

					AssetHandle materialAssetHandle = meshMaterialAsset->Handle;

					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, entities.size() > 1 && _this->IsInconsistentPrimitive<AssetHandle, TComponent>([i](const TComponent& component)
					{
						Ref<MaterialTable> materialTable = nullptr;
						if constexpr (std::is_same_v<TComponent, SubmeshComponent>)
							materialTable = AssetManager::GetAsset<Mesh>(component.Mesh)->GetMaterials();
						else
							materialTable = AssetManager::GetAsset<StaticMesh>(component.StaticMesh)->GetMaterials();

						if (!materialTable || i >= materialTable->GetMaterialCount())
							return (AssetHandle)0;

						return materialTable->GetMaterial(i);
					}));

					ImGuiEx::PropertyAssetReferenceTarget<MaterialAsset>(label.c_str(), meshMaterialName.c_str(), materialAssetHandle, [_this, &entities, i, localMaterialTable, &componentMaterialTable](Ref<MaterialAsset> materialAsset) mutable
					{
						Ref<Scene> context = _this->GetSceneContext();

						for (auto entityID : entities)
						{
							Entity entity = context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<TComponent>();
							auto materialTable = componentMaterialTable(component);

							if (materialAsset == UUID(0))
								materialTable->ClearMaterial(i);
							else
								materialTable->SetMaterial(i, materialAsset->Handle);
						}
					}, "", settings);

					ImGui::PopItemFlag();
				}
				else
				{
					// hasMeshMaterial is false, hasLocalMaterial could be true or false
					AssetHandle materialAssetHandle = 0;
					if (hasLocalMaterial)
					{
						materialAssetHandle = localMaterialTable->GetMaterial(i);
						settings.AdvanceToNextColumn = false;
						settings.WidthOffset = ImGui::GetStyle().ItemSpacing.x + 28.0f;
					}

					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, entities.size() > 1 && _this->IsInconsistentPrimitive<AssetHandle, TComponent>([i, localMaterialTable, &componentMaterialTable](const TComponent& component)
					{
						Ref<MaterialTable> materialTable = componentMaterialTable(component);

						if (!materialTable || i >= materialTable->GetMaterialCount())
							return (AssetHandle)0;

						if (!materialTable->HasMaterial(i))
							return (AssetHandle)0;

						return materialTable->GetMaterial(i);
					}));

					ImGuiEx::PropertyAssetReferenceTarget<MaterialAsset>(label.c_str(), nullptr, materialAssetHandle, [_this, &entities, i, localMaterialTable, &componentMaterialTable](Ref<MaterialAsset> materialAsset) mutable
					{
						Ref<Scene> context = _this->GetSceneContext();

						for (auto entityID : entities)
						{
							Entity entity = context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<TComponent>();
							auto materialTable = componentMaterialTable(component);

							if (materialAsset == UUID(0))
								materialTable->ClearMaterial(i);
							else
								materialTable->SetMaterial(i, materialAsset->Handle);
						}
					}, "", settings);

					ImGui::PopItemFlag();
				}

				if (hasLocalMaterial)
				{
					ImGui::SameLine();
					float prevItemHeight = ImGui::GetItemRectSize().y;
					if (ImGui::Button(ImGuiEx::GenerateLabelID("X"), { prevItemHeight, prevItemHeight }))
					{
						Ref<Scene> context = _this->GetSceneContext();

						for (auto entityID : entities)
						{
							Entity entity = context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<TComponent>();
							auto materialTable = componentMaterialTable(component);
							materialTable->ClearMaterial(i);
						}
					}
					ImGui::NextColumn();
				}

				ImGui::PopID();
			}

			ImGuiEx::EndPropertyGrid();
			ImGuiEx::EndTreeNode();
		}
	}

	template<typename TComponent, typename... TIncompatibleComponents>
	void DrawSimpleAddComponentButton(SceneHierarchyPanel* _this, const std::string& name, Ref<Texture2D> icon = nullptr)
	{
		bool canAddComponent = false;

		for (const auto& entityID : SelectionManager::GetSelections(_this->GetSceneContext()->GetUUID()))
		{
			Entity entity = _this->GetSceneContext()->GetEntityWithUUID(entityID);
			if (!entity.HasComponent<TComponent>())
			{
				canAddComponent = true;
				break;
			}
		}

		if (!canAddComponent)
			return;

		if (icon == nullptr)
			icon = EditorResources::AssetIcon;
		
		const float rowHeight = 25.0f;
		auto* window = ImGui::GetCurrentWindow();
		window->DC.CurrLineSize.y = rowHeight;
		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableSetColumnIndex(0);

		window->DC.CurrLineTextBaseOffset = 3.0f;

		const ImVec2 rowAreaMin = ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), 0).Min;
		const ImVec2 rowAreaMax = { ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), ImGui::TableGetColumnCount() - 1).Max.x - 20,
									rowAreaMin.y + rowHeight };

		ImGui::PushClipRect(rowAreaMin, rowAreaMax, false);
		bool isRowHovered, held;
		bool isRowClicked = ImGui::ButtonBehavior(ImRect(rowAreaMin, rowAreaMax), ImGui::GetID(name.c_str()), &isRowHovered, &held, ImGuiButtonFlags_AllowItemOverlap);
		ImGui::SetItemAllowOverlap();
		ImGui::PopClipRect();

		auto fillRowWithColour = [](const ImColor& colour)
		{
			for (int column = 0; column < ImGui::TableGetColumnCount(); column++)
				ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, colour, column);
		};

		if (isRowHovered)
			fillRowWithColour(Colors::Theme::background);

		ImGuiEx::ShiftCursor(1.5f, 1.5f);
		ImGuiEx::Image(icon, { rowHeight - 3.0f, rowHeight - 3.0f });
		ImGuiEx::ShiftCursor(-1.5f, -1.5f);
		ImGui::TableSetColumnIndex(1);
		ImGui::SetNextItemWidth(-1);
		ImGui::TextUnformatted(name.c_str());

		if (isRowClicked)
		{
			for (const auto& entityID : SelectionManager::GetSelections(_this->GetSceneContext()->GetUUID()))
			{
				Entity entity = _this->GetSceneContext()->GetEntityWithUUID(entityID);

				if (sizeof...(TIncompatibleComponents) > 0 && entity.HasComponent<TIncompatibleComponents...>())
					continue;

				if (!entity.HasComponent<TComponent>()) {
					EditorStack::Get().PushComponent<TComponent>(entity);
					entity.AddComponent<TComponent>();
				}
			}

			ImGui::CloseCurrentPopup();
		}
	}

	template<typename TComponent, typename... TIncompatibleComponents, typename OnAddedFunction>
	void DrawAddComponentButton(SceneHierarchyPanel* _this, const std::string& name, OnAddedFunction onComponentAdded, Ref<Texture2D> icon = nullptr)
	{
		bool canAddComponent = false;

		for (const auto& entityID : SelectionManager::GetSelections(_this->GetSceneContext()->GetUUID()))
		{
			Entity entity = _this->GetSceneContext()->GetEntityWithUUID(entityID);
			if (!entity.HasComponent<TComponent>())
			{
				canAddComponent = true;
				break;
			}
		}

		if (!canAddComponent)
			return;

		if (icon == nullptr)
			icon = EditorResources::AssetIcon;

		const float rowHeight = 25.0f;
		auto* window = ImGui::GetCurrentWindow();
		window->DC.CurrLineSize.y = rowHeight;
		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableSetColumnIndex(0);

		window->DC.CurrLineTextBaseOffset = 3.0f;

		const ImVec2 rowAreaMin = ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), 0).Min;
		const ImVec2 rowAreaMax = { ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), ImGui::TableGetColumnCount() - 1).Max.x - 20,
									rowAreaMin.y + rowHeight };

		ImGui::PushClipRect(rowAreaMin, rowAreaMax, false);
		bool isRowHovered, held;
		bool isRowClicked = ImGui::ButtonBehavior(ImRect(rowAreaMin, rowAreaMax), ImGui::GetID(name.c_str()), &isRowHovered, &held, ImGuiButtonFlags_AllowItemOverlap);
		ImGui::SetItemAllowOverlap();
		ImGui::PopClipRect();

		auto fillRowWithColour = [](const ImColor& colour)
		{
			for (int column = 0; column < ImGui::TableGetColumnCount(); column++)
				ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, colour, column);
		};

		if (isRowHovered)
			fillRowWithColour(Colors::Theme::background);

		ImGuiEx::ShiftCursor(1.5f, 1.5f);
		ImGuiEx::Image(icon, { rowHeight - 3.0f, rowHeight - 3.0f });
		ImGuiEx::ShiftCursor(-1.5f, -1.5f);
		ImGui::TableSetColumnIndex(1);
		ImGui::SetNextItemWidth(-1);
		ImGui::TextUnformatted(name.c_str());

		if (isRowClicked)
		{
			for (const auto& entityID : SelectionManager::GetSelections(_this->GetSceneContext()->GetUUID()))
			{
				Entity entity = _this->GetSceneContext()->GetEntityWithUUID(entityID);

				if (sizeof...(TIncompatibleComponents) > 0 && entity.HasComponent<TIncompatibleComponents...>())
					continue;

				if (!entity.HasComponent<TComponent>())
				{
					auto& component = entity.AddComponent<TComponent>();
					onComponentAdded(entity, component);
				}
			}

			ImGui::CloseCurrentPopup();
		}
	}

	//==================================================================================
	/// Funky stuff
	template<class TComponentParameterEdit, class TComponent>
	static void DrawGenericComponentEdit(TComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit, Ref<Scene> context)
	{
		if (!context)
			return;

		auto forEachMultiEdit = [&](void* pointerToMember, auto function)
		{
			static_assert(Type::Described<TComponent>::value);
			using Descr = Type::Description<TComponent>;

			for (auto& entityID : entities | std::views::drop(1))
			{
				Entity entity = context->GetEntityWithUUID(entityID);
				auto& component = entity.GetComponent<TComponent>();

				Descr::FindOwnerOfPtrAndApplyToOther(firstComponent, pointerToMember, component, [pointerToMember, &function]<typename TMemb>(TMemb & otherMemb)
				{
					function(otherMemb);
				});
			}
		};

		auto applyMultiEditChange = [&](void* pointerToMember)
		{
			forEachMultiEdit(pointerToMember, [pointerToMember]<typename TMemb>(TMemb & otherMemb)
			{
				otherMemb = *static_cast<TMemb*>(pointerToMember);
			});
		};

		auto checkIfMultiEditValuesSame = [&](void* pointerToMember)
		{
			bool same = true;

			forEachMultiEdit(pointerToMember, [&same, pointerToMember]<typename TMemb>(TMemb & otherMemb)
			{
				if constexpr (std::equality_comparable<TMemb>)
					same &= *static_cast<TMemb*>(pointerToMember) == otherMemb;
			});

			return same;
		};

		Properties::CallbackHandler callbacks;
		callbacks.OnValueChanged.BindLambda(applyMultiEditChange);
		callbacks.OnIsMultiEditedValuesSame.BindLambda(checkIfMultiEditValuesSame);

		// TODO: store currenlty displayed edit, somewhere, rebuilding it every frame is less than ideal.
		//		Alternativelly we could change how it works, instead of Build->Display, traverse the meta info and display
		TComponentParameterEdit edit(firstComponent, context);
		
		edit.Edit->AddCallbackHandler(callbacks);

		if (edit.DisplayEdit(Properties::EEditGroupOptions::InlineInner, isMultiEdit ? Properties::EEditOptions::MultiEdit : 0))
		{
			// Modidifed...
		}
	}
	//==================================================================================


	void SceneHierarchyPanel::DrawComponents(const std::vector<UUID>& entityIDs)
	{
		if (entityIDs.size() == 0)
			return;

		ImGui::AlignTextToFramePadding();

		ImVec2 contentRegionAvailable = ImGui::GetContentRegionAvail();

		ImGuiEx::ShiftCursor(4.0f, 4.0f);

		bool isHoveringID = false;
		const bool isMultiSelect = entityIDs.size() > 1;

		Entity firstEntity = m_Context->GetEntityWithUUID(entityIDs[0]);

		// Draw Tag Field
		{
			const float iconOffset = 6.0f;
			ImGuiEx::ShiftCursor(4.0f, iconOffset);
			ImGuiEx::Image(EditorResources::PencilIcon, ImVec2((float)EditorResources::PencilIcon->GetWidth(), (float)EditorResources::PencilIcon->GetHeight()),
					  ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
					  ImColor(128, 128, 128, 255).Value);

			ImGui::SameLine(0.0f, 4.0f);
			ImGuiEx::ShiftCursorY(-iconOffset);

			const bool inconsistentTag = IsInconsistentString<TagComponent>([](const TagComponent& tagComponent) { return tagComponent.Tag; });
			const std::string& tag = (isMultiSelect && inconsistentTag) ? "---" : firstEntity.Name();

			char buffer[256];
			memset(buffer, 0, 256);
			buffer[0] = 0; // Setting the first byte to 0 makes checking if string is empty easier later.
			memcpy(buffer, tag.c_str(), tag.length());
			ImGui::PushItemWidth(contentRegionAvailable.x * 0.5f);
			ImGuiEx::ScopedStyle frameBorder(ImGuiStyleVar_FrameBorderSize, 0.0f);
			ImGuiEx::ScopedColour frameColour(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
			ImGuiEx::ScopedFont boldFont(ImGui::GetIO().Fonts->Fonts[0]);

			if (Input::IsKeyDown(KeyCode::F2) && (m_IsHierarchyOrPropertiesFocused || ImGuiEx::IsWindowFocused("Viewport")) && !ImGui::IsAnyItemActive())
				ImGui::SetKeyboardFocusHere();

			if (ImGui::InputText("##Tag", buffer, 256))
			{
				for (auto entityID : entityIDs)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);

					std::string tagStr;
					if (buffer[0] == 0)
					{
						// if the entity has no name, the name will be set to Unnamed Entity, this prevents invisible entities in SHP.
						tagStr = "Unnamed Entity";
					}
					else
					{
						tagStr = Utils::String::TrimWhitespace(buffer);

						if (tagStr.empty())
							tagStr = "Unnamed Entity";
					}
					entity.GetComponent<TagComponent>().Tag = tagStr;
				}
			}

			ImGuiEx::DrawItemActivityOutline(ImGuiEx::OutlineFlags_NoOutlineInactive);

			isHoveringID = ImGui::IsItemHovered();

			ImGui::PopItemWidth();
		}

		ImGui::SameLine();
		ImGuiEx::ShiftCursorX(-5.0f);

		float lineHeight = GImGui->Font->FontSize + GImGui->Style.FramePadding.y * 2.0f;

		ImVec2 addTextSize = ImGui::CalcTextSize(" ADD        ");
		addTextSize.x += GImGui->Style.FramePadding.x * 2.0f;
		
		{
			ImGuiEx::ScopedColourStack addCompButtonColours(ImGuiCol_Button, IM_COL32(70, 70, 70, 200),
													   ImGuiCol_ButtonHovered, IM_COL32(70, 70, 70, 255),
													   ImGuiCol_ButtonActive, IM_COL32(70, 70, 70, 150));

			ImGui::SameLine(contentRegionAvailable.x - (addTextSize.x + GImGui->Style.FramePadding.x));
			if (ImGui::Button(" ADD       ", ImVec2(addTextSize.x + 4.0f, lineHeight + 2.0f)))
				ImGui::OpenPopup("AddComponentPanel");

			const float pad = 4.0f;
			const float iconWidth = ImGui::GetFrameHeight() - pad * 2.0f;
			const float iconHeight = iconWidth;
			ImVec2 iconPos = ImGui::GetItemRectMax();
			iconPos.x -= iconWidth + pad;
			iconPos.y -= iconHeight + pad;
			ImGui::SetCursorScreenPos(iconPos);
			ImGuiEx::ShiftCursor(-5.0f, -1.0f);

			ImGuiEx::Image(EditorResources::PlusIcon, ImVec2(iconWidth, iconHeight),
					  ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
					  ImColor(160, 160, 160, 255).Value);
		}
		
		float addComponentPanelStartY = ImGui::GetCursorScreenPos().y;

		ImGui::Spacing();
		ImGui::Spacing();
		ImGui::Spacing();

		{
			ImGuiEx::ScopedFont boldFont(ImGui::GetIO().Fonts->Fonts[0]);
			ImGuiEx::ScopedStyle itemSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
			ImGuiEx::ScopedStyle windowPadding(ImGuiStyleVar_WindowPadding, ImVec2(5, 10));
			ImGuiEx::ScopedStyle windowRounding(ImGuiStyleVar_PopupRounding, 4.0f);
			ImGuiEx::ScopedStyle cellPadding(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 0));
			
			static float addComponentPanelWidth = 250.0f;
			ImVec2 windowPos = ImGui::GetWindowPos();
			const float maxHeight = ImGui::GetContentRegionMax().y - 60.0f;

			ImGui::SetNextWindowPos({ windowPos.x + addComponentPanelWidth / 1.3f, addComponentPanelStartY});
			ImGui::SetNextWindowSizeConstraints({ 50.0f, 50.0f }, { addComponentPanelWidth, maxHeight });
			if (ImGui::BeginPopup("AddComponentPanel", ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDocking))
			{
				// Setup Table
				if (ImGui::BeginTable("##component_table", 2, ImGuiTableFlags_SizingStretchSame))
				{
					ImGui::TableSetupColumn("Icon", ImGuiTableColumnFlags_WidthFixed, addComponentPanelWidth * 0.15f);
					ImGui::TableSetupColumn("ComponentNames", ImGuiTableColumnFlags_WidthFixed, addComponentPanelWidth * 0.85f);

					DrawSimpleAddComponentButton<CameraComponent>(this, "Camera", EditorResources::CameraIcon);
					DrawSimpleAddComponentButton<MeshComponent, MeshTagComponent, StaticMeshComponent>(this, "Mesh", EditorResources::MeshIcon);
					DrawSimpleAddComponentButton<StaticMeshComponent, MeshComponent, MeshTagComponent>(this, "Static Mesh", EditorResources::StaticMeshIcon);
					DrawSimpleAddComponentButton<DirectionalLightComponent>(this, "Directional Light", EditorResources::DirectionalLightIcon);
					DrawSimpleAddComponentButton<PointLightComponent>(this, "Point Light", EditorResources::PointLightIcon);
					DrawSimpleAddComponentButton<SpotLightComponent>(this, "Spot Light", EditorResources::SpotLightIcon);
					DrawSimpleAddComponentButton<SkyLightComponent>(this, "Sky Light", EditorResources::SkyLightIcon);
					DrawSimpleAddComponentButton<ScriptComponent>(this, "Script", EditorResources::ScriptIcon);
					DrawSimpleAddComponentButton<SpriteRendererComponent>(this, "Sprite Renderer", EditorResources::SpriteIcon);
					DrawSimpleAddComponentButton<AnimationComponent>(this, "Animation", EditorResources::AnimationIcon);
					DrawAddComponentButton<TextComponent>(this, "Text", [](Entity entity, TextComponent& tc)
					{
						tc.FontHandle = Font::GetDefaultFont()->Handle;
					}, EditorResources::TextIcon);
					DrawSimpleAddComponentButton<RigidBody2DComponent>(this, "Rigidbody 2D", EditorResources::RigidBody2DIcon);
					DrawSimpleAddComponentButton<BoxCollider2DComponent>(this, "Box Collider 2D", EditorResources::BoxCollider2DIcon);
					DrawSimpleAddComponentButton<CircleCollider2DComponent>(this, "Circle Collider 2D", EditorResources::CircleCollider2DIcon);
					DrawSimpleAddComponentButton<RigidBodyComponent>(this, "Rigidbody", EditorResources::RigidBodyIcon);
					DrawSimpleAddComponentButton<CharacterControllerComponent>(this, "Character Controller", EditorResources::CharacterControllerIcon);
					DrawAddComponentButton<CompoundColliderComponent>(this, "Compound Collider", [&](Entity entity, CompoundColliderComponent& component)
					{
						component.CompoundedColliderEntities = m_Context->GetAllChildren(entity);
						component.CompoundedColliderEntities.push_back(entity.GetUUID());
					}, EditorResources::CompoundColliderIcon);
					DrawSimpleAddComponentButton<BoxColliderComponent>(this, "Box Collider", EditorResources::BoxColliderIcon);
					DrawSimpleAddComponentButton<SphereColliderComponent>(this, "Sphere Collider", EditorResources::SphereColliderIcon);
					DrawSimpleAddComponentButton<CapsuleColliderComponent>(this, "Capsule Collider", EditorResources::CapsuleColliderIcon);
					DrawAddComponentButton<MeshColliderComponent>(this, "Mesh Collider", [&](Entity entity, MeshColliderComponent& colliderComponent)
					{
						PhysicsSystem::GetOrCreateColliderAsset(entity, colliderComponent);
					}, EditorResources::MeshColliderIcon);
					DrawSimpleAddComponentButton<AudioComponent>(this, "Audio", EditorResources::AudioIcon);
					DrawAddComponentButton<AudioListenerComponent>(this, "Audio Listener", [&](Entity entity, AudioListenerComponent& alc)
					{
						auto view = m_Context->GetAllEntitiesWith<AudioListenerComponent>();
						alc.Active = view.size() == 1;
						MiniAudioEngine::Get().RegisterNewListener(alc);
					}, EditorResources::AudioListenerIcon);
					DrawSimpleAddComponentButton<TileRendererComponent>(this, "Tile Renderer", EditorResources::StaticMeshIcon);
#if HZ_HAS_SPATIAL_AUDIO
					DrawSimpleAddComponentButton<SourceReflectionComponent>(this, "Source Reflection", EditorResources::AudioIcon);
					DrawSimpleAddComponentButton<RoomSpaceComponent>(this, "Room Space", EditorResources::AudioIcon);
					DrawSimpleAddComponentButton<LateReverbComponent>(this, "Late Reverb", EditorResources::AudioIcon);
#endif // HZ_HAS_SPATIAL_AUDIO


					ImGui::EndTable();
				}

				ImGui::EndPopup();
			}
		}

		// Domain
		{
			ImGuiEx::BeginPropertyGrid();

			const char* domainOptions[]{"Client", "Server", "Both"};

			const bool isMultiEdit = entityIDs.size() > 1;
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<EntityDomain, DomainComponent>([](const DomainComponent& other) { return other.Domain; }));
			Entity entity = m_Context->GetEntityWithUUID(entityIDs[0]);
			int selected = (int)entity.Domain();
			HZ_CORE_VERIFY(selected >= 0 && selected <= 2);
			if (ImGuiEx::PropertyDropdown("Domain", domainOptions, std::size(domainOptions), &selected))
			{
				HZ_CORE_VERIFY(selected >= 0 && selected <= 2);
				for (const auto& entityID : entityIDs)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.Domain() = (EntityDomain)selected;
				}
			}

			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}

		const auto& editorSettings = EditorApplicationSettings::Get();
		if (editorSettings.AdvancedMode)
		{
			DrawComponent<PrefabComponent>("Prefab", [&](PrefabComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
			{
				ImGuiEx::BeginPropertyGrid();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<UUID, PrefabComponent>([](const PrefabComponent& other) { return other.PrefabID; }));
				if (ImGuiEx::PropertyInput("Prefab ID", (uint64_t&)firstComponent.PrefabID))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<PrefabComponent>().PrefabID = firstComponent.PrefabID;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<UUID, PrefabComponent>([](const PrefabComponent& other) { return other.EntityID; }));
				if (ImGuiEx::PropertyInput("Entity ID", (uint64_t&)firstComponent.EntityID))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<PrefabComponent>().EntityID = firstComponent.EntityID;
					}
				}

				ImGui::PopItemFlag();

				ImGuiEx::EndPropertyGrid();
			});
		}

		DrawComponent<TransformComponent>("Transform", [&](TransformComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::ScopedStyle spacing(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
			ImGuiEx::ScopedStyle padding(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 4.0f));

			ImGui::BeginTable("transformComponent", 2, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_NoClip);
			ImGui::TableSetupColumn("label_column", 0, 100.0f);
			ImGui::TableSetupColumn("value_column", ImGuiTableColumnFlags_IndentEnable | ImGuiTableColumnFlags_NoClip, ImGui::GetContentRegionAvail().x - 100.0f);

			bool translationManuallyEdited = false;
			bool rotationManuallyEdited = false;
			bool scaleManuallyEdited = false;

			if (isMultiEdit)
			{
				ImGuiEx::VectorAxis translationAxes = GetInconsistentVectorAxis<glm::vec3, TransformComponent>([](const TransformComponent& other) { return other.Translation; });
				ImGuiEx::VectorAxis rotationAxes = GetInconsistentVectorAxis<glm::vec3, TransformComponent>([](const TransformComponent& other) { return other.GetRotationEuler(); });
				ImGuiEx::VectorAxis scaleAxes = GetInconsistentVectorAxis<glm::vec3, TransformComponent>([](const TransformComponent& other) { return other.Scale; });

				glm::vec3 translation = firstComponent.Translation;
				glm::vec3 rotation = glm::degrees(firstComponent.GetRotationEuler());
				glm::vec3 scale = firstComponent.Scale;

				glm::vec3 oldTranslation = translation;
				glm::vec3 oldRotation = rotation;
				glm::vec3 oldScale = scale;

				ImGui::TableNextRow();
				bool changed = DrawVec3Control("Translation", translation, translationManuallyEdited, 0.0f, 100.0f, translationAxes);

				ImGui::TableNextRow();
				changed |= DrawVec3Control("Rotation", rotation, rotationManuallyEdited, 0.0f, 100.0f, rotationAxes);

				ImGui::TableNextRow();
				changed |= DrawVec3Control("Scale", scale, scaleManuallyEdited, 1.0f, 100.0f, scaleAxes);

				if (changed)
				{
					if (translationManuallyEdited || rotationManuallyEdited || scaleManuallyEdited)
					{
						translationAxes = GetInconsistentVectorAxis(translation, oldTranslation);
						rotationAxes = GetInconsistentVectorAxis(rotation, oldRotation);
						scaleAxes = GetInconsistentVectorAxis(scale, oldScale);

						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<TransformComponent>();

							if ((translationAxes & ImGuiEx::VectorAxis::X) != ImGuiEx::VectorAxis::None)
								component.Translation.x = translation.x;
							if ((translationAxes & ImGuiEx::VectorAxis::Y) != ImGuiEx::VectorAxis::None)
								component.Translation.y = translation.y;
							if ((translationAxes & ImGuiEx::VectorAxis::Z) != ImGuiEx::VectorAxis::None)
								component.Translation.z = translation.z;

							glm::quat oldRotation = component.GetRotation();
							glm::vec3 newRotationEuler = component.GetRotationEuler();
							if ((rotationAxes & ImGuiEx::VectorAxis::X) != ImGuiEx::VectorAxis::None)
								newRotationEuler.x = glm::radians(rotation.x);
							if ((rotationAxes & ImGuiEx::VectorAxis::Y) != ImGuiEx::VectorAxis::None)
								newRotationEuler.y = glm::radians(rotation.y);
							if ((rotationAxes & ImGuiEx::VectorAxis::Z) != ImGuiEx::VectorAxis::None)
								newRotationEuler.z = glm::radians(rotation.z);
							
							component.SetRotationEuler(newRotationEuler);
							Utils::ReorientAnimation(entity, oldRotation, component.GetRotation());

							if ((scaleAxes & ImGuiEx::VectorAxis::X) != ImGuiEx::VectorAxis::None)
								component.Scale.x = scale.x;
							if ((scaleAxes & ImGuiEx::VectorAxis::Y) != ImGuiEx::VectorAxis::None)
								component.Scale.y = scale.y;
							if ((scaleAxes & ImGuiEx::VectorAxis::Z) != ImGuiEx::VectorAxis::None)
								component.Scale.z = scale.z;
						}
					}
					else
					{
						glm::vec3 translationDiff = translation - oldTranslation;
						glm::vec3 rotationDiff = rotation - oldRotation;
						glm::vec3 scaleDiff = scale - oldScale;

						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<TransformComponent>();

							component.Translation += translationDiff;
							glm::vec3 componentRotation = component.GetRotationEuler();
							componentRotation += glm::radians(rotationDiff);
							component.SetRotationEuler(componentRotation);
							component.Scale += scaleDiff;
						}
					}
				}
			}
			else
			{
				Entity entity = m_Context->GetEntityWithUUID(entities[0]);
				auto& component = entity.GetComponent<TransformComponent>();

				ImGui::TableNextRow();
				DrawVec3Control("Translation", component.Translation, translationManuallyEdited);

				ImGui::TableNextRow();
				glm::vec3 rotation = glm::degrees(component.GetRotationEuler());
				if (DrawVec3Control("Rotation", rotation, rotationManuallyEdited))
				{
					glm::quat oldRotation = component.GetRotation();
					component.SetRotationEuler(glm::radians(rotation));
					Utils::ReorientAnimation(entity, oldRotation, component.GetRotation());
				}

				ImGui::TableNextRow();
				DrawVec3Control("Scale", component.Scale, scaleManuallyEdited, 1.0f);
			}

			ImGui::EndTable();

			ImGuiEx::ShiftCursorY(-8.0f);
			ImGuiEx::Draw::Underline();

			ImGuiEx::ShiftCursorY(18.0f);
		}, EditorResources::TransformIcon);

		DrawComponent<MeshComponent>("Mesh", [&](MeshComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			AssetHandle meshHandle = firstComponent.Mesh;
			auto mesh = AssetManager::GetAsset<Mesh>(meshHandle);
			auto meshSource = mesh ? AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()) : nullptr;
			ImGuiEx::BeginPropertyGrid();
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<AssetHandle, MeshComponent>([](const MeshComponent& other) { return other.Mesh; }));
			ImGuiEx::PropertyAssetReferenceError error;
			if (ImGuiEx::PropertyAssetReferenceWithConversion<Mesh, MeshSource>("Mesh", meshHandle,
				[=](Ref<MeshSource> meshAsset)
			{
				if (m_MeshAssetConvertCallback && !isMultiEdit)
					m_MeshAssetConvertCallback(m_Context->GetEntityWithUUID(entities[0]), meshAsset);
			},"", & error))
			{
				mesh = AssetManager::GetAsset<Mesh>(meshHandle);
				meshSource = mesh ? AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()) : nullptr;
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& mc = entity.GetComponent<MeshComponent>();
					mc.Mesh = meshHandle;
					m_Context->RebuildMeshEntityHierarchy(entity);

					//// TODO(Yan): maybe prompt for this, this isn't always expected behaviour
					//if (entity.HasComponent<MeshColliderComponent>())
					//{
					//	//CookingFactory::CookMesh(mcc.CollisionMesh);	
					//}

					// If this entity, or a direct ancestor has an AnimationComponent, then need to
					// reinstantiate the animation graph on the new mesh
					Entity entityAnimated = entity;
					while (entityAnimated)
					{
						if (entityAnimated.HasComponent<AnimationComponent>())
						{
							auto& ac = entityAnimated.GetComponent<AnimationComponent>();
							ac.BoneEntityIds.clear();
							if(auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(ac.AnimationGraphHandle); animationGraphAsset)
							{
								ac.AnimationGraph = animationGraphAsset->CreateInstance(meshHandle, ac.AnimationGraph);
								if (ac.AnimationGraph)
								{
									ac.BoneEntityIds = m_Context->FindBoneEntityIds(entity, entity, ac.AnimationGraph->GetSkeleton());
								}
							}
							break;
						}
						entityAnimated = entityAnimated.GetParent();
					}
				}
			}
			ImGui::PopItemFlag();

			if (error == ImGuiEx::PropertyAssetReferenceError::InvalidMetadata)
			{
				if (m_InvalidMetadataCallback && !isMultiEdit)
					m_InvalidMetadataCallback(m_Context->GetEntityWithUUID(entities[0]), ImGuiEx::s_PropertyAssetReferenceAssetHandle);
			}
			ImGuiEx::EndPropertyGrid();
		}, EditorResources::MeshIcon);

		DrawComponent<SubmeshComponent>("Sub Mesh", [&](SubmeshComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			AssetHandle meshHandle = firstComponent.Mesh;
			auto mesh = AssetManager::GetAsset<Mesh>(meshHandle);
			auto meshSource = mesh ? AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()) : nullptr;
			ImGuiEx::BeginPropertyGrid();
			if (meshSource)
			{
				{
					ImGuiEx::ScopedItemFlags itemFlags(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, SubmeshComponent>([](const SubmeshComponent& other) { return other.Visible; }));
					if (ImGuiEx::Property("Visible", firstComponent.Visible))
					{
						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							auto& mc = entity.GetComponent<SubmeshComponent>();
							mc.Visible = firstComponent.Visible;
						}
					}
				}
				{
					uint32_t submeshIndex = firstComponent.SubmeshIndex;
					ImGuiEx::ScopedItemFlags itemFlags(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<uint32_t, SubmeshComponent>([](const SubmeshComponent& other) { return other.SubmeshIndex; }));
					ImGuiEx::ScopedDisable disable;
					ImGuiEx::Property("Submesh Index", submeshIndex, 0, (uint32_t)meshSource->GetSubmeshes().size() - 1);
				}
			}
			ImGuiEx::EndPropertyGrid();

			if (mesh)
				DrawMaterialTable<SubmeshComponent>(this, entities, mesh->GetMaterials(), firstComponent.MaterialTable);
		}, EditorResources::MeshIcon);

		DrawComponent<StaticMeshComponent>("Static Mesh", [&](StaticMeshComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			AssetHandle meshHandle = firstComponent.StaticMesh;
			auto mesh = AssetManager::GetAsset<StaticMesh>(firstComponent.StaticMesh);

			ImGuiEx::BeginPropertyGrid();
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<bool, StaticMeshComponent>([](const StaticMeshComponent& other) { return other.Visible; }));
			if (ImGuiEx::Property("Visible", firstComponent.Visible))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& mc = entity.GetComponent<StaticMeshComponent>();
					mc.Visible = firstComponent.Visible;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<AssetHandle, StaticMeshComponent>([](const StaticMeshComponent& other) { return other.StaticMesh; }));
			ImGuiEx::PropertyAssetReferenceError error;
			if (ImGuiEx::PropertyAssetReferenceWithConversion<StaticMesh, MeshSource>("Static Mesh", meshHandle,
				[=](Ref<MeshSource> meshAsset)
			{
				if (m_MeshAssetConvertCallback && !isMultiEdit)
					m_MeshAssetConvertCallback(m_Context->GetEntityWithUUID(entities[0]), meshAsset);
			}, "", & error))
			{
				mesh = AssetManager::GetAsset<StaticMesh>(meshHandle);

				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& mc = entity.GetComponent<StaticMeshComponent>();
					mc.StaticMesh = meshHandle;

					// TODO(Yan): maybe prompt for this, this isn't always expected behaviour
					/*if (entity.HasComponent<MeshColliderComponent>() && mesh)
					{
						auto& mcc = entity.GetComponent<MeshColliderComponent>();
						mcc.CollisionMesh = mc.StaticMesh;
						CookingFactory::CookMesh(mcc.CollisionMesh);
					}*/
				}
			}
			ImGui::PopItemFlag();

			if (error == ImGuiEx::PropertyAssetReferenceError::InvalidMetadata)
			{
				if (m_InvalidMetadataCallback && !isMultiEdit)
					m_InvalidMetadataCallback(m_Context->GetEntityWithUUID(entities[0]), ImGuiEx::s_PropertyAssetReferenceAssetHandle);
			}

			ImGuiEx::EndPropertyGrid();

			if (mesh)
				DrawMaterialTable<StaticMeshComponent>(this, entities, mesh->GetMaterials(), firstComponent.MaterialTable);
		}, EditorResources::StaticMeshIcon);

		DrawComponent<AnimationComponent>("Animation", [&](AnimationComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<AssetHandle, AnimationComponent>([](const AnimationComponent& other) { return other.AnimationGraphHandle; }));

			ImGuiEx::PropertyAssetReferenceError error;

			// draw animation graph reference in error color if the animation controller does not look relevant to this entity
			// (e.g. this entity has no bone entities that match the skeleton that is animated by the animation controller)
			ImGuiEx::PropertyAssetReferenceSettings settings;
			if (firstComponent.BoneEntityIds.size() == 0)
				settings.ButtonLabelColor = ImGui::ColorConvertU32ToFloat4(Colors::Theme::textError);

			if (ImGuiEx::PropertyAssetReference<AnimationGraphAsset>("Animation Graph", firstComponent.AnimationGraphHandle, "", &error, settings))
			{
				auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(firstComponent.AnimationGraphHandle);
				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& anim = entity.GetComponent<AnimationComponent>();
					anim.AnimationGraphHandle = firstComponent.AnimationGraphHandle;
					if (animationGraphAsset)
					{
						// try to instantiate on whatever mesh is attached to this entity,
						// otherwise fall back to the animation graph's original mesh.
						auto meshHandle = m_Context->FindMesh(entity);
						if (!meshHandle)
						{
							meshHandle = animationGraphAsset->GetMeshHandle();
						}
						anim.AnimationGraph = animationGraphAsset->CreateInstance(meshHandle, anim.AnimationGraph);
						if (anim.AnimationGraph)
						{
							anim.BoneEntityIds = m_Context->FindBoneEntityIds(entity, entity, anim.AnimationGraph->GetSkeleton());
						}
					}
					else
					{
						anim.AnimationGraph = nullptr;
						anim.BoneEntityIds.clear();
					}
					anim.RootBoneTransform = m_Context->FindRootBoneTransform(entity, anim.BoneEntityIds);
				}
			}

			ImGui::PopItemFlag();

			if (error == ImGuiEx::PropertyAssetReferenceError::InvalidMetadata) // TODO: error only reports invalid assets.  What about other errors, like: rig not matching animation skeleton?
			{
				if (m_InvalidMetadataCallback && !isMultiEdit)
					m_InvalidMetadataCallback(m_Context->GetEntityWithUUID(entities[0]), ImGuiEx::s_PropertyAssetReferenceAssetHandle);
			}
			if (firstComponent.AnimationGraph)
			{
				for (auto [id, value] : firstComponent.AnimationGraph->Ins)
				{
					     if (value.isFloat32()) EditGraphInput<float>(id, value, entities);
					else if (value.isInt32())   EditGraphInput<int32_t>(id, value, entities);
					else if (value.isBool())    EditGraphInput<bool>(id, value, entities);
					else if (value.isVoid())    EditGraphInput<void>(id, value, entities);
					else if (value.isObjectWithClassName(type::type_name<glm::vec3>())) EditGraphInput<glm::vec3>(id, value, entities);
					else if (value.isInt64())   EditGraphInput<int64_t>(id, value, entities);
					else if (value.isFloat64()) EditGraphInput<double>(id, value, entities);
				}
			}

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::AnimationIcon);

		DrawComponent<CameraComponent>("Camera", [&](CameraComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			// Projection Type
			const char* projTypeStrings[] = { "Perspective", "Orthographic" };
			int currentProj = (int)firstComponent.Camera.GetProjectionType();
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<int, CameraComponent>([](const CameraComponent& other) { return (int)other.Camera.GetProjectionType(); }));
			if (ImGuiEx::PropertyDropdown("Projection", projTypeStrings, 2, &currentProj))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CameraComponent>().Camera.SetProjectionType((SceneCamera::ProjectionType)currentProj);
				}
			}
			ImGui::PopItemFlag();

			// Perspective parameters
			if (firstComponent.Camera.GetProjectionType() == SceneCamera::ProjectionType::Perspective)
			{
				float verticalFOV = firstComponent.Camera.GetDegPerspectiveVerticalFOV();
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CameraComponent>([](const CameraComponent& other) { return other.Camera.GetDegPerspectiveVerticalFOV(); }));
				if (ImGuiEx::Property("Vertical FOV", verticalFOV))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<CameraComponent>().Camera.SetDegPerspectiveVerticalFOV(verticalFOV);
					}
				}
				ImGui::PopItemFlag();

				float nearClip = firstComponent.Camera.GetPerspectiveNearClip();
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CameraComponent>([](const CameraComponent& other) { return other.Camera.GetPerspectiveNearClip(); }));
				if (ImGuiEx::Property("Near Clip", nearClip))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<CameraComponent>().Camera.SetPerspectiveNearClip(nearClip);
					}
				}
				ImGui::PopItemFlag();

				float farClip = firstComponent.Camera.GetPerspectiveFarClip();
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CameraComponent>([](const CameraComponent& other) { return other.Camera.GetPerspectiveFarClip(); }));
				if (ImGuiEx::Property("Far Clip", farClip))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<CameraComponent>().Camera.SetPerspectiveFarClip(farClip);
					}
				}
				ImGui::PopItemFlag();
			}

			// Orthographic parameters
			else if (firstComponent.Camera.GetProjectionType() == SceneCamera::ProjectionType::Orthographic)
			{
				float orthoSize = firstComponent.Camera.GetOrthographicSize();
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CameraComponent>([](const CameraComponent& other) { return other.Camera.GetOrthographicSize(); }));
				if (ImGuiEx::Property("Size", orthoSize))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<CameraComponent>().Camera.SetOrthographicSize(orthoSize);
					}
				}
				ImGui::PopItemFlag();

				float nearClip = firstComponent.Camera.GetOrthographicNearClip();
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CameraComponent>([](const CameraComponent& other) { return other.Camera.GetOrthographicNearClip(); }));
				if (ImGuiEx::Property("Near Clip", nearClip))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<CameraComponent>().Camera.SetOrthographicNearClip(nearClip);
					}
				}
				ImGui::PopItemFlag();

				float farClip = firstComponent.Camera.GetOrthographicFarClip();
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CameraComponent>([](const CameraComponent& other) { return other.Camera.GetOrthographicFarClip(); }));
				if (ImGuiEx::Property("Far Clip", farClip))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<CameraComponent>().Camera.SetOrthographicFarClip(farClip);
					}
				}
				ImGui::PopItemFlag();
			}

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, CameraComponent>([](const CameraComponent& other) { return other.Primary; }));
			if (ImGuiEx::Property("Main Camera", firstComponent.Primary))
			{
				// Does this even make sense???
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CameraComponent>().Primary = firstComponent.Primary;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::CameraIcon);

		DrawComponent<TextComponent>("Text", [&](TextComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			const bool inconsistentText = IsInconsistentString<TextComponent>([](const TextComponent& other) { return other.TextString; });

			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && inconsistentText);
			if (ImGuiEx::PropertyMultiline("Text String", firstComponent.TextString))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& textComponent = entity.GetComponent<TextComponent>();
					textComponent.TextString = firstComponent.TextString;
					textComponent.TextHash = std::hash<std::string>()(textComponent.TextString);
				}
			}
			ImGui::PopItemFlag();

			{
				ImGuiEx::PropertyAssetReferenceSettings settings;
				bool customFont = firstComponent.FontHandle != Font::GetDefaultFont()->Handle;
				if (customFont)
				{
					settings.AdvanceToNextColumn = false;
					settings.WidthOffset = ImGui::GetStyle().ItemSpacing.x + 28.0f;
				}

				const bool inconsistentFont = IsInconsistentPrimitive<AssetHandle, TextComponent>([](const TextComponent& other) { return other.FontHandle; });
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && inconsistentFont);
				if (ImGuiEx::PropertyAssetReference<Font>("Font", firstComponent.FontHandle, "", nullptr, settings))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<TextComponent>().FontHandle = firstComponent.FontHandle;
					}
				}
				ImGui::PopItemFlag();

				if (customFont)
				{
					ImGui::SameLine();
					float prevItemHeight = ImGui::GetItemRectSize().y;
					if (ImGui::Button("X", { prevItemHeight, prevItemHeight }))
					{
						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							entity.GetComponent<TextComponent>().FontHandle = Font::GetDefaultFont()->Handle;
						}
					}
					ImGui::NextColumn();
				}
			}

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec4, TextComponent>([](const TextComponent& other) { return other.Color; }));
			if (ImGuiEx::PropertyColor("Color", firstComponent.Color))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<TextComponent>().Color = firstComponent.Color;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, TextComponent>([](const TextComponent& other) { return other.LineSpacing; }));
			if (ImGuiEx::Property("Line Spacing", firstComponent.LineSpacing, 0.01f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<TextComponent>().LineSpacing = firstComponent.LineSpacing;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, TextComponent>([](const TextComponent& other) { return other.Kerning; }));
			if (ImGuiEx::Property("Kerning", firstComponent.Kerning, 0.01f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<TextComponent>().Kerning = firstComponent.Kerning;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::Separator();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, TextComponent>([](const TextComponent& other) { return other.MaxWidth; }));
			if (ImGuiEx::Property("Max Width", firstComponent.MaxWidth))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<TextComponent>().MaxWidth = firstComponent.MaxWidth;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, TextComponent>([](const TextComponent& other) { return other.ScreenSpace; }));
			if (ImGuiEx::Property("Screen Space", firstComponent.ScreenSpace))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<TextComponent>().ScreenSpace = firstComponent.ScreenSpace;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<bool, TextComponent>([](const TextComponent& other) { return other.DropShadow; }));
			if (ImGuiEx::Property("Drop Shadow", firstComponent.DropShadow))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<TextComponent>().DropShadow = firstComponent.DropShadow;
				}
			}
			ImGui::PopItemFlag();

			if (firstComponent.DropShadow)
			{

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, TextComponent>([](const TextComponent& other) { return other.ShadowDistance; }));
				if (ImGuiEx::Property("Shadow Distance", firstComponent.ShadowDistance))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<TextComponent>().ShadowDistance = firstComponent.ShadowDistance;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec4, TextComponent>([](const TextComponent& other) { return other.ShadowColor; }));
				if (ImGuiEx::PropertyColor("Shadow Color", firstComponent.ShadowColor))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<TextComponent>().ShadowColor = firstComponent.ShadowColor;
					}
				}
				ImGui::PopItemFlag();
			}

			ImGuiEx::EndPropertyGrid();

		}, EditorResources::TextIcon);

		DrawComponent<DirectionalLightComponent>("Directional Light", [&](DirectionalLightComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec3, DirectionalLightComponent>([](const DirectionalLightComponent& other) { return other.Radiance; }));
			if (ImGuiEx::PropertyColor("Radiance", firstComponent.Radiance))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<DirectionalLightComponent>().Radiance = firstComponent.Radiance;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, DirectionalLightComponent>([](const DirectionalLightComponent& other) { return other.Intensity; }));
			if (ImGuiEx::Property("Intensity", firstComponent.Intensity, 0.1f, 0.0f, 1000.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<DirectionalLightComponent>().Intensity = firstComponent.Intensity;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, DirectionalLightComponent>([](const DirectionalLightComponent& other) { return other.CastShadows; }));
			if (ImGuiEx::Property("Cast Shadows", firstComponent.CastShadows))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<DirectionalLightComponent>().CastShadows = firstComponent.CastShadows;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, DirectionalLightComponent>([](const DirectionalLightComponent& other) { return other.SoftShadows; }));
			if (ImGuiEx::Property("Soft Shadows", firstComponent.SoftShadows))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<DirectionalLightComponent>().SoftShadows = firstComponent.SoftShadows;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, DirectionalLightComponent>([](const DirectionalLightComponent& other) { return other.LightSize; }));
			if (ImGuiEx::Property("Source Size", firstComponent.LightSize))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<DirectionalLightComponent>().LightSize = firstComponent.LightSize;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::DirectionalLightIcon);

		DrawComponent<PointLightComponent>("Point Light", [&](PointLightComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec3, PointLightComponent>([](const PointLightComponent& other) { return other.Radiance; }));
			if (ImGuiEx::PropertyColor("Radiance", firstComponent.Radiance))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<PointLightComponent>().Radiance = firstComponent.Radiance;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, PointLightComponent>([](const PointLightComponent& other) { return other.Intensity; }));
			if (ImGuiEx::Property("Intensity", firstComponent.Intensity, 0.05f, 0.0f, 500.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<PointLightComponent>().Intensity = firstComponent.Intensity;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, PointLightComponent>([](const PointLightComponent& other) { return other.Radius; }));
			if (ImGuiEx::Property("Radius", firstComponent.Radius, 0.1f, 0.0f, std::numeric_limits<float>::max()))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<PointLightComponent>().Radius = firstComponent.Radius;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, PointLightComponent>([](const PointLightComponent& other) { return other.Falloff; }));
			if (ImGuiEx::Property("Falloff", firstComponent.Falloff, 0.005f, 0.0f, 1.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<PointLightComponent>().Falloff = firstComponent.Falloff;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::PointLightIcon);

		DrawComponent<SpotLightComponent>("Spot Light", [&](SpotLightComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec3, SpotLightComponent>([](const SpotLightComponent& other) { return other.Radiance; }));
			if (ImGuiEx::PropertyColor("Radiance", firstComponent.Radiance))
			{
				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpotLightComponent>().Radiance = firstComponent.Radiance;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SpotLightComponent>([](const SpotLightComponent& other) { return other.Intensity; }));
			if (ImGuiEx::Property("Intensity", firstComponent.Intensity, 0.1f, 0.0f, 1000.0f))
			{
				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpotLightComponent>().Intensity = glm::clamp(firstComponent.Intensity, 0.0f, 1000.0f);
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SpotLightComponent>([](const SpotLightComponent& other) { return other.Angle; }));
			if (ImGuiEx::Property("Angle", firstComponent.Angle))
			{
				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpotLightComponent>().Angle = glm::clamp(firstComponent.Angle, 0.1f, 180.0f);
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<float, SpotLightComponent>([](const SpotLightComponent& other) { return other.AngleAttenuation; }));
			if (ImGuiEx::Property("Angle Attenuation", firstComponent.AngleAttenuation, 0.01f, 0.0f, std::numeric_limits<float>::max()))
			{
				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpotLightComponent>().AngleAttenuation = glm::max(firstComponent.AngleAttenuation, 0.0f);
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SpotLightComponent>([](const SpotLightComponent& other) { return other.Falloff; }));
			if (ImGuiEx::Property("Falloff", firstComponent.Falloff, 0.01f, 0.0f, 1.0f))
			{
				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpotLightComponent>().Falloff = glm::clamp(firstComponent.Falloff, 0.0f, 1.0f);
				}
			}
			ImGui::PopItemFlag();
		
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SpotLightComponent>([](const SpotLightComponent& other) { return other.Range; }));
			if (ImGuiEx::Property("Range", firstComponent.Range, 0.1f, 0.0f, std::numeric_limits<float>::max()))
			{
				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpotLightComponent>().Range = glm::max(firstComponent.Range, 0.0f);
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, SpotLightComponent>([](const SpotLightComponent& other) { return other.CastsShadows; }));
			if (ImGuiEx::Property("Cast Shadows", firstComponent.CastsShadows))
			{
				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpotLightComponent>().CastsShadows = firstComponent.CastsShadows;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, SpotLightComponent>([](const SpotLightComponent& other) { return other.SoftShadows; }));
			if (ImGuiEx::Property("Soft Shadows", firstComponent.SoftShadows))
			{
				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpotLightComponent>().SoftShadows = firstComponent.SoftShadows;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::SpotLightIcon);

		DrawComponent<SkyLightComponent>("Sky Light", [&](SkyLightComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<AssetHandle, SkyLightComponent>([](const SkyLightComponent& other) { return other.SceneEnvironment; }));
			if (ImGuiEx::PropertyAssetReference<Environment>("Environment Map", firstComponent.SceneEnvironment))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& slc = entity.GetComponent<SkyLightComponent>();
					slc.SceneEnvironment = firstComponent.SceneEnvironment;
					slc.DynamicSky = !firstComponent.SceneEnvironment;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SkyLightComponent>([](const SkyLightComponent& other) { return other.Intensity; }));
			if (ImGuiEx::Property("Intensity", firstComponent.Intensity, 0.01f, 0.0f, 5.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SkyLightComponent>().Intensity = firstComponent.Intensity;
				}
			}
			ImGui::PopItemFlag();

			if (AssetManager::IsAssetHandleValid(firstComponent.SceneEnvironment))
			{
				Ref<Environment> environment = AssetManager::GetAssetAsync<Environment>(firstComponent.SceneEnvironment);
				bool lodChanged = false;
				if (environment && environment->RadianceMap)
				{
					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<uint32_t, SkyLightComponent>([](const SkyLightComponent& other)
					{
						Ref<Environment> otherEnv = AssetManager::GetAssetAsync<Environment>(other.SceneEnvironment);
						return otherEnv->RadianceMap->GetMipLevelCount();
					}));

					lodChanged = ImGuiEx::PropertySlider("Lod", firstComponent.Lod, 0.0f, static_cast<float>(environment->RadianceMap->GetMipLevelCount()));
					ImGui::PopItemFlag();
				}
				else
				{
					ImGuiEx::BeginDisabled();
					ImGuiEx::PropertySlider("Lod", firstComponent.Lod, 0.0f, 10.0f);
					ImGuiEx::EndDisabled();
				}
			}

			ImGui::Separator();

			const bool isInconsistentDynamicSky = IsInconsistentPrimitive<bool, SkyLightComponent>([](const SkyLightComponent& other) { return other.DynamicSky; });
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && isInconsistentDynamicSky);
			if (ImGuiEx::Property("Dynamic Sky", firstComponent.DynamicSky))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& slc = entity.GetComponent<SkyLightComponent>();
					slc.DynamicSky = firstComponent.DynamicSky;
					if (slc.DynamicSky)
						slc.SceneEnvironment = 0;
				}
			}
			ImGui::PopItemFlag();

			if (!isInconsistentDynamicSky || !isMultiEdit)
			{
				bool changed = false;

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SkyLightComponent>([](const SkyLightComponent& other) { return other.TurbidityAzimuthInclination.x; }));
				if (ImGuiEx::Property("Turbidity", firstComponent.TurbidityAzimuthInclination.x, 0.01f, 1.8f, std::numeric_limits<float>::max()))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<SkyLightComponent>().TurbidityAzimuthInclination.x = firstComponent.TurbidityAzimuthInclination.x;
					}

					changed = true;
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SkyLightComponent>([](const SkyLightComponent& other) { return other.TurbidityAzimuthInclination.y; }));
				if (ImGuiEx::Property("Azimuth", firstComponent.TurbidityAzimuthInclination.y, 0.01f))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<SkyLightComponent>().TurbidityAzimuthInclination.y = firstComponent.TurbidityAzimuthInclination.y;
					}

					changed = true;
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SkyLightComponent>([](const SkyLightComponent& other) { return other.TurbidityAzimuthInclination.z; }));
				if (ImGuiEx::Property("Inclination", firstComponent.TurbidityAzimuthInclination.z, 0.01f))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<SkyLightComponent>().TurbidityAzimuthInclination.z = firstComponent.TurbidityAzimuthInclination.z;
					}

					changed = true;
				}
				ImGui::PopItemFlag();

				if (changed)
				{
					if (auto env = AssetManager::GetMemoryAsset(firstComponent.SceneEnvironment).As<Environment>(); env)
					{
						Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(firstComponent.TurbidityAzimuthInclination.x, firstComponent.TurbidityAzimuthInclination.y, firstComponent.TurbidityAzimuthInclination.z);
						env->RadianceMap = preethamEnv;
						env->IrradianceMap = preethamEnv;
					}
					else
					{
						Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(firstComponent.TurbidityAzimuthInclination.x, firstComponent.TurbidityAzimuthInclination.y, firstComponent.TurbidityAzimuthInclination.z);
						firstComponent.SceneEnvironment = AssetManager::AddMemoryOnlyAsset(Ref<Environment>::Create(preethamEnv, preethamEnv));
					}

					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<SkyLightComponent>().SceneEnvironment = firstComponent.SceneEnvironment;
					}
				}
			}
			ImGuiEx::EndPropertyGrid();
		}, EditorResources::SkyLightIcon);

		DrawComponent<ScriptComponent>("Script", [=](ScriptComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit) mutable
		{
			ImGuiEx::BeginPropertyGrid();

			const bool inconsistentScriptClass = IsInconsistentPrimitive<UUID, ScriptComponent>([](const ScriptComponent& other) { return other.ScriptID; });
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && inconsistentScriptClass);
			auto& scriptEngine = ScriptEngine::GetMutable();

			EntityDomain entityDomain = m_Context->GetEntityWithUUID(entities[0]).Domain();
			
			bool isError = !scriptEngine.IsValidScript(entityDomain, firstComponent.ScriptID);
			const ImGuiEx::PropertyAssetReferenceSettings c_AssetRefSettings = { true, false, 0.0f, (isError && !inconsistentScriptClass) ? ImVec4(0.9f, 0.2f, 0.2f, 1.0f) : ImGui::ColorConvertU32ToFloat4(Colors::Theme::text), ImGui::ColorConvertU32ToFloat4(Colors::Theme::textError), true };

			auto oldScriptID = firstComponent.ScriptID;

			if (ImGuiEx::PropertyScriptReference("Script Class", firstComponent.ScriptID, entityDomain, c_AssetRefSettings))
			{
				isError = !scriptEngine.IsValidScript(entityDomain, firstComponent.ScriptID);

				for (auto entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& sc = entity.GetComponent<ScriptComponent>();
					sc.ScriptID = firstComponent.ScriptID;

					if (isError)
					{
						bool wasCleared = sc.ScriptID == 0;
						if (wasCleared)
							sc.ScriptID = oldScriptID;

						if (oldScriptID)
							m_Context->GetScriptStorage().ShutdownEntityStorage(sc.ScriptID, entity.GetUUID());

						if (wasCleared)
							sc.ScriptID = 0;
					}
					else
					{
						m_Context->GetScriptStorage().InitializeEntityStorage(sc.ScriptID, entity.GetUUID());
					}
				}
			}

			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();

			auto& scriptStorage = m_Context->GetScriptStorage();

			// NOTE(Peter): Editing fields doesn't really work if there's inconsistencies with the script classes...
			if (!isError && !inconsistentScriptClass && scriptStorage.EntityStorage.contains(firstEntity.GetUUID()))
			{
				ImGuiEx::BeginPropertyGrid();

				auto& entityStorage = scriptStorage.EntityStorage.at(firstEntity.GetUUID());

				for (auto& [fieldID, fieldStorage] : entityStorage.Fields)
				{
					if (fieldStorage.IsArray())
					{
						if (ImGuiEx::DrawFieldArray(m_Context, fieldStorage.GetName(), fieldStorage))
						{
							/*for (auto entityID : entities)
							{
								Entity entity = m_Context->GetEntityWithUUID(entityID);
								const auto& sc = entity.GetComponent<ScriptComponent>();
								storage->CopyData(firstComponent.ManagedInstance, sc.ManagedInstance);
							}*/
						}
					}
					else
					{
						if (ImGuiEx::DrawFieldValue(m_Context, fieldStorage.GetName(), fieldStorage))
						{
							/*for (auto entityID : entities)
							{
								Entity entity = m_Context->GetEntityWithUUID(entityID);
								const auto& sc = entity.GetComponent<ScriptComponent>();
								storage->CopyData(firstComponent.ManagedInstance, sc.ManagedInstance);
							}*/
						}
					}
				}

				ImGuiEx::EndPropertyGrid();
			}

		}, EditorResources::ScriptIcon);

		DrawComponent<SpriteRendererComponent>("Sprite Renderer", [&](SpriteRendererComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();
			
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec4, SpriteRendererComponent>([](const SpriteRendererComponent& other) { return other.Color; }));
			if (ImGuiEx::PropertyColor("Color", firstComponent.Color))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpriteRendererComponent>().Color = firstComponent.Color;
				}
			}
			ImGui::PopItemFlag();
			
			{
				ImGuiEx::PropertyAssetReferenceSettings settings;
				bool textureSet = firstComponent.Texture != 0;
				if (textureSet)
				{
					settings.AdvanceToNextColumn = false;
					settings.WidthOffset = ImGui::GetStyle().ItemSpacing.x + 28.0f;
				}
				
				const bool inconsistentTexture = IsInconsistentPrimitive<AssetHandle, SpriteRendererComponent>([](const SpriteRendererComponent& other) { return other.Texture; });
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && inconsistentTexture);
				if (ImGuiEx::PropertyAssetReference<Texture2D>("Texture", firstComponent.Texture, "", nullptr, settings))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<SpriteRendererComponent>().Texture = firstComponent.Texture;
					}
				}
				ImGui::PopItemFlag();
				
				if (textureSet)
				{
					ImGui::SameLine();
					float prevItemHeight = ImGui::GetItemRectSize().y;
					if (ImGui::Button("X", { prevItemHeight, prevItemHeight }))
					{
						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							entity.GetComponent<SpriteRendererComponent>().Texture = 0;
						}
					}
					ImGui::NextColumn();
				}
			}
			
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SpriteRendererComponent>([](const SpriteRendererComponent& other) { return other.TilingFactor; }));
			if (ImGuiEx::Property("Tiling Factor", firstComponent.TilingFactor))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpriteRendererComponent>().TilingFactor = firstComponent.TilingFactor;
				}
			}
			ImGui::PopItemFlag();
			
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec2, SpriteRendererComponent>([](const SpriteRendererComponent& other) { return other.UVStart; }));
			if (ImGuiEx::Property("UV Start", firstComponent.UVStart))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpriteRendererComponent>().UVStart = firstComponent.UVStart;
				}
			}
			ImGui::PopItemFlag();
			
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec2, SpriteRendererComponent>([](const SpriteRendererComponent& other) { return other.UVEnd; }));
			if (ImGuiEx::Property("UV End", firstComponent.UVEnd))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpriteRendererComponent>().UVEnd = firstComponent.UVEnd;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, SpriteRendererComponent>([](const SpriteRendererComponent& other) { return other.ScreenSpace; }));
			if (ImGuiEx::Property("Screen Space", firstComponent.ScreenSpace))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SpriteRendererComponent>().ScreenSpace = firstComponent.ScreenSpace;
				}
			}
			ImGui::PopItemFlag();
			
			ImGuiEx::EndPropertyGrid();
			}, EditorResources::SpriteIcon);

		DrawComponent<RigidBody2DComponent>("Rigidbody 2D", [&](RigidBody2DComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			// Rigidbody2D Type
			const char* rb2dTypeStrings[] = { "Static", "Dynamic", "Kinematic" };
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<int, RigidBody2DComponent>([](const RigidBody2DComponent& other) { return (int)other.BodyType; }));
			if (ImGuiEx::PropertyDropdown("Type", rb2dTypeStrings, 3, (int*)&firstComponent.BodyType))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<RigidBody2DComponent>().BodyType = firstComponent.BodyType;
				}
			}
			ImGui::PopItemFlag();

			if (firstComponent.BodyType == RigidBody2DComponent::Type::Dynamic)
			{
				ImGuiEx::BeginPropertyGrid();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, RigidBody2DComponent>([](const RigidBody2DComponent& other) { return other.FixedRotation; }));
				if (ImGuiEx::Property("Fixed Rotation", firstComponent.FixedRotation))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBody2DComponent>().FixedRotation = firstComponent.FixedRotation;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, RigidBody2DComponent>([](const RigidBody2DComponent& other) { return other.Mass; }));
				if (ImGuiEx::Property("Mass", firstComponent.Mass))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBody2DComponent>().Mass = firstComponent.Mass;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, RigidBody2DComponent>([](const RigidBody2DComponent& other) { return other.LinearDrag; }));
				if (ImGuiEx::Property("Linear Drag", firstComponent.LinearDrag))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBody2DComponent>().LinearDrag = firstComponent.LinearDrag;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, RigidBody2DComponent>([](const RigidBody2DComponent& other) { return other.AngularDrag; }));
				if (ImGuiEx::Property("Angular Drag", firstComponent.AngularDrag))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBody2DComponent>().AngularDrag = firstComponent.AngularDrag;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, RigidBody2DComponent>([](const RigidBody2DComponent& other) { return other.GravityScale; }));
				if (ImGuiEx::Property("Gravity Scale", firstComponent.GravityScale))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBody2DComponent>().GravityScale = firstComponent.GravityScale;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, RigidBody2DComponent>([](const RigidBody2DComponent& other) { return other.IsBullet; }));
				if (ImGuiEx::Property("Is Bullet", firstComponent.IsBullet))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBody2DComponent>().IsBullet = firstComponent.IsBullet;
					}
				}
				ImGui::PopItemFlag();

				ImGuiEx::EndPropertyGrid();
			}

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::RigidBody2DIcon);

		DrawComponent<BoxCollider2DComponent>("Box Collider 2D", [&](BoxCollider2DComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec2, BoxCollider2DComponent>([](const BoxCollider2DComponent& other) { return other.Offset; }));
			if (ImGuiEx::Property("Offset", firstComponent.Offset))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<BoxCollider2DComponent>().Offset = firstComponent.Offset;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec2, BoxCollider2DComponent>([](const BoxCollider2DComponent& other) { return other.Size; }));
			if (ImGuiEx::Property("Size", firstComponent.Size))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<BoxCollider2DComponent>().Size = firstComponent.Size;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, BoxCollider2DComponent>([](const BoxCollider2DComponent& other) { return other.Density; }));
			if (ImGuiEx::Property("Density", firstComponent.Density))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<BoxCollider2DComponent>().Density = firstComponent.Density;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, BoxCollider2DComponent>([](const BoxCollider2DComponent& other) { return other.Friction; }));
			if (ImGuiEx::Property("Friction", firstComponent.Friction))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<BoxCollider2DComponent>().Friction = firstComponent.Friction;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::BoxCollider2DIcon);

		DrawComponent<CircleCollider2DComponent>("Circle Collider 2D", [&](CircleCollider2DComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec2, CircleCollider2DComponent>([](const CircleCollider2DComponent& other) { return other.Offset; }));
			if (ImGuiEx::Property("Offset", firstComponent.Offset))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CircleCollider2DComponent>().Offset = firstComponent.Offset;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CircleCollider2DComponent>([](const CircleCollider2DComponent& other) { return other.Radius; }));
			if (ImGuiEx::Property("Radius", firstComponent.Radius))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CircleCollider2DComponent>().Radius = firstComponent.Radius;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CircleCollider2DComponent>([](const CircleCollider2DComponent& other) { return other.Density; }));
			if (ImGuiEx::Property("Density", firstComponent.Density))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CircleCollider2DComponent>().Density = firstComponent.Density;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CircleCollider2DComponent>([](const CircleCollider2DComponent& other) { return other.Friction; }));
			if (ImGuiEx::Property("Friction", firstComponent.Friction))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CircleCollider2DComponent>().Friction = firstComponent.Friction;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::CircleCollider2DIcon);

		DrawComponent<RigidBodyComponent>("RigidBody", [&](RigidBodyComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			static const char* s_RigidBodyTypeNames[] = { "Static", "Dynamic", "Kinematic"};

			if (!PhysicsLayerManager::IsLayerValid(firstComponent.LayerID))
			{
				for (auto& entityID : entityIDs)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<RigidBodyComponent>().LayerID = 0;

					if (m_Context->IsPlaying())
					{
						auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
						actor->SetCollisionLayer(firstComponent.LayerID);
					}
				}
			}

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<EBodyType, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.BodyType; }));
			if (ImGuiEx::PropertyDropdown<EBodyType, uint8_t>("Type", s_RigidBodyTypeNames, 3, firstComponent.BodyType))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& rigidBodyComponent = entity.GetComponent<RigidBodyComponent>();
					rigidBodyComponent.BodyType = firstComponent.BodyType;

					if (m_Context->IsPlaying() && rigidBodyComponent.EnableDynamicTypeChange)
						m_Context->GetPhysicsScene()->SetBodyType(entity, firstComponent.BodyType);
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.EnableDynamicTypeChange; }));
			if (ImGuiEx::Property("Enable Dynamic Type Change", firstComponent.EnableDynamicTypeChange, "Set to True if you want to change a static entity to dynamic during runtime."))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<RigidBodyComponent>().EnableDynamicTypeChange = firstComponent.EnableDynamicTypeChange;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<bool, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.IsTrigger; }));
			if (ImGuiEx::Property("Is Trigger", firstComponent.IsTrigger, "A trigger body will detect when another body collides with it, but won't repel the other body, allowing it to act as a collision \"sensor\"."))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<RigidBodyComponent>().IsTrigger = firstComponent.IsTrigger;
				}
			}
			ImGui::PopItemFlag();

			const auto& layerNames = PhysicsLayerManager::GetLayerNames();
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, entityIDs.size() > 1 && IsInconsistentPrimitive<int, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.LayerID; }));
			ImGui::PushItemWidth(125.0f);
			uint32_t oldLayer = firstComponent.LayerID;
			if (ImGuiEx::PropertyDropdown("Layer", layerNames, (int32_t)layerNames.size(), (int*)&firstComponent.LayerID))
			{
				for (auto& entityID : entityIDs)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<RigidBodyComponent>().LayerID = firstComponent.LayerID;

					if (m_Context->IsPlaying())
					{
						auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
						actor->SetCollisionLayer(firstComponent.LayerID);
					}
				}
			}
			ImGui::PopItemWidth();
			ImGui::PopItemFlag();

			if (firstComponent.BodyType == EBodyType::Static)
				ImGuiEx::EndPropertyGrid();

			if (firstComponent.BodyType != EBodyType::Static)
			{
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.Mass; }));
				if (ImGuiEx::Property("Mass", firstComponent.Mass, 0.1f, 1.0f, 100000.0f, "Mass in Kilograms (e.g 1000 for a 1m^3 cube)"))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBodyComponent>().Mass = firstComponent.Mass;

						if (m_Context->IsPlaying())
						{
							auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
							actor->SetMass(firstComponent.Mass);
						}
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.LinearDrag; }));
				if (ImGuiEx::Property("Linear Drag", firstComponent.LinearDrag))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBodyComponent>().LinearDrag = firstComponent.LinearDrag;

						if (m_Context->IsPlaying())
						{
							auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
							actor->SetLinearDrag(firstComponent.LinearDrag);
						}
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.AngularDrag; }));
				if (ImGuiEx::Property("Angular Drag", firstComponent.AngularDrag))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBodyComponent>().AngularDrag = firstComponent.AngularDrag;

						if (m_Context->IsPlaying())
						{
							auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
							actor->SetAngularDrag(firstComponent.AngularDrag);
						}
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.DisableGravity; }));
				if (ImGuiEx::Property("Disable Gravity", firstComponent.DisableGravity, "If checked this body won't be affected by gravity"))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBodyComponent>().DisableGravity = firstComponent.DisableGravity;

						if (m_Context->IsPlaying())
						{
							auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
							actor->SetGravityEnabled(!firstComponent.DisableGravity);
						}
					}
				}
				ImGui::PopItemFlag();

				static const char* s_CollisionDetectionNames[] = { "Discrete", "Continuous", "Continuous Speculative" };
				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<int, RigidBodyComponent>([](const RigidBodyComponent& other) { return (int)other.CollisionDetection; }));
				if (ImGuiEx::PropertyDropdown("Collision Detection", s_CollisionDetectionNames, 3, firstComponent.CollisionDetection))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBodyComponent>().CollisionDetection = firstComponent.CollisionDetection;

						if (m_Context->IsPlaying())
						{
							auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
							actor->SetCollisionDetectionMode(firstComponent.CollisionDetection);
						}
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<glm::vec3, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.InitialLinearVelocity; }));
				if (ImGuiEx::Property("Initial Linear Velocity", firstComponent.InitialLinearVelocity))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBodyComponent>().InitialLinearVelocity = firstComponent.InitialLinearVelocity;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<glm::vec3, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.InitialAngularVelocity; }));
				if (ImGuiEx::Property("Initial Angular Velocity", firstComponent.InitialAngularVelocity))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBodyComponent>().InitialAngularVelocity = firstComponent.InitialAngularVelocity;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<float, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.MaxLinearVelocity; }));
				if (ImGuiEx::Property("Max Linear Velocity", firstComponent.MaxLinearVelocity))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBodyComponent>().MaxLinearVelocity = firstComponent.MaxLinearVelocity;
					}
				}
				ImGui::PopItemFlag();

				ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, RigidBodyComponent>([](const RigidBodyComponent& other) { return other.MaxAngularVelocity; }));
				if (ImGuiEx::Property("Max Angular Velocity", firstComponent.MaxAngularVelocity))
				{
					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<RigidBodyComponent>().MaxAngularVelocity = firstComponent.MaxAngularVelocity;
					}
				}
				ImGui::PopItemFlag();

				ImGuiEx::EndPropertyGrid();

				if (ImGuiEx::BeginTreeNode("Constraints", false))
				{
					ImGuiEx::BeginPropertyGrid();

					EActorAxis lockedAxes;

					if (m_Context->IsPlaying())
					{
						auto physicsBody = m_Context->GetPhysicsScene()->GetBody(firstEntity);
						lockedAxes = physicsBody->GetLockedAxes();
					}
					else
					{
						lockedAxes = firstComponent.LockedAxes;
					}

					bool translationX = (lockedAxes & EActorAxis::TranslationX) != EActorAxis::None;
					bool translationY = (lockedAxes & EActorAxis::TranslationY) != EActorAxis::None;
					bool translationZ = (lockedAxes & EActorAxis::TranslationZ) != EActorAxis::None;
					bool rotationX = (lockedAxes & EActorAxis::RotationX) != EActorAxis::None;
					bool rotationY = (lockedAxes & EActorAxis::RotationY) != EActorAxis::None;
					bool rotationZ = (lockedAxes & EActorAxis::RotationZ) != EActorAxis::None;

					ImGuiEx::BeginCheckboxGroup("Freeze Position");
					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<EActorAxis, RigidBodyComponent>([](const RigidBodyComponent& other)
					{
						return other.LockedAxes & EActorAxis::TranslationX;
					}));

					if (ImGuiEx::PropertyCheckboxGroup("X", translationX))
					{
						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<RigidBodyComponent>();

							if (translationX)
								component.LockedAxes |= EActorAxis::TranslationX;
							else
								component.LockedAxes &= ~EActorAxis::TranslationX;

							if (m_Context->IsPlaying())
							{
								auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
								actor->SetAxisLock(EActorAxis::Translation, translationX, true);
							}
						}
					}
					ImGui::PopItemFlag();

					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<EActorAxis, RigidBodyComponent>([](const RigidBodyComponent& other)
					{
						return other.LockedAxes & EActorAxis::TranslationY;
					}));
					if (ImGuiEx::PropertyCheckboxGroup("Y", translationY))
					{
						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<RigidBodyComponent>();

							if (translationY)
								component.LockedAxes |= EActorAxis::TranslationY;
							else
								component.LockedAxes &= ~EActorAxis::TranslationY;

							if (m_Context->IsPlaying())
							{
								auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
								actor->SetAxisLock(EActorAxis::TranslationY, translationY, true);
							}
						}
					}
					ImGui::PopItemFlag();

					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<EActorAxis, RigidBodyComponent>([](const RigidBodyComponent& other)
					{
						return other.LockedAxes & EActorAxis::TranslationZ;
					}));
					if (ImGuiEx::PropertyCheckboxGroup("Z", translationZ))
					{
						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<RigidBodyComponent>();

							if (translationZ)
								component.LockedAxes |= EActorAxis::TranslationZ;
							else
								component.LockedAxes &= ~EActorAxis::TranslationZ;

							if (m_Context->IsPlaying())
							{
								auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
								actor->SetAxisLock(EActorAxis::TranslationZ, translationZ, true);
							}
						}
					}
					ImGui::PopItemFlag();
					ImGuiEx::EndCheckboxGroup();

					ImGuiEx::BeginCheckboxGroup("Freeze Rotation");
					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<EActorAxis, RigidBodyComponent>([](const RigidBodyComponent& other)
					{
						return other.LockedAxes & EActorAxis::RotationX;
					}));
					if (ImGuiEx::PropertyCheckboxGroup("X", rotationX))
					{
						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<RigidBodyComponent>();

							if (rotationX)
								component.LockedAxes |= EActorAxis::RotationX;
							else
								component.LockedAxes &= ~EActorAxis::RotationX;

							if (m_Context->IsPlaying())
							{
								auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
								actor->SetAxisLock(EActorAxis::RotationX, rotationX, true);
							}
						}
					}
					ImGui::PopItemFlag();

					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<EActorAxis, RigidBodyComponent>([](const RigidBodyComponent& other)
					{
						return other.LockedAxes & EActorAxis::RotationY;
					}));
					if (ImGuiEx::PropertyCheckboxGroup("Y", rotationY))
					{
						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<RigidBodyComponent>();

							if (rotationY)
								component.LockedAxes |= EActorAxis::RotationY;
							else
								component.LockedAxes &= ~EActorAxis::RotationY;

							if (m_Context->IsPlaying())
							{
								auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
								actor->SetAxisLock(EActorAxis::RotationY, rotationY, true);
							}
						}
					}
					ImGui::PopItemFlag();

					ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<EActorAxis, RigidBodyComponent>([](const RigidBodyComponent& other)
					{
						return other.LockedAxes & EActorAxis::RotationZ;
					}));

					if (ImGuiEx::PropertyCheckboxGroup("Z", rotationZ))
					{
						for (auto& entityID : entities)
						{
							Entity entity = m_Context->GetEntityWithUUID(entityID);
							auto& component = entity.GetComponent<RigidBodyComponent>();

							if (rotationZ)
								component.LockedAxes |= EActorAxis::RotationZ;
							else
								component.LockedAxes &= ~EActorAxis::RotationZ;

							if (m_Context->IsPlaying())
							{
								auto actor = m_Context->GetPhysicsScene()->GetBody(entity);
								actor->SetAxisLock(EActorAxis::RotationZ, rotationZ, true);
							}
						}
					}
					ImGui::PopItemFlag();
					ImGuiEx::EndCheckboxGroup();

					ImGuiEx::EndPropertyGrid();
					ImGuiEx::EndTreeNode();
					ImGuiEx::ShiftCursorY(-18.0f);
				}
			}

		}, EditorResources::RigidBodyIcon);

		DrawComponent<CharacterControllerComponent>("Character Controller", [&](CharacterControllerComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			// Layer has been removed, set to Default layer
			if (!PhysicsLayerManager::IsLayerValid(firstComponent.LayerID))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CharacterControllerComponent>().LayerID = 0;
				}
			}

			int layerCount = PhysicsLayerManager::GetLayerCount();
			const auto& layerNames = PhysicsLayerManager::GetLayerNames();
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<int, CharacterControllerComponent>([](const CharacterControllerComponent& other) { return other.LayerID; }));
			uint32_t oldLayer = firstComponent.LayerID;
			if (ImGuiEx::PropertyDropdown("Layer", layerNames, layerCount, (int*)&firstComponent.LayerID))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CharacterControllerComponent>().LayerID = firstComponent.LayerID;
				}
			}
			ImGui::PopItemFlag();

			auto physicsScene = m_Context->GetPhysicsScene();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, CharacterControllerComponent>([](const CharacterControllerComponent& other) { return other.DisableGravity; }));
			if (ImGuiEx::Property("Disable Gravity", firstComponent.DisableGravity))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CharacterControllerComponent>().DisableGravity = firstComponent.DisableGravity;

					if (m_Context->IsPlaying())
					{
						auto controller = m_Context->GetPhysicsScene()->GetCharacterController(entity);
						if (controller)
							controller->SetGravityEnabled(!firstComponent.DisableGravity);
					}
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<bool, CharacterControllerComponent>([](const CharacterControllerComponent& other) { return other.ControlMovementInAir; }));
			if (ImGuiEx::Property("Control Movement In Air", firstComponent.ControlMovementInAir))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CharacterControllerComponent>().ControlMovementInAir = firstComponent.ControlMovementInAir;

					if (m_Context->IsPlaying())
					{
						auto controller = m_Context->GetPhysicsScene()->GetCharacterController(entity);
						if (controller)
							controller->SetControlMovementInAir(!firstComponent.ControlMovementInAir);
					}
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<bool, CharacterControllerComponent>([](const CharacterControllerComponent& other) { return other.ControlRotationInAir; }));
			if (ImGuiEx::Property("Control Rotation In Air", firstComponent.ControlRotationInAir))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CharacterControllerComponent>().ControlRotationInAir = firstComponent.ControlRotationInAir;

					if (m_Context->IsPlaying())
					{
						auto controller = m_Context->GetPhysicsScene()->GetCharacterController(entity);
						if (controller)
							controller->SetControlRotationInAir(!firstComponent.ControlRotationInAir);
					}
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CharacterControllerComponent>([](const CharacterControllerComponent& other) { return other.SlopeLimitDeg; }));
			if (ImGuiEx::Property("Slope Limit", firstComponent.SlopeLimitDeg, 1.0f, 0.0f, 90.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CharacterControllerComponent>().SlopeLimitDeg = firstComponent.SlopeLimitDeg;

					if (m_Context->IsPlaying())
					{
						auto controller = physicsScene->GetCharacterController(entity);
						if (controller)
							controller->SetSlopeLimit(firstComponent.SlopeLimitDeg);
					}
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CharacterControllerComponent>([](const CharacterControllerComponent& other) { return other.StepOffset; }));
			if (ImGuiEx::Property("Step Offset", firstComponent.StepOffset))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CharacterControllerComponent>().StepOffset = firstComponent.StepOffset;
					if (m_Context->IsPlaying())
					{
						auto controller = physicsScene->GetCharacterController(entity);
						if (controller)
							controller->SetStepOffset(firstComponent.StepOffset);
					}
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::CharacterControllerIcon);

		DrawComponent<CompoundColliderComponent>("Compound Collider", [&](CompoundColliderComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGuiEx::Property("Include Static Child Colliders", firstComponent.IncludeStaticChildColliders, "If set to True, any child entity that has a collider, and is static, will have its collider merged into this CompoundCollider.");
			ImGuiEx::Property("Is Immutable", firstComponent.IsImmutable, "An immutable CompoundCollider cannot be modified during runtime, allowing for certain performance optimizations. Set to False if you're planning on adding or removing colliders during runtime.");

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::CompoundColliderIcon);

		DrawComponent<BoxColliderComponent>("Box Collider", [&](BoxColliderComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec3, BoxColliderComponent>([](const BoxColliderComponent& other) { return other.HalfSize; }));
			if (ImGuiEx::Property("Half Size", firstComponent.HalfSize, 0.1f, 0.05f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<BoxColliderComponent>().HalfSize = firstComponent.HalfSize;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec3, BoxColliderComponent>([](const BoxColliderComponent& other) { return other.Offset; }));
			if (ImGuiEx::Property("Offset", firstComponent.Offset))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<BoxColliderComponent>().Offset = firstComponent.Offset;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, BoxColliderComponent>([](const BoxColliderComponent& other) { return other.Material.Friction; }));
			if (ImGuiEx::Property("Friction", firstComponent.Material.Friction, 0.1f, 0.0f, 1.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<BoxColliderComponent>().Material.Friction = firstComponent.Material.Friction;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit&& IsInconsistentPrimitive<float, BoxColliderComponent>([](const BoxColliderComponent& other) { return other.Material.Restitution; }));
			if (ImGuiEx::Property("Restitution", firstComponent.Material.Restitution, 0.1f, 0.0f, 1.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<BoxColliderComponent>().Material.Restitution = firstComponent.Material.Restitution;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::BoxColliderIcon);

		DrawComponent<SphereColliderComponent>("Sphere Collider", [&](SphereColliderComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SphereColliderComponent>([](const SphereColliderComponent& other) { return other.Radius; }));
			if (ImGuiEx::Property("Radius", firstComponent.Radius))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SphereColliderComponent>().Radius = firstComponent.Radius;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec3, SphereColliderComponent>([](const SphereColliderComponent& other) { return other.Offset; }));
			if (ImGuiEx::Property("Offset", firstComponent.Offset))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SphereColliderComponent>().Offset = firstComponent.Offset;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SphereColliderComponent>([](const SphereColliderComponent& other) { return other.Material.Friction; }));
			if (ImGuiEx::Property("Friction", firstComponent.Material.Friction, 0.1f, 0.0f, 1.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SphereColliderComponent>().Material.Friction = firstComponent.Material.Friction;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, SphereColliderComponent>([](const SphereColliderComponent& other) { return other.Material.Restitution; }));
			if (ImGuiEx::Property("Restitution", firstComponent.Material.Restitution, 0.1f, 0.0f, 1.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<SphereColliderComponent>().Material.Restitution = firstComponent.Material.Restitution;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::SphereColliderIcon);

		DrawComponent<CapsuleColliderComponent>("Capsule Collider", [&](CapsuleColliderComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CapsuleColliderComponent>([](const CapsuleColliderComponent& other) { return other.Radius; }));
			if (ImGuiEx::Property("Radius", firstComponent.Radius))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CapsuleColliderComponent>().Radius = firstComponent.Radius;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CapsuleColliderComponent>([](const CapsuleColliderComponent& other) { return other.HalfHeight; }));
			if (ImGuiEx::Property("HalfHeight", firstComponent.HalfHeight))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CapsuleColliderComponent>().HalfHeight = firstComponent.HalfHeight;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<glm::vec3, CapsuleColliderComponent>([](const CapsuleColliderComponent& other) { return other.Offset; }));
			if (ImGuiEx::Property("Offset", firstComponent.Offset))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CapsuleColliderComponent>().Offset = firstComponent.Offset;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CapsuleColliderComponent>([](const CapsuleColliderComponent& other) { return other.Material.Friction; }));
			if (ImGuiEx::Property("Friction", firstComponent.Material.Friction, 0.1f, 0.0f, 1.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CapsuleColliderComponent>().Material.Friction = firstComponent.Material.Friction;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, CapsuleColliderComponent>([](const CapsuleColliderComponent& other) { return other.Material.Restitution; }));
			if (ImGuiEx::Property("Restitution", firstComponent.Material.Restitution, 0.1f, 0.0f, 1.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<CapsuleColliderComponent>().Material.Restitution = firstComponent.Material.Restitution;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();
		}, EditorResources::CapsuleColliderIcon);

		DrawComponent<MeshColliderComponent>("Mesh Collider", [&](MeshColliderComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGuiEx::BeginPropertyGrid();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<AssetHandle, MeshColliderComponent>([](const MeshColliderComponent& other) { return other.ColliderAsset; }));
			if (ImGuiEx::PropertyAssetReference<MeshColliderAsset>("Collider", firstComponent.ColliderAsset))
			{
				const auto& colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(firstComponent.ColliderAsset);

				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& component = entity.GetComponent<MeshColliderComponent>();
					component.ColliderAsset = firstComponent.ColliderAsset;

					if (colliderAsset)
					{
						component.UseSharedShape = colliderAsset->AlwaysShareShape;
						component.CollisionComplexity = colliderAsset->CollisionComplexity;
					}

					if (component.ColliderAsset == 0)
						PhysicsSystem::GetOrCreateColliderAsset(entity, component);

					if (entity.HasComponent<SubmeshComponent>())
						component.SubmeshIndex = entity.GetComponent<SubmeshComponent>().SubmeshIndex;
				}
			}
			ImGui::PopItemFlag();

			auto colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(firstComponent.ColliderAsset);
			const bool isPhysicalAsset = !AssetManager::GetMemoryAsset(firstComponent.ColliderAsset);

			ImGuiEx::BeginDisabled(colliderAsset && isPhysicalAsset);
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<bool, MeshColliderComponent>([](const MeshColliderComponent& other) { return other.UseSharedShape; }));
			if (ImGuiEx::Property("Use Shared Shape", firstComponent.UseSharedShape))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<MeshColliderComponent>().UseSharedShape = firstComponent.UseSharedShape;
				}
			}
			ImGuiEx::SetTooltip("Allows this collider to share its collider data. (Default: False)");
			ImGui::PopItemFlag();
			ImGuiEx::EndDisabled();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, MeshColliderComponent>([](const MeshColliderComponent& other) { return other.Material.Friction; }));
			if (ImGuiEx::Property("Friction", firstComponent.Material.Friction, 0.1f, 0.0f, 1.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<MeshColliderComponent>().Material.Friction = firstComponent.Material.Friction;
				}
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<float, MeshColliderComponent>([](const MeshColliderComponent& other) { return other.Material.Restitution; }));
			if (ImGuiEx::Property("Restitution", firstComponent.Material.Restitution, 0.1f, 0.0f, 1.0f))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					entity.GetComponent<MeshColliderComponent>().Material.Restitution = firstComponent.Material.Restitution;
				}
			}
			ImGui::PopItemFlag();

			ImGuiEx::BeginDisabled(colliderAsset && isPhysicalAsset);
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<uint8_t, MeshColliderComponent>([](const MeshColliderComponent& other)
			{
				return (uint8_t)other.CollisionComplexity;
			}));
			static const char* s_ColliderUsageOptions[] = { "Default", "Use Complex as Simple", "Use Simple as Complex" };
			if (ImGuiEx::PropertyDropdown<ECollisionComplexity, uint8_t>("Collision Complexity", s_ColliderUsageOptions, 3, firstComponent.CollisionComplexity))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& mcc = entity.GetComponent<MeshColliderComponent>();
					mcc.CollisionComplexity = firstComponent.CollisionComplexity;

					auto collider = AssetManager::GetAsset<MeshColliderAsset>(mcc.ColliderAsset);
					if (collider)
						collider->CollisionComplexity = mcc.CollisionComplexity;
				}
			}
			ImGui::PopItemFlag();
			ImGuiEx::EndDisabled();
			ImGuiEx::EndPropertyGrid();

			if (ImGuiEx::Button("Force cook mesh"))
				PhysicsSystem::GetAPI()->GetMeshCookingFactory()->CookMesh(firstComponent.ColliderAsset, true);
		}, EditorResources::MeshColliderIcon);

		DrawComponent<AudioListenerComponent>("Audio Listener", [&](AudioListenerComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			DrawGenericComponentEdit<Properties::AudioListenerComponentParameterEdit, AudioListenerComponent>(firstComponent, entities, isMultiEdit, m_Context);
		}, EditorResources::AudioListenerIcon);

		DrawComponent<AudioComponent>("Audio", [&](AudioComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			DrawGenericComponentEdit<Properties::AudioComponentParameterEdit, AudioComponent>(firstComponent, entities, isMultiEdit, m_Context);
		}, EditorResources::AudioIcon);

#if HZ_HAS_SPATIAL_AUDIO
		DrawComponent<SourceReflectionComponent>("Source Reflection", [&](SourceReflectionComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
#if 0
			ImGui::PushTextWrapPos(ImGui::GetContentRegionAvail().x);
			ImGui::TextDisabled("Source Reflection Component tags owning Entity for Spatial audio processing. Owning Entity must have a Static Mesh Component for Spatial audio to be processed.");
			ImGui::PopTextWrapPos();
#endif

			ImGuiEx::BeginPropertyGrid();

			const std::map<uint32_t, Audio::AcousticMaterial>& acousticMaterialsMap = MiniAudioEngine::GetAcousticMaterials();
			std::vector<std::string> acousticMaterials;
			acousticMaterials.reserve(acousticMaterialsMap.size());
			for (const auto& [ID, material] : acousticMaterialsMap)
				acousticMaterials.push_back(material.Name);

			auto selectedMaterial = firstComponent.AcousticMaterialID
				? acousticMaterialsMap.find(firstComponent.AcousticMaterialID)
				: acousticMaterialsMap.end();

			const bool selectedValid = selectedMaterial != acousticMaterialsMap.end();

			int32_t selected = static_cast<int32_t>(selectedValid
							? std::distance(acousticMaterialsMap.begin(), acousticMaterialsMap.find(firstComponent.AcousticMaterialID))
							: std::distance(acousticMaterialsMap.begin(), acousticMaterialsMap.find(Audio::AcousticMaterial::GetDefault().ID)));

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<uint32_t, SourceReflectionComponent>([](const SourceReflectionComponent& other)
			{
				return other.AcousticMaterialID;
			}));

			auto getMaterialName = [&acousticMaterials](uint32_t i) { return acousticMaterials[i].c_str(); };
			if (ImGuiEx::PropertyDropdown("Acoustic Material", static_cast<int32_t>(acousticMaterials.size()), &selected, getMaterialName))
			{
				if (const Audio::AcousticMaterial* material = Audio::AcousticMaterial::Get(acousticMaterials[selected]))
				{
					const uint32_t newMaterialID = material->ID;

					for (auto& entityID : entities)
					{
						Entity entity = m_Context->GetEntityWithUUID(entityID);
						entity.GetComponent<SourceReflectionComponent>().AcousticMaterialID = newMaterialID;
					}
				}
			}

			if (const Audio::AcousticMaterial* material = Audio::AcousticMaterial::Get(acousticMaterials[selected]))
			{
				ImGui::Spacing(); ImGui::SameLine();
				ImGui::TextDisabled("Absorption 125Hz-500Hz");
				ImGui::NextColumn(); ImGui::Text("%.3f", material->Absorption.Coef125);
				for (float coef : { material->Absorption.Coef250, material->Absorption.Coef500 })
				{
					ImGui::SameLine(); ImGui::TextDisabled("|");
					ImGui::SameLine(); ImGui::Text("%.3f", coef);
				}
				ImGui::NextColumn(); ImGui::Spacing(); ImGui::SameLine();
				ImGui::TextDisabled("Absorption 1kHz-4kHz");
				ImGui::NextColumn(); ImGui::Text("%.3f", material->Absorption.Coef1k);
				for (float coef : { material->Absorption.Coef2k, material->Absorption.Coef4k})
				{
					ImGui::SameLine(); ImGui::TextDisabled("|");
					ImGui::SameLine(); ImGui::Text("%.3f", coef);
				}
			}

			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();

		}, nullptr);

		DrawComponent<RoomSpaceComponent>("Room Space", [&](RoomSpaceComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			ImGui::PushTextWrapPos(ImGui::GetContentRegionAvail().x);
			ImGui::TextDisabled("Room Space Component tags owning Entity for Spatial audio processing. Owning Entity must have a Box Collision Component for Spatial audio to be processed.");
			ImGui::PopTextWrapPos();
		}, nullptr);

		DrawComponent<LateReverbComponent>("Late Reverb", [&](LateReverbComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			DrawGenericComponentEdit<Properties::LateReverbComponentParameterEdit, LateReverbComponent>(firstComponent, entities, isMultiEdit, m_Context);
		}, nullptr);
#endif // HZ_HAS_SPATIAL_AUDIO

		DrawComponent<TileRendererComponent>("Tile Renderer", [&](TileRendererComponent& firstComponent, const std::vector<UUID>& entities, const bool isMultiEdit)
		{
			AssetHandle meshHandle = firstComponent.StaticMesh;
			auto mesh = AssetManager::GetAsset<StaticMesh>(firstComponent.StaticMesh);

			ImGuiEx::BeginPropertyGrid();
			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<AssetHandle, TileRendererComponent>([](const TileRendererComponent& other) { return other.StaticMesh; }));
			ImGuiEx::PropertyAssetReferenceError error;
			if (ImGuiEx::PropertyAssetReferenceWithConversion<StaticMesh, MeshSource>("Static Mesh", meshHandle,
				[=](Ref<MeshSource> meshAsset)
			{
				if (m_MeshAssetConvertCallback && !isMultiEdit)
					m_MeshAssetConvertCallback(m_Context->GetEntityWithUUID(entities[0]), meshAsset);
			}, "", &error))
			{
				mesh = AssetManager::GetAsset<StaticMesh>(meshHandle);

				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& trc = entity.GetComponent<TileRendererComponent>();
					trc.StaticMesh = meshHandle;
				}
			}
			ImGui::PopItemFlag();

			if (error == ImGuiEx::PropertyAssetReferenceError::InvalidMetadata)
			{
				if (m_InvalidMetadataCallback && !isMultiEdit)
					m_InvalidMetadataCallback(m_Context->GetEntityWithUUID(entities[0]), ImGuiEx::s_PropertyAssetReferenceAssetHandle);
			}

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<int, TileRendererComponent>([](const TileRendererComponent& other) { return other.Width; }));
			if (ImGuiEx::Property("Width", firstComponent.Width))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& c = entity.GetComponent<TileRendererComponent>();
					c.Width = firstComponent.Width;
					c.MaterialIDs.resize(firstComponent.Width* firstComponent.Height);
				}

				firstComponent.MaterialIDs.resize(firstComponent.Width * firstComponent.Height);
			}
			ImGui::PopItemFlag();

			ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, isMultiEdit && IsInconsistentPrimitive<int, TileRendererComponent>([](const TileRendererComponent& other) { return other.Height; }));
			if (ImGuiEx::Property("Height", firstComponent.Height))
			{
				for (auto& entityID : entities)
				{
					Entity entity = m_Context->GetEntityWithUUID(entityID);
					auto& c = entity.GetComponent<TileRendererComponent>();
					c.MaterialIDs.resize(firstComponent.Width * firstComponent.Height);
				}

				firstComponent.MaterialIDs.resize(firstComponent.Width * firstComponent.Height);
			}
			ImGui::PopItemFlag();

			ImGuiEx::EndPropertyGrid();

			ImGuiEx::Separator();

			if (mesh)
			{
				ImGuiEx::BeginPropertyGrid();
				uint32_t materialCount = (uint32_t)firstComponent.Materials.size();
				if (ImGuiEx::PropertyInput("Material Count", materialCount, 1, 1, ImGuiInputTextFlags_EnterReturnsTrue))
				{
					if (materialCount < 1)
						materialCount = 1;

					firstComponent.Materials.resize(materialCount);

					for (size_t i = 0; i < firstComponent.Materials.size(); i++)
					{
						if (!firstComponent.Materials[i])
							firstComponent.Materials[i] = Ref<MaterialTable>::Create();
					}

				}
				ImGuiEx::EndPropertyGrid();

				for (size_t i = 0; i < firstComponent.Materials.size(); i++)
				{
					ImGui::PushID(static_cast<int>(i));

					DrawMaterialTableFunc<TileRendererComponent>(this, entities, mesh->GetMaterials(), firstComponent.Materials[i],
						[i](const TileRendererComponent& component) { return component.Materials[i]; });
					ImGuiEx::Separator();

					ImGui::PopID();
				}
			}
		}, EditorResources::StaticMeshIcon);
	}

	void SceneHierarchyPanel::OnExternalEntityDestroyed(Entity entity)
	{
		if (m_EntityDeletedCallback)
			m_EntityDeletedCallback(entity);
	}

}
