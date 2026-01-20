#include "hzpch.h"
#include "AnimationEditor.h"

#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Asset/AnimationAssetSerializer.h"
#include "Hazel/Asset/AnimationGraphAssetSerializer.h"
#include "Hazel/Core/Events/EditorEvents.h"
#include "Hazel/Debug/Profiler.h"
#include "Hazel/Editor/EditorApplicationSettings.h"
#include "Hazel/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAsset.h"
#include "Hazel/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphNodeEditorModel.h"
#include "Hazel/Editor/SelectionManager.h"
#include "Hazel/ImGui/CustomTreeNode.h"
#include "Hazel/Renderer/MeshFactory.h"

#include <magic_enum.hpp>
using namespace magic_enum::bitwise_operators;

namespace Hazel {

	AnimationEditor::AnimationEditor()
	: AssetEditor("Animation Editor")
	{}

	void AnimationEditor::SetAsset(const Ref<Asset>& asset)
	{
		m_AnimationAsset = asset.As<AnimationAsset>();

		m_RootBoneIndex = m_AnimationAsset->RootBoneIndex();
		m_RootTranslationMask = m_AnimationAsset->GetRootTranslationMask();
		m_RootRotationMask = m_AnimationAsset->GetRootRotationMask();
		m_IsExtractRootMotion = m_AnimationAsset->IsExtractRootMotion();
		m_IsDiscardRootMotion = m_AnimationAsset->IsDiscardRootMotion();

		// create the scene + set up some lighting
		m_Scene = Ref<Scene>::Create("AnimationEditor", true);
		m_Scene->CreateEntity("SkyLight").AddComponent<SkyLightComponent>(AssetHandle{ 0 }, 0.5f, 0.0f, true);
		auto dirLight = m_Scene->CreateEntity("DirectionalLight");
		dirLight.AddComponent<DirectionalLightComponent>(glm::vec3{ 1.0f, 1.0f, 1.0f }, 0.5f);
		dirLight.GetComponent<TransformComponent>().SetRotationEuler(glm::radians(glm::vec3{ 80.0f, 10.0f, 0.0f }));

		// The scene consists of a static mesh for each bone in the skeleton
		// We may need to re-create the (memory only) static mesh here, because memory only assets are discarded
		// whenever a new scene is loaded.
		// Also mesh factory does not add any materials to the created mesh. We need to add one so that we can
		// render it.
		if (!AssetManager::IsAssetHandleValid(m_BoneMeshHandle)) {
			m_BoneMeshHandle = MeshFactory::CreateOctahedron();
			auto mesh = AssetManager::GetAsset<StaticMesh>(m_BoneMeshHandle);
			auto material = Ref<MaterialAsset>::Create();
			material->SetMetalness(0.0f);
			material->SetRoughness(1.0f);
			material->SetAlbedoColor(glm::vec4{ 0.5f, 0.5f, 0.5f, 1.0f });
			mesh->GetMaterials()->SetMaterial(0, AssetManager::AddMemoryOnlyAsset(material));
		}

		if (auto mesh = AssetManager::GetAsset<Mesh>(m_AnimationAsset->GetMeshHandle()); mesh)
		{
			if (const auto* skeleton = mesh->GetSkeleton(); skeleton)
			{
				std::function<void(uint32_t, Entity)> createBone = [this, skeleton, &createBone](uint32_t boneIndex, Entity parentEntity)
				{
					Entity boneEntity = m_Scene->CreateChildEntity(parentEntity, skeleton->GetBoneName(boneIndex));
					Entity meshEntity = m_Scene->CreateChildEntity(boneEntity);
					m_BoneEntityMap[boneIndex] = meshEntity.GetUUID();

					meshEntity.AddComponent<StaticMeshComponent>(m_BoneMeshHandle);

					auto& transform = boneEntity.GetComponent<TransformComponent>();
					transform.Translation = skeleton->GetBoneTranslations().at(boneIndex);
					transform.SetRotation(skeleton->GetBoneRotations().at(boneIndex));
					transform.Scale = glm::vec3{ skeleton->GetBoneScales().at(boneIndex) };

					auto children = skeleton->GetChildBoneIndexes(boneIndex);
					for (uint32_t childIndex : children)
					{
						createBone(childIndex, boneEntity);
					}
				};

				auto skeletonEntity = m_Scene->CreateEntity("Skeleton");
				auto rootNode = skeletonEntity;
				if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource && (meshSource->GetSkeletonTransform() != glm::identity<glm::mat4>()))
				{
					rootNode = m_Scene->CreateChildEntity(skeletonEntity, "RootNode");
					rootNode.GetComponent<TransformComponent>().SetTransform(meshSource->GetSkeletonTransform());
				}
				createBone(0, rootNode);

				// go through the created entities and set the scale of each mesh based on the distance between
				// each bone and its first child
				for (uint32_t i = 0; i < skeleton->GetNumBones(); i++)
				{
					Entity entity = m_Scene->TryGetEntityWithTag(skeleton->GetBoneName(i));
					if (entity)
					{
						float scale = skeleton->GetBoneLength(i);
						if (scale < 0.0001f)
						{
							// remove mesh entity (bone entity still exists)
							m_Scene->DestroyEntity(entity.Children().front());
						}
						else
						{
							m_Scene->GetEntityWithUUID(entity.Children().front()).GetComponent<TransformComponent>().Scale = glm::vec3{ scale };
						}
					}

					// hide mesh from any bone at or above root motion bone
					// (we instead "render" the root motion by moving a grid under the character)
					if (m_IsExtractRootMotion && (i <= (uint32_t)m_RootBoneIndex))
					{
						if(auto meshEntity = m_Scene->TryGetEntityWithUUID(entity.Children().front()); meshEntity)
						{
							if(auto* mesh = meshEntity.TryGetComponent<StaticMeshComponent>(); mesh)
							{
								mesh->Visible = false;
							}
						}
					}
				}

				// Create new animation graph by copying the default one from Resources
				auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(m_AnimationGraphHandle);
				if (!animationGraphAsset)
				{
					animationGraphAsset = Ref<AnimationGraphAsset>::Create();
					AnimationGraphAssetSerializer::TryLoadData("Resources/Animation/DefaultAnimationGraph.hanimgraph", animationGraphAsset);
					m_AnimationGraphHandle = AssetManager::AddMemoryOnlyAsset(animationGraphAsset);
				}

				AnimationGraphNodeEditorModel model(animationGraphAsset);
				model.SetMeshHandle(m_AnimationAsset->GetMeshHandle());
				auto animations = choc::value::createArray(1, [this](uint32_t) { return Utils::CreateAssetHandleValue<AssetType::Animation>(m_AnimationAsset->Handle); });
				model.GetLocalVariables().Set("Animations", animations);
				model.CompileGraph();

				// Add animation graph to entity
				auto& anim = skeletonEntity.AddComponent<AnimationComponent>();
				anim.AnimationGraphHandle = m_AnimationGraphHandle;
				anim.AnimationGraph = model.GetAnimationGraph()->CreateInstance(m_AnimationAsset->GetMeshHandle());
				HZ_CORE_ASSERT(anim.AnimationGraph); // this is Hazel's internal animation graph for playing a simple asset. It should not fail to instantiate
				anim.BoneEntityIds = m_Scene->FindBoneEntityIds(skeletonEntity, skeletonEntity, anim.AnimationGraph->GetSkeleton());
				anim.RootBoneTransform = m_Scene->FindRootBoneTransform(skeletonEntity, anim.BoneEntityIds);

				// Instantiate a mesh entity also (if user wants to see the actual mesh instead of just animated bones)
				auto character = m_Scene->InstantiateMesh(mesh);
				auto& anim2 = character.AddComponent<AnimationComponent>();
				anim2.AnimationGraphHandle = m_AnimationGraphHandle;
				anim2.AnimationGraph = model.GetAnimationGraph()->CreateInstance(m_AnimationAsset->GetMeshHandle());
				HZ_CORE_ASSERT(anim2.AnimationGraph); // this is Hazel's internal animation graph for playing a simple asset. It should not fail to instantiate
				anim2.BoneEntityIds = m_Scene->FindBoneEntityIds(character, character, anim2.AnimationGraph->GetSkeleton());
				anim2.RootBoneTransform = m_Scene->FindRootBoneTransform(character, anim2.BoneEntityIds);
				ShowMeshEntity(m_ShowMesh);
			}
		}

		m_SceneRenderer = Ref<SceneRenderer>::Create(m_Scene);
		m_SceneRenderer->GetOptions().ShowGrid = false;
		m_SceneRenderer->GetOptions().EnableGTAO = false;

		ResetRootMotionVisualization();
	}


	void AnimationEditor::OnOpen()
	{
		// don't open if no asset
		if (!m_AnimationAsset)
		{
			SetOpen(false);
		}

		ResetPlayControls();
	}


	void AnimationEditor::OnClose()
	{
		DeselectAllBones();
		m_Scene = nullptr;
		m_AnimationAsset = nullptr;
		m_BoneEntityMap.clear();
		AssetManager::RemoveAsset(m_AnimationGraphHandle);
	}


	void AnimationEditor::OnEvent(Event& e)
	{
		if (!IsOpen())
		{
			return;
		}

		if (m_ViewportMouseOver)
		{
			m_Camera.OnEvent(e);
		}

		if (m_Scene)
		{
			m_Scene->OnEvent(e);
		}

		EventDispatcher dispatcher(e);

		dispatcher.Dispatch<AssetReloadedEvent>([this](AssetReloadedEvent& event)
		{
			if (m_Scene)
			{
				m_Scene->OnAssetReloaded(event.AssetHandle);
			}
			return false;
		});
	}


	void AnimationEditor::OnUpdate(Timestep ts)
	{
		if (!m_AnimationAsset)
		{
			return;
		}

		// if our asset has disappeared for whatever reason (e.g. user deleted the asset, or maybe loaded a different project)
		// then close.
		if (!AssetManager::IsAssetHandleValid(m_AnimationAsset->Handle))
		{
			SetOpen(false);
			return;
		}

		if (m_NeedsImport)
		{
			// re-import the asset
			m_NeedsImport = false;

			auto metaData = Project::GetEditorAssetManager()->GetMetadata(m_AnimationAsset->Handle);
			auto animationSource = m_AnimationAsset->GetAnimationSource();
			auto mesh = m_AnimationAsset->GetMeshHandle();
			const auto& animationName = m_AnimationAsset->GetAnimationName();
			m_AnimationAsset = Project::GetEditorAssetManager()->CreateOrReplaceAsset<AnimationAsset>(metaData.FilePath, animationSource, mesh, animationName, m_IsExtractRootMotion, m_RootBoneIndex, m_RootTranslationMask, m_RootRotationMask, m_IsDiscardRootMotion);

			auto skeletonEntity = m_Scene->TryGetEntityWithTag("Skeleton");

			// if ExtractRootMotion was changed, may need to re-show/re-hide bones
			if (auto mesh = AssetManager::GetAsset<Mesh>(m_AnimationAsset->GetMeshHandle()); mesh)
			{
				if (const auto* skeleton = mesh->GetSkeleton(); skeleton)
				{
					for (uint32_t i = 0; i < skeleton->GetNumBones(); i++)
					{

						if (auto entity = m_Scene->TryGetDescendantEntityWithTag(skeletonEntity, skeleton->GetBoneName(i)); entity)
						{
							if (auto meshEntity = m_Scene->TryGetEntityWithUUID(entity.Children().front()); meshEntity)
							{
								if (auto* mesh = meshEntity.TryGetComponent<StaticMeshComponent>(); mesh)
								{
									mesh->Visible = !m_IsExtractRootMotion || (i > (uint32_t)m_RootBoneIndex);
								}
							}
						}
					}
				}
			}

			ResetRootMotionVisualization();
		}

		if (m_Scene)
		{
			m_Camera.SetActive(m_ViewportMouseOver);
			m_Camera.OnUpdate(ts);

			auto view = m_Scene->GetAllEntitiesWith<AnimationComponent>();
			for (auto e : view)
			{
				Entity entity = { e, m_Scene.Raw() };
				if (auto& anim = entity.GetComponent<AnimationComponent>(); anim.AnimationGraph)
				{
					anim.AnimationGraph->Ins.at(Identifier("PlaybackSpeed")).set(m_PlayDirection);
					anim.AnimationGraph->Ins.at(Identifier("Offset")).set(m_Offset);
				}
			}

			if (m_IsPlaying || m_IsStepping)
			{
				float currentTime = m_AnimationTime;
				m_Scene->OnUpdateEditor(m_IsPlaying ? ts : Timestep{ 0.0f });
				m_IsStepping = false;

				// Get recent root positions for rendering of root motion
				const float duration = m_AnimationAsset->GetAnimation()->GetDuration();
				for (auto e : view)
				{
					Entity entity = { e, m_Scene.Raw() };
					if (auto& anim = entity.GetComponent<AnimationComponent>(); anim.AnimationGraph)
					{
						const Pose* pose = anim.AnimationGraph->GetPose();
						m_AnimationTime = pose->AnimationTimePos;
						if (currentTime * m_PlayDirection > m_AnimationTime * m_PlayDirection)
						{
							currentTime -= duration * m_PlayDirection;
						}
						const glm::vec3 displacement = -(anim.RootBoneTransform * pose->RootMotion.Translation);
						glm::quat rotation = glm::conjugate(pose->RootMotion.Rotation);

						// push new sample back of root positions, and pop old ones off the front
						m_RootPositions.emplace_back(0.0f, glm::zero<glm::vec3>());
						while (m_RootPositions.size() > 0 && m_RootPositions.front().first > duration)
						{
							m_RootPositions.pop_front();
						}

						// transform them all by current movement
						for (auto& [age, pos] : m_RootPositions)
						{
							pos += (m_GridRotation * displacement);
							pos = rotation * pos;
							age += (m_AnimationTime - currentTime) * m_PlayDirection;
						}

						m_GridTranslation += displacement;
						m_GridTranslation.y = 0.0f;

						if (m_GridTranslation.x > 1.0f)
						{
							m_GridTranslation.x -= 1.0f;
						}
						else if (m_GridTranslation.x < -1.0f)
						{
							m_GridTranslation.x += 1.0f;
						}
						if (m_GridTranslation.z > 1.0f)
						{
							m_GridTranslation.z -= 1.0f;
						}
						else if (m_GridTranslation.z < -1.0f)
						{
							m_GridTranslation.z += 1.0f;
						}

						m_GridRotation *= rotation;

						m_VerticalTranslation.y -= displacement.y;
						if (m_VerticalTranslation.y > 1.0f)
						{
							m_VerticalTranslation.y -= 1.0f;
						}
						else if (m_VerticalTranslation.y < -1.0f)
						{
							m_VerticalTranslation.y += 1.0f;
						}
					}

					break; // only need to process the first animated entity
				}
			}

			// To help visualize root motion, we render a moving grid under the character
			glm::mat4 gridTransform = glm::toMat4(m_GridRotation) * glm::translate(glm::mat4(1.0f), m_GridTranslation);
			glm::mat4 verticalTransform = glm::translate(glm::mat4(1.0f), m_VerticalTranslation);

			auto debugRenderer = m_SceneRenderer->GetDebugRenderer();

			for (int i = -10; i < 10; ++i)
			{
				for (int j = -10; j < 10; ++j)
				{
					debugRenderer->DrawLine(gridTransform * glm::vec4{ (float)i, 0.0f, (float)j, 1.0f }, gridTransform * glm::vec4{ (float)i + 1.0f, 0.0f, (float)j, 1.0f }, glm::vec4{ 0.2f, 0.2f, 0.2f, 1.0f });
					debugRenderer->DrawLine(gridTransform * glm::vec4{ (float)i, 0.0f, (float)j, 1.0f }, gridTransform * glm::vec4{ (float)i, 0.0f, (float)j + 1.0f, 1.0f }, glm::vec4{ 0.2f, 0.2f, 0.2f, 1.0f });
				}
			}
			debugRenderer->DrawLine(gridTransform * glm::vec4{ 10.0f, 0.0f, -10.0f, 1.0f }, gridTransform * glm::vec4{ 10.0f, 0.0f, 10.0f, 1.0f }, glm::vec4{ 0.2f, 0.2f, 0.2f, 1.0f });
			debugRenderer->DrawLine(gridTransform * glm::vec4{ -10.0f, 0.0f, 10.0f, 1.0f }, gridTransform * glm::vec4{ 10.0f, 0.0f, 10.0f, 1.0f }, glm::vec4{ 0.2f, 0.2f, 0.2f, 1.0f });

			debugRenderer->DrawLine(verticalTransform * glm::vec4{ 0.0f, -10.0f, 0.0f, 1.0f}, verticalTransform * glm::vec4{ 0.0f, 10.0f, 0.0f, 1.0f }, glm::vec4{ 0.2f, 0.2f, 0.2f, 1.0f });
			for (int i = -10; i < 10; ++i)
			{
				debugRenderer->DrawLine(verticalTransform * glm::vec4{ -0.1f, (float)i, 0.0f, 1.0f }, verticalTransform * glm::vec4{ 0.1f, (float)i, 0.0f, 1.0f }, glm::vec4{ 0.2f, 0.2f, 0.2f, 1.0f });
				debugRenderer->DrawLine(verticalTransform * glm::vec4{ 0.0f, (float)i, -0.1f, 1.0f }, verticalTransform * glm::vec4{ 0.0f, (float)i, 0.1f, 1.0f }, glm::vec4{ 0.2f, 0.2f, 0.2f, 1.0f });
			}

			for (uint32_t i = 0; i < m_RootPositions.size(); ++i)
			{
				glm::vec4 color = glm::vec4{ 1.0f, 0.0f, 0.0f, (float)i / m_RootPositions.size()};
				const auto& pos = m_RootPositions[i].second;
				debugRenderer->DrawCircle(pos, glm::vec3{ glm::radians(90.0f), 0.0f, 0.0f }, 0.02f, color);
			}

			m_Scene->OnRenderEditor(m_SceneRenderer, m_Camera);
		}
	}


	void AnimationEditor::Render()
	{
		m_MainDockID = ImGui::DockSpace(ImGui::GetID(m_Id.c_str()), ImVec2(0, 0), ImGuiDockNodeFlags_AutoHideTabBar);

		ImGuiEx::ScopedStyle stylePadding(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 2.0f));

		m_WindowClass.ClassId = ImGui::GetID(m_Id.c_str());
		m_WindowClass.DockingAllowUnclassed = false;

		ImGui::SetNextWindowDockID(m_MainDockID);
		DrawAnimationPane();

		auto mesh = AssetManager::GetAsset<Mesh>(m_AnimationAsset->GetMeshHandle());
		if (const auto* skeleton = mesh->GetSkeleton(); skeleton)
		{
			DrawSkeletonPane(*skeleton);
			DrawPropertiesPane(*skeleton);
		}
	}


	enum class ToolbarFlags : uint32_t
	{
		None = 0,
		AlignCentre = BIT(0), // Center the toolbar about its x-position
		AlignRight = BIT(1),  // Align the right edge of the toolbar with its x-position
	};


	enum class ToolbarButtonFlags : uint32_t
	{
		None = 0,
		FlipHorizontal = BIT(0), // Flip the icon horizontally
		Pressed = BIT(1),        // The button is toggled "on" (so will be displayed using icon "pressed" color)
	};


	void Toolbar(const char* str_id, const ImVec2& pos, ToolbarFlags flags, std::vector<std::tuple<Ref<Texture2D>, const char*, ToolbarButtonFlags, std::function<void()>>> buttons = {})
	{
		ImGui::PushID(str_id);

		ImGuiEx::ScopedStyle disableSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
		ImGuiEx::ScopedStyle disableWindowBorder(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGuiEx::ScopedStyle windowRounding(ImGuiStyleVar_ChildRounding, 4.0f);
		ImGuiEx::ScopedStyle disablePadding(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

		constexpr float buttonSize = 18.0f + 5.0f;
		constexpr float edgeOffset = 4.0f;
		constexpr float windowHeight = 32.0f;
		float numberOfButtons = static_cast<float>(buttons.size());
		float windowWidth = edgeOffset * 6.0f + buttonSize * numberOfButtons + edgeOffset * (numberOfButtons - 1.0f) * 2.0f;

		auto toolbarButton = [buttonSize](
			const Ref<Texture2D>& icon,
			const char* toolTip,
			float paddingY = 0.0f,
			bool flipHorizontal = false,
			ImU32 tint = Colors::Theme::textDarker,
			ImU32 tintHovered = Colors::Theme::textBrighter,
			ImU32 tintPressed = Colors::Theme::accent
		)
		{
			const float height = std::min((float)icon->GetHeight(), buttonSize) - paddingY * 2.0f;
			const float width = (float)icon->GetWidth() / (float)icon->GetHeight() * height;
			const bool clicked = ImGui::InvisibleButton(ImGuiEx::GenerateID(), ImVec2(width, height));
			ImGuiEx::DrawButtonImage(icon,
				tint,
				tintHovered,
				tintPressed,
				ImGuiEx::RectOffset(ImGuiEx::GetItemRect(), 0.0f, paddingY),
				{ flipHorizontal ? 1.0f : 0.0f, 0.0f },
				{ flipHorizontal ? 0.0f : 1.0f, 1.0f }
			);
			ImGuiEx::SetTooltip(toolTip);

			return clicked;
		};

		float offsetX = 0.0f;
		if ((flags & ToolbarFlags::AlignRight) != ToolbarFlags::None)
		{
			offsetX = windowWidth;
		}
		else if ((flags & ToolbarFlags::AlignCentre) != ToolbarFlags::None)
		{
			offsetX = windowWidth / 2.0f;
		}
		ImGui::SetCursorPos({ pos.x - offsetX, pos.y });

		ImGui::SetNextWindowBgAlpha(0.5f);
		ImGui::BeginChild("##toolbar", { windowWidth, windowHeight });
		ImGui::BeginVertical("##toolbarV", { windowWidth, ImGui::GetContentRegionAvail().y });
		ImGui::Spring();
		ImGui::BeginHorizontal("##toolbarH", { windowWidth, ImGui::GetContentRegionAvail().y });
		ImGui::Spring();
		{
			ImGuiEx::ScopedStyle enableSpacing(ImGuiStyleVar_ItemSpacing, ImVec2(edgeOffset * 2.0f, 0));
			for(const auto& [icon, toolTip, flags, callback] : buttons)
			{
				if (toolbarButton(
					icon,
					toolTip,
					0.0f,
					(flags & ToolbarButtonFlags::FlipHorizontal) != ToolbarButtonFlags::None,
					(flags & ToolbarButtonFlags::Pressed) != ToolbarButtonFlags::None ? Colors::Theme::accent : Colors::Theme::textDarker,
					(flags & ToolbarButtonFlags::Pressed) != ToolbarButtonFlags::None ? Colors::Theme::accentBrighter : Colors::Theme::textBrighter,
					Colors::Theme::accent
				))
				{
					callback();
				}
			}
		}
		ImGui::Spring();
		ImGui::EndHorizontal();
		ImGui::Spring();
		ImGui::EndVertical();
		ImGui::EndChild();

		ImGui::PopID();
	}


	void AnimationEditor::DrawToolbars()
	{
		if (m_IsPlaying)
		{
			Toolbar(
				"##anim_playback_toolbar",
				{ (m_ViewportBounds[1].x - m_ViewportBounds[0].x) / 2.0f, 4.0f },
				ToolbarFlags::AlignCentre,
				{
					{
						EditorResources::PauseIcon,
						"Pause",
						ToolbarButtonFlags::None,
						[this]() {
							m_IsPlaying = false;
						}
					}
				}
			);
		}
		else
		{
			Toolbar(
				"##anim_playback_toolbar",
				{ (m_ViewportBounds[1].x - m_ViewportBounds[0].x) / 2.0f, 4.0f },
				ToolbarFlags::AlignCentre,
				{
					{
						EditorResources::PlayEndIcon,
						"Goto Start",
						ToolbarButtonFlags::FlipHorizontal,
						[this]() {
							m_Offset = m_Offset - m_AnimationTime;
							m_Offset -= floorf(m_Offset);
							m_RootPositions.clear();
							m_PlayDirection = -1.0f;
							m_IsStepping = true;
						}
					},
					{
						EditorResources::PlayFrameIcon,
						"Step Backward",
						ToolbarButtonFlags::FlipHorizontal,
						[this]() {
							const auto* animation = m_AnimationAsset->GetAnimation();
							m_Offset -= animation->GetDuration() / animation->GetNumFrames();
							m_Offset -= floorf(m_Offset);
							m_PlayDirection = -1.0f;
							m_IsStepping = true;
						}
					},
					{
						EditorResources::PlayIcon,
						"Play Backwards",
						ToolbarButtonFlags::FlipHorizontal,
						[this]() {
							m_IsPlaying = true;
							m_PlayDirection = -1.0f;
						}
					},
					{
						EditorResources::PlayIcon,
						"Play Forwards",
						ToolbarButtonFlags::None,
						[this]() {
							m_IsPlaying = true;
							m_PlayDirection = 1.0f;
						}
					},
					{
						EditorResources::PlayFrameIcon,
						"Step Forward",
						ToolbarButtonFlags::None,
						[this]() {
							const auto* animation = m_AnimationAsset->GetAnimation();
							m_Offset += animation->GetDuration() / animation->GetNumFrames();
							m_Offset -= floorf(m_Offset);
							m_PlayDirection = 1.0f;
							m_IsStepping = true;
						}
					},
					{
						EditorResources::PlayEndIcon,
						"Goto End",
						ToolbarButtonFlags::None,
						[this]() {
							m_Offset = m_Offset + (0.99999f - m_AnimationTime);
							m_Offset -= floorf(m_Offset);
							m_RootPositions.clear();
							m_PlayDirection = 1.0f;
							m_IsStepping = true;
						}
					}
				}
			);
		}

		Toolbar(
			"##anim_display_toolbar",
			{ m_ViewportBounds[1].x - m_ViewportBounds[0].x - 4.0f, 4.0f },
			ToolbarFlags::AlignRight,
			{
				{
					EditorResources::MeshIcon,
					"Show Mesh",
					m_ShowMesh? ToolbarButtonFlags::Pressed : ToolbarButtonFlags::None,
					[this]() { ShowMeshEntity(!m_ShowMesh); }
				},
				//{
				//	EditorResources::GearIcon,
				//	"Show Bones",
				//	true,
				//	m_ShowBones,
				//	[this]() { m_ShowBones = !m_ShowBones; }
				//}
			}
		);
	}


	void AnimationEditor::DrawAnimationPane()
	{
		ImGui::SetNextWindowClass(&m_WindowClass);
		if (ImGui::Begin("AnimationEditor", nullptr, ImGuiWindowFlags_NoCollapse))
		{
			m_ViewportMouseOver = ImGui::IsWindowHovered();
			m_ViewportFocused = ImGui::IsWindowFocused();

			m_ViewportBounds[0] = ImGui::GetWindowPos();
			auto windowSize = ImGui::GetWindowSize();
			m_ViewportBounds[1] = { m_ViewportBounds[0].x + windowSize.x, m_ViewportBounds[0].y + windowSize.y };
			ImVec2 viewportSize = { m_ViewportBounds[1].x - m_ViewportBounds[0].x, m_ViewportBounds[1].y - m_ViewportBounds[0].y };

			if ((viewportSize.x > 0.0f) && (viewportSize.y > 0.0f))
			{
				m_SceneRenderer->SetViewportSize((uint32_t)viewportSize.x, (uint32_t)viewportSize.y);
				m_Scene->SetViewportBounds((uint32_t)m_ViewportBounds[0].x, (uint32_t)m_ViewportBounds[0].y, (uint32_t)m_ViewportBounds[1].x, (uint32_t)m_ViewportBounds[1].y);
				m_Camera.SetViewportBounds((uint32_t)m_ViewportBounds[0].x, (uint32_t)m_ViewportBounds[0].y, (uint32_t)m_ViewportBounds[1].x, (uint32_t)m_ViewportBounds[1].y);

				auto thing = ImGui::GetCursorPos();
				
				if (auto image = m_SceneRenderer->GetFinalPassImage(); image)
				{
					ImGuiEx::Image(image, ImGui::GetContentRegionAvail(), { 0, 1 }, { 1, 0 });
				}
			}

			DrawToolbars();
		}

		ImGui::End();
	}


	bool BoneSearchRecursive(const Skeleton& skeleton, uint32_t boneIndex, const std::string& searchFilter)
	{
		bool hasChildMatchingSearch = false;
		auto children = skeleton.GetChildBoneIndexes(boneIndex);
		for (uint32_t childIndex : children)
		{
			if (ImGuiEx::IsMatchingSearch(skeleton.GetBoneName(childIndex), searchFilter))
			{
				return true;
			}

			if (BoneSearchRecursive(skeleton, childIndex, searchFilter))
			{
				return true;
			}
		}

		return hasChildMatchingSearch;
	}


	void AnimationEditor::DrawBoneNode(const Skeleton& skeleton, uint32_t boneIndex, const std::string& searchFilter)
	{
		const std::string& name = skeleton.GetBoneName(boneIndex);
		bool hasChildMatchingSearch = BoneSearchRecursive(skeleton, boneIndex, searchFilter);
		if (!ImGuiEx::IsMatchingSearch(name, searchFilter) && !hasChildMatchingSearch)
		{
			return;
		}

		const float edgeOffset = 4.0f;
		const float rowHeight = 21.0f;

		// ImGui item height tweaks
		auto* window = ImGui::GetCurrentWindow();
		window->DC.CurrLineSize.y = rowHeight;

		ImGui::TableNextRow(0, rowHeight);
		ImGui::TableNextColumn();

		window->DC.CurrLineTextBaseOffset = 3.0f;

		const ImVec2 rowAreaMin = ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), 0).Min;
		const ImVec2 rowAreaMax = { ImGui::TableGetCellBgRect(ImGui::GetCurrentTable(), ImGui::TableGetColumnCount() - 1).Max.x - 20, rowAreaMin.y + rowHeight };

		const bool isSelected = IsBoneSelected(boneIndex);

		ImGuiTreeNodeFlags flags = (isSelected ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_OpenOnArrow;
		flags |= ImGuiTreeNodeFlags_SpanAvailWidth;

		if (hasChildMatchingSearch)
		{
			flags |= ImGuiTreeNodeFlags_DefaultOpen;
		}

		if (skeleton.GetChildBoneIndexes(boneIndex).empty())
		{
			flags |= ImGuiTreeNodeFlags_Leaf;
		}

		const std::string strID = std::format("{0}{1}", name, boneIndex);

		ImGui::PushClipRect(rowAreaMin, rowAreaMax, false);
		bool isRowHovered, held;
		bool isRowClicked = ImGui::ButtonBehavior(
			ImRect(rowAreaMin, rowAreaMax),
			ImGui::GetID(strID.c_str()),
			&isRowHovered,
			&held,
			ImGuiButtonFlags_AllowItemOverlap | ImGuiButtonFlags_PressedOnClickRelease | ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight
		);
		bool wasRowRightClicked = ImGui::IsMouseReleased(ImGuiMouseButton_Right);

		ImGui::SetItemAllowOverlap();
		ImGui::PopClipRect();

		auto isAnyDescendantSelected = [this, &skeleton](uint32_t boneIndex, auto isAnyDescendantSelected) -> bool
		{
			if (IsBoneSelected(boneIndex))
			{
				return true;
			}

			for (auto childBoneIndex : skeleton.GetChildBoneIndexes(boneIndex))
			{
				if (isAnyDescendantSelected(childBoneIndex, isAnyDescendantSelected))
				{
					return true;
				}
			}

			return false;
		};

		auto fillRowWithColour = [](const ImColor& colour)
		{
			for (int column = 0; column < ImGui::TableGetColumnCount(); column++)
			{
				ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, colour, column);
			}
		};

		const bool isWindowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

		if (isSelected)
		{
			if (isWindowFocused || ImGuiEx::NavigatedTo())
			{
				fillRowWithColour(Colors::Theme::selection);
			}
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
		else if (isAnyDescendantSelected(boneIndex, isAnyDescendantSelected))
		{
			fillRowWithColour(Colors::Theme::selectionMuted);
		}

		if (isSelected)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, Colors::Theme::backgroundDark);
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
		{
			ImGui::SetNextItemOpen(!previousState);
		}

		if (!isSelected && isAnyDescendantSelected(boneIndex, isAnyDescendantSelected))
		{
			ImGui::SetNextItemOpen(true);
		}

		const bool opened = ImGui::TreeNodeWithIcon(nullptr, ImGui::GetID(strID.c_str()), flags, name.c_str(), nullptr);

		int32_t rowIndex = ImGui::TableGetRowIndex();
		if (rowIndex >= m_FirstSelectedRow && rowIndex <= m_LastSelectedRow && !IsBoneSelected(boneIndex) && m_ShiftSelectionRunning)
		{
			SelectBone(boneIndex);

			if (GetSelectedBoneCount() == (m_LastSelectedRow - m_FirstSelectedRow) + 1)
			{
				m_ShiftSelectionRunning = false;
			}
		}

		if (isRowClicked)
		{
			bool ctrlDown = Input::IsKeyDown(KeyCode::LeftControl) || Input::IsKeyDown(KeyCode::RightControl);
			bool shiftDown = Input::IsKeyDown(KeyCode::LeftShift) || Input::IsKeyDown(KeyCode::RightShift);
			if (shiftDown && GetSelectedBoneCount() > 0)
			{
				DeselectAllBones();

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
				DeselectAllBones();
				SelectBone(boneIndex);
				m_FirstSelectedRow = rowIndex;
				m_LastSelectedRow = -1;
			}
			else
			{
				if (isSelected)
				{
					DeselectBone(boneIndex);
				}
				else
				{
					SelectBone(boneIndex);
				}
			}
		}

		if (isSelected)
		{
			ImGui::PopStyleColor();
		}

		ImGui::TableNextColumn();
		// Type ?
		// Visible ?

		// Draw children
		//--------------
		if (opened)
		{
			for (auto childIndex : skeleton.GetChildBoneIndexes(boneIndex))
			{
				DrawBoneNode(skeleton, childIndex, searchFilter);
			}

			ImGui::TreePop();
		}
	}


	void AnimationEditor::SelectBone(uint32_t boneIndex)
	{
		m_SelectedBones.insert(boneIndex);
		SelectionManager::Select(m_Scene->GetUUID(), m_BoneEntityMap[boneIndex]);
	}


	void AnimationEditor::DeselectBone(uint32_t boneIndex)
	{
		m_SelectedBones.erase(boneIndex);
		SelectionManager::Deselect(m_Scene->GetUUID(), m_BoneEntityMap[boneIndex]);
	}


	void AnimationEditor::DeselectAllBones()
	{
		SelectionManager::DeselectAll(m_Scene->GetUUID());
		m_SelectedBones.clear();
	}


	bool AnimationEditor::IsBoneSelected(uint32_t boneIndex) const
	{
		return m_SelectedBones.find(boneIndex) != m_SelectedBones.end();
	}


	uint32_t AnimationEditor::GetSelectedBoneCount() const
	{
		return static_cast<uint32_t>(m_SelectedBones.size());
	}


	void AnimationEditor::ResetRootMotionVisualization()
	{
		m_GridTranslation = glm::zero<glm::vec3>();
		m_GridRotation = glm::identity<glm::quat>();
		m_VerticalTranslation = glm::zero<glm::vec3>();
		m_RootPositions.clear();
		m_RootPositionLoops = 0.0f;
		m_RootPositionIndex = 0;
	}


	void AnimationEditor::ResetPlayControls()
	{
		m_IsPlaying = true;
		m_PlayDirection = 1.0f;
		m_AnimationTime = 0.0f;
		m_IsStepping = false;
		m_Offset = 0.0f;
	}


	void AnimationEditor::ShowMeshEntity(bool show)
	{
		m_ShowMesh = show;
		auto view = m_Scene->GetAllEntitiesWith<SubmeshComponent>();
		for (auto e : view)
		{
			Entity entity = { e, m_Scene.Raw() };
			if (auto* mesh = entity.TryGetComponent<SubmeshComponent>(); mesh)
			{
				mesh->Visible = m_ShowMesh;
			}
		}
	}


	void AnimationEditor::DrawSkeletonPane(const Skeleton& skeleton)
	{
		HZ_PROFILE_FUNC();
		ImGui::SetNextWindowClass(&m_WindowClass);
		if (ImGui::Begin("Skeleton##Animation", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollWithMouse))
		{
			//s_ActiveSelectionContext = m_SelectionContext;
			//m_IsWindowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

			const float edgeOffset = 4.0f;
			ImGuiEx::ShiftCursorX(edgeOffset * 3.0f);
			ImGuiEx::ShiftCursorY(edgeOffset * 2.0f);

			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - edgeOffset * 3.0f);

			static std::string searchedString;

			//if (s_ActivateSearchWidget)
			//{
			//	ImGui::SetKeyboardFocusHere();
			//	s_ActivateSearchWidget = false;
			//}

			ImGuiEx::Widgets::SearchWidget(searchedString);

			ImGui::Spacing();
			ImGui::Spacing();

			// Bone list
			//----------

			ImGuiEx::ScopedStyle cellPadding(ImGuiStyleVar_CellPadding, ImVec2(4.0f, 0.0f));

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
				if (ImGui::BeginTable("##BoneHierarchy-Table", numColumns, tableFlags, ImVec2(ImGui::GetContentRegionAvail())))
				{

					ImGui::TableSetupColumn("Label");
					ImGui::TableSetupColumn("Type");
					ImGui::TableSetupColumn("Visibility");

					// Headers
					{
						const ImU32 colActive = ImGuiEx::ColourWithMultipliedValue(Colors::Theme::groupHeader, 1.2f);
						ImGuiEx::ScopedColourStack headerColours(
							ImGuiCol_HeaderHovered, colActive,
							ImGuiCol_HeaderActive, colActive
						);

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
						ImGuiEx::ScopedColourStack entitySelection(
							ImGuiCol_Header, IM_COL32_DISABLE,
							ImGuiCol_HeaderHovered, IM_COL32_DISABLE,
							ImGuiCol_HeaderActive, IM_COL32_DISABLE
						);
						DrawBoneNode(skeleton, 0, searchedString);
					}

					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Spacing();
					ImGui::Dummy(ImVec2(0, 50.0f));

					//if (ImGui::BeginPopupContextWindow(nullptr, ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
					//{
					//	DrawEntityCreateMenu({});
					//	ImGui::EndPopup();
					//}

					ImGui::EndTable();
				}
			}

			//s_WindowBounds = ImGui::GetCurrentWindow()->Rect();
		}
		ImGui::End();
	}


	void AnimationEditor::DrawPropertiesPane(const Skeleton& skeleton)
	{
		ImGui::SetNextWindowClass(&m_WindowClass);
		if (ImGui::Begin("Properties##Animation", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollWithMouse))
		{
			ImGuiEx::BeginPropertyGrid();
			{
				ImGuiEx::ScopedDisable disableSkeletonSource;
				auto meshHandle = m_AnimationAsset->GetMeshHandle(); // note: this is the asset handle for the Mesh that contains the skeleton.  It is READ ONLY
				ImGuiEx::PropertyAssetReferenceError error;
				if (ImGuiEx::PropertyAssetReference<MeshSource>("Mesh", meshHandle, "", &error))
				{
					m_NeedsImport = true;
				}
			}

			if (ImGuiEx::Property("Extract Motion", m_IsExtractRootMotion, "If left unticked, the asset is used as-is without a root motion track.  If ticked, motion will be extracted per the following settings."))
			{
				m_NeedsImport = true;
			}

			{
				ImGuiEx::ScopedDisable disable(!m_IsExtractRootMotion);

				if (ImGuiEx::PropertyDropdown("From Bone", skeleton.GetBoneNames(), skeleton.GetNumBones(), &m_RootBoneIndex, "Which bone will motion be extracted from."))
				{
					m_NeedsImport = true;
				}

				if (ImGuiEx::Property("Root Translation Mask", m_RootTranslationMask, "These components of the selected bone's translation (in model-space) will be extracted."))
				{
					m_NeedsImport = true;
				}

				if (ImGuiEx::Property("Root Rotation Mask", m_RootRotationMask, "These components of the selected bone's rotation (in model-space) will be extracted."))
				{
					m_NeedsImport = true;
				}

				std::map<int, const std::string_view> options = { {0, "Use as root motion"}, {1, "Discard (animation will play in-place)"} };
				std::map<int, const std::string_view> optionsHelp = { {0, "The extracted motion will be used as the asset's root motion track."}, {1, "The extracted motion will be discarded.  This is useful to convert assets where the root bone moves to play 'in-place'."} };
				int rootMotionChosenOption = m_IsDiscardRootMotion ? 1 : 0;
				if (ImGuiEx::PropertyRadio("", rootMotionChosenOption, options, "", optionsHelp))
				{
					m_IsDiscardRootMotion = (rootMotionChosenOption == 1);
					m_NeedsImport = true;
				}
			}

			ImGuiEx::EndPropertyGrid();
		}
		ImGui::End();
	}
}
