#include "hzpch.h"
#include "Scene.h"

#include "Components.h"
#include "CopyableComponents.h"
#include "Entity.h"
#include "Prefab.h"
#include "SceneSerializer.h"

#ifdef HZ_HEADLESS
#include "Hazel/Animation/AnimationGraphAsset.h"
#else
#include "Hazel/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAsset.h"
#endif

#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Core/Application.h"
#include "Hazel/Core/Events/EditorEvents.h"
#include "Hazel/Debug/Profiler.h"
#include "Hazel/Math/Math.h"
#include "Hazel/Physics/PhysicsSystem.h"
#include "Hazel/Physics/PhysicsScene.h"
#include "Hazel/Physics2D/Physics2D.h"
#include "Hazel/Reflection/TypeName.h"
#include "Hazel/Renderer/SceneRenderer.h"
#include "Hazel/Script/ScriptEngine.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

// Box2D
#include <box2d/box2d.h>

#ifndef HZ_HEADLESS
#include "Hazel/Audio/AudioEngine.h"
#include "Hazel/Audio/AudioScene.h"
#if HZ_HAS_SPATIAL_AUDIO
#include "Hazel/Audio/SpatialAudio/SpatialAudioScene.h"  
#endif // HZ_HAS_SPATIAL_AUDIO

#include "Hazel/Editor/SelectionManager.h"

#include "Hazel/Renderer/Renderer.h"
#include "Hazel/Renderer/SceneRenderer.h"
#include "Hazel/Renderer/Renderer2D.h"

#include <assimp/scene.h>
#endif

namespace Hazel {
	std::unordered_map<UUID, Scene*> s_ActiveScenes;

	struct SceneComponent
	{
		UUID SceneID;
	};

	struct PhysicsSceneComponent
	{
		Ref<PhysicsScene> PhysicsWorld = nullptr;
	};


	Scene::Scene(const std::string& name, bool isEditorScene, bool initalize)
		: m_Name(name), m_IsEditorScene(isEditorScene)
	{
		m_SceneEntity = m_Registry.create();
		m_Registry.emplace<SceneComponent>(m_SceneEntity, m_SceneID);
		s_ActiveScenes[m_SceneID] = this;

		if (!initalize)
			return;

		// entt construct/destroy signals
		// Components with signals registered here should be explicitly removed from the entity
		// in DestroyEntity() _before_ the entity is itself destroyed.  This ensures that the on_destroy()
		// handlers will be called before the entity is destroyed (in particular before the entity's
		// IDComponent and TransformComponent are destroyed)
		m_Registry.on_construct<MeshColliderComponent>().connect<&Scene::OnMeshColliderComponentConstruct>(this);
		m_Registry.on_destroy<ScriptComponent>().connect<&Scene::OnScriptComponentDestroy>(this);

		// This might not be the the best way, but Audio Engine needs to keep track of all audio component
		// to have an easy way to lookup a component associated with active sound.
		HZ_NOT_HEADLESS(m_Registry.on_construct<AudioComponent>().connect<&Scene::OnAudioComponentConstruct>(this));
		HZ_NOT_HEADLESS(m_Registry.on_destroy<AudioComponent>().connect<&Scene::OnAudioComponentDestroy>(this));

#if HZ_HAS_SPATIAL_AUDIO
		HZ_NOT_HEADLESS(GetComponentSignal<RoomSpaceComponent>(SignalType::Added).Add<&Scene::OnRoomComponentConstruct>(this));
		HZ_NOT_HEADLESS(GetComponentSignal<RoomSpaceComponent>(SignalType::Removed).Add<&Scene::OnRoomComponentDestroy>(this));

		HZ_NOT_HEADLESS(GetComponentSignal<LateReverbComponent>(SignalType::Added).Add<&Scene::OnLateReverbComponentConstruct>(this));
		HZ_NOT_HEADLESS(GetComponentSignal<LateReverbComponent>(SignalType::Removed).Add<&Scene::OnLateReverbComponentDestroy>(this));

		HZ_NOT_HEADLESS(GetComponentSignal<SourceReflectionComponent>(SignalType::Added).Add<&Scene::OnSourceReflectionConstruct>(this));
		HZ_NOT_HEADLESS(GetComponentSignal<SourceReflectionComponent>(SignalType::Removed).Add<&Scene::OnSourceReflectionDestroy>(this));

#endif // HZ_HAS_SPATIAL_AUDIO
		if (!m_IsEditorScene)
		{
			// RUNTIME ONLY
			m_Registry.on_construct<RigidBody2DComponent>().connect<&Scene::OnRigidBody2DComponentConstruct>(this);
			m_Registry.on_destroy<RigidBody2DComponent>().connect<&Scene::OnRigidBody2DComponentDestroy>(this);
			m_Registry.on_construct<BoxCollider2DComponent>().connect<&Scene::OnBoxCollider2DComponentConstruct>(this);
			m_Registry.on_construct<CircleCollider2DComponent>().connect<&Scene::OnCircleCollider2DComponentConstruct>(this);
			m_Registry.on_construct<RigidBodyComponent>().connect<&Scene::OnRigidBodyComponentConstruct>(this);
			m_Registry.on_destroy<RigidBodyComponent>().connect<&Scene::OnRigidBodyComponentDestroy>(this);
			m_Registry.on_construct<CharacterControllerComponent>().connect<&Scene::OnCharacterControllerComponentConstruct>(this);
			m_Registry.on_destroy<CharacterControllerComponent>().connect<&Scene::OnCharacterControllerComponentDestroy>(this);
		}

		// TODO (0x): For now the box2d world must always exist.  Change this so that we only create the box2d world if/when simulating physics
		//            Also, use entt registry context for this rather than the slightly hacky "scene entity"
		Box2DWorldComponent& b2dWorld = m_Registry.emplace<Box2DWorldComponent>(m_SceneEntity, std::make_unique<b2World>(b2Vec2{ 0.0f, -9.8f }));
		b2dWorld.World->SetContactListener(&b2dWorld.ContactListener);
	}

	Scene::~Scene()
	{
		HZ_CORE_ASSERT(!m_IsPlaying && !m_ShouldSimulate); // stop the scene before destroying it

		// NOTE(Peter): **VERY** ugly hack around SkyLight GPU leaks
		auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);
		for (auto entity : lights)
		{
			auto [transformComponent, skyLightComponent] = lights.get<TransformComponent, SkyLightComponent>(entity);
			if (AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
				AssetManager::RemoveAsset(skyLightComponent.SceneEnvironment);
		}

		// Destroy all entities one by one rather than calling m_Registry.clear()
		// This ensures component on_destroy signals are fired in the correct order.
		// Note that the scene entity does not have an IDComponent, so it will not
		// be destroyed here.
		for (auto entity : GetAllEntitiesWith<IDComponent>())
		{
			DestroyEntity({ entity, this }, true, false);
		}

		// Destroy anything that's left (should be just the scene entity)
		m_Registry.clear();

		m_Registry.on_construct<MeshColliderComponent>().disconnect(this);
		m_Registry.on_destroy<ScriptComponent>().disconnect(this);
		HZ_NOT_HEADLESS(m_Registry.on_construct<AudioComponent>().disconnect(this));
		HZ_NOT_HEADLESS(m_Registry.on_destroy<AudioComponent>().disconnect(this));
		if (!m_IsEditorScene)
		{
			// RUNTIME ONLY
			m_Registry.on_construct<RigidBody2DComponent>().disconnect(this);
			m_Registry.on_destroy<RigidBody2DComponent>().disconnect(this);
			m_Registry.on_construct<BoxCollider2DComponent>().disconnect(this);
			m_Registry.on_construct<CircleCollider2DComponent>().disconnect(this);
			m_Registry.on_construct<RigidBodyComponent>().disconnect(this);
			m_Registry.on_destroy<RigidBodyComponent>().disconnect(this);
			m_Registry.on_construct<CharacterControllerComponent>().disconnect(this);
			m_Registry.on_destroy<CharacterControllerComponent>().disconnect(this);
		}

		s_ActiveScenes.erase(m_SceneID);
		HZ_NOT_HEADLESS(MiniAudioEngine::OnSceneDestruct(m_SceneID));
	}


	// Merge OnUpdate/Render into one function?
	void Scene::OnUpdateRuntime(Timestep ts)
	{
		HZ_PROFILE_FUNC();

		ts = ts * m_TimeScale;

		// Box2D physics
		auto sceneView = m_Registry.view<Box2DWorldComponent>();
		auto& box2DWorld = m_Registry.get<Box2DWorldComponent>(sceneView.front()).World;
		int32_t velocityIterations = 6;
		int32_t positionIterations = 2;
		{
			HZ_PROFILE_SCOPE("Box2DWorld::Step");
			box2DWorld->Step(ts, velocityIterations, positionIterations);
		}

		{
			auto view = m_Registry.view<RigidBody2DComponent>();
			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& rb2d = e.GetComponent<RigidBody2DComponent>();

				if (rb2d.RuntimeBody == nullptr)
					continue;

				b2Body* body = static_cast<b2Body*>(rb2d.RuntimeBody);

				auto& position = body->GetPosition();
				auto& transform = e.GetComponent<TransformComponent>();
				transform.Translation.x = position.x;
				transform.Translation.y = position.y;
				glm::vec3 rotation = transform.GetRotationEuler();
				rotation.z = body->GetAngle();
				transform.SetRotationEuler(rotation);
			}
		}

		auto physicsScene = GetPhysicsScene();

		if (m_ShouldSimulate)
		{

			if (m_IsPlaying)
			{
				auto view = m_Registry.view<ScriptComponent>();
				const auto& scriptEngine = ScriptEngine::GetInstance();
				{
					HZ_PROFILE_SCOPE("Scene::OnUpdate - C# OnUpdate");
					for (auto scriptEntityID : view)
					{
						auto& scriptComponent = view.get<ScriptComponent>(scriptEntityID);

						Entity entity = { scriptEntityID, this };
						if (!scriptEngine.IsValidScript(entity.Domain(), scriptComponent.ScriptID) || !scriptComponent.Instance.IsValid())
						{
							HZ_CORE_ERROR("Entity {} has invalid script!", Entity(scriptEntityID, this).GetComponent<TagComponent>().Tag);
							continue;
						}

						scriptComponent.Instance.Invoke<float>("OnUpdate", ts);
					}
				}
			}

			// Physics after scripts, ensures that physics timestep is same as what the scripts saw.
			{
				Timer timer;
				physicsScene->Simulate(ts);
				m_PerformanceTimers.PhysicsStep = timer.ElapsedMillis();
			}

			// Late update after physics. Be aware that this means that if late update scripts moves physics objects, physics is not going to see
			// this until next frame (which may have a slightly different timestep).
			if(m_IsPlaying)
			{
				auto view = m_Registry.view<ScriptComponent>();
				const auto& scriptEngine = ScriptEngine::GetInstance();
				{
					HZ_PROFILE_SCOPE("Scene::OnUpdate - C# OnLateUpdate");
					Timer timer;

					for (auto scriptEntityID : view)
					{
						auto& scriptComponent = view.get<ScriptComponent>(scriptEntityID);

						Entity entity = { scriptEntityID, this };
						if (!scriptEngine.IsValidScript(entity.Domain(), scriptComponent.ScriptID))
						{
							continue;
						}

						scriptComponent.Instance.Invoke<float>("OnLateUpdate", ts);
					}
					m_PerformanceTimers.ScriptLateUpdate = timer.ElapsedMillis();
				}

				for (auto&& fn : m_PostUpdateQueue)
					fn();
				m_PostUpdateQueue.clear();
			}

			// Note (0x): It's an open question whether animation should happen before or after physics update.
			//            Most likely it needs to be both (some parts before, some parts after).
			UpdateAnimation(ts, true, nullptr);
		}

#ifndef HZ_HEADLESS
		std::optional<TransformComponent> audioListenerTransform;
		AudioSceneSubsystem::SceneUpdate(ts, *this, audioListenerTransform);
#if HZ_HAS_SPATIAL_AUDIO
		if (audioListenerTransform)
			SpatialAudioSceneSubsystem::SceneUpdate(ts, *this, *audioListenerTransform);
#endif // HZ_HAS_SPATIAL_AUDIO
#endif // HZ_HEADLESS
	}

	void Scene::OnUpdateEditor(Timestep ts)
	{
		HZ_PROFILE_FUNC();
		UpdateAnimation(ts, false, [](void*, Identifier) {});
	}

#ifndef HZ_HEADLESS
	void Scene::OnRenderRuntime(Ref<SceneRenderer> renderer)
	{
		Entity cameraEntity = GetMainCameraEntity();
		if (!cameraEntity)
		{
			HZ_CORE_WARN_TAG("Scene", "Scene {} has no active camera", m_Name);
			return;
		}

		OnRenderCameraEntityRuntime(renderer, cameraEntity, m_ViewportLeft, m_ViewportTop, m_ViewportRight, m_ViewportBottom);
	}

	void Scene::OnRenderCameraEntityRuntime(Ref<SceneRenderer> renderer, Entity& entity, uint32_t viewportLeft, uint32_t viewportTop, uint32_t viewportRight, uint32_t viewportBottom)
	{
		HZ_PROFILE_FUNC();

		/////////////////////////////////////////////////////////////////////
		// RENDER 3D SCENE
		/////////////////////////////////////////////////////////////////////
		glm::mat4 cameraViewMatrix = glm::inverse(GetWorldSpaceTransformMatrix(entity));
		HZ_CORE_ASSERT(entity, "Scene does not contain any cameras!");
		SceneCamera& camera = entity.GetComponent<CameraComponent>();
		camera.SetViewportBounds(viewportLeft, viewportTop, viewportRight, viewportBottom);

		// Process lights
		{
			m_LightEnvironment = LightEnvironment();
			// Directional Lights
			{
				auto lights = m_Registry.group<DirectionalLightComponent>(entt::get<TransformComponent>);
				uint32_t directionalLightIndex = 0;
				for (auto entity : lights)
				{
					auto [transformComponent, lightComponent] = lights.get<TransformComponent, DirectionalLightComponent>(entity);
					glm::vec3 direction = -glm::normalize(glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
					HZ_CORE_VERIFY(directionalLightIndex < LightEnvironment::MaxDirectionalLights, "More than {} directional lights in scene!", LightEnvironment::MaxDirectionalLights);
					m_LightEnvironment.DirectionalLights[directionalLightIndex++] =
					{
						direction,
						lightComponent.Radiance,
						lightComponent.Intensity,
						lightComponent.ShadowAmount,
						lightComponent.CastShadows,
					};
				}
				// Point Lights
				{
					auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
					m_LightEnvironment.PointLights.resize(pointLights.size());
					uint32_t pointLightIndex = 0;
					for (auto e : pointLights)
					{
						Entity entity(e, this);
						auto [transformComponent, lightComponent] = pointLights.get<TransformComponent, PointLightComponent>(e);
						auto transform = GetWorldSpaceTransform(entity);
						m_LightEnvironment.PointLights[pointLightIndex++] = {
							transform.Translation,
							lightComponent.Intensity,
							lightComponent.Radiance,
							lightComponent.MinRadius,
							lightComponent.Radius,
							lightComponent.Falloff,
							lightComponent.LightSize,
							lightComponent.CastsShadows,
						};
					}
				}
				// Spot Lights
				{
					auto spotLights = m_Registry.group<SpotLightComponent>(entt::get<TransformComponent>);
					m_LightEnvironment.SpotLights.resize(spotLights.size());
					uint32_t spotLightIndex = 0;
					for (auto e : spotLights)
					{
						Entity entity(e, this);
						auto [transformComponent, lightComponent] = spotLights.get<TransformComponent, SpotLightComponent>(e);
						auto transform = GetWorldSpaceTransform(entity);
						glm::vec3 direction = glm::normalize(glm::rotate(transform.GetRotation(), glm::vec3(1.0f, 0.0f, 0.0f)));

						m_LightEnvironment.SpotLights[spotLightIndex++] = {
							transform.Translation,
							lightComponent.Intensity,
							direction,
							lightComponent.AngleAttenuation,
							lightComponent.Radiance,
							lightComponent.Range,
							lightComponent.Angle,
							lightComponent.Falloff,
							lightComponent.SoftShadows,
							{},
							lightComponent.CastsShadows
						};
					}
				}
			}
		}

		// TODO: only one sky light at the moment!
		{
			auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);

			for (auto entity : lights)
			{
				auto [transformComponent, skyLightComponent] = lights.get<TransformComponent, SkyLightComponent>(entity);
				if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
				{
					Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(skyLightComponent.TurbidityAzimuthInclination.x, skyLightComponent.TurbidityAzimuthInclination.y, skyLightComponent.TurbidityAzimuthInclination.z);
					skyLightComponent.SceneEnvironment = AssetManager::AddMemoryOnlyAsset(Ref<Environment>::Create(preethamEnv, preethamEnv));
				}

				m_Environment = AssetManager::GetAssetAsync<Environment>(skyLightComponent.SceneEnvironment);
				m_EnvironmentIntensity = skyLightComponent.Intensity;
				m_SkyboxLod = skyLightComponent.Lod;
			}

			bool invalidSkyLight = !m_Environment || lights.empty();

			if (invalidSkyLight)
			{
				m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());
				m_EnvironmentIntensity = 0.0f;
				m_SkyboxLod = 1.0f;
			}
		}

		renderer->SetScene(this);
		renderer->BeginScene({ camera, cameraViewMatrix, camera.GetPerspectiveNearClip(), camera.GetPerspectiveFarClip(), camera.GetRadPerspectiveVerticalFOV() });

		// Render Static Meshes
		{
			auto entities = GetAllEntitiesWith<StaticMeshComponent>();
			for (auto entity : entities)
			{
				HZ_PROFILE_SCOPE("Scene-SubmitStaticMesh");
				auto& staticMeshComponent = entities.get<StaticMeshComponent>(entity);
				if (!staticMeshComponent.Visible)
					continue;

				if (auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh); staticMesh)
				{
					if (auto meshSource = AssetManager::GetAsset<MeshSource>(staticMesh->GetMeshSource()); meshSource)
					{
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
						renderer->SubmitStaticMesh(staticMesh, meshSource, staticMeshComponent.MaterialTable, transform);
					}
				}
			}
		}

		// Tile Renderer
		{
			auto entities = GetAllEntitiesWith<TileRendererComponent>();
			for (auto entity : entities)
			{
				auto& tileRendererComponent = entities.get<TileRendererComponent>(entity);

				AsyncAssetResult<StaticMesh> staticMeshResult = AssetManager::GetAssetAsync<StaticMesh>(tileRendererComponent.StaticMesh);
				if (staticMeshResult)
				{
					Ref<StaticMesh> staticMesh = staticMeshResult;
					AsyncAssetResult<MeshSource> meshSourceResult = AssetManager::GetAssetAsync<MeshSource>(staticMesh->GetMeshSource());
					if (meshSourceResult)
					{
						Ref<MeshSource> meshSource = meshSourceResult;
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

						for (uint32_t z = 0; z < tileRendererComponent.Height; z++)
						{
							for (uint32_t x = 0; x < tileRendererComponent.Width; x++)
							{
								glm::mat4 tileTransform = glm::translate(transform, glm::vec3(x, 0, z));

								int materialID = tileRendererComponent.MaterialIDs[x + z * tileRendererComponent.Width];
								Ref<MaterialTable> materialTable = materialID < tileRendererComponent.Materials.size()
									? tileRendererComponent.Materials[materialID] : tileRendererComponent.Materials[0];

								renderer->SubmitStaticMesh(staticMesh, meshSource, materialTable, tileTransform);
							}
						}
					}
				}
			}
		}

		// Render Dynamic Meshes
		{
			auto entities = GetAllEntitiesWith<SubmeshComponent>();
			for (auto entity : entities)
			{
				HZ_PROFILE_SCOPE("Scene-SubmitDynamicMesh");
				auto meshComponent = entities.get<SubmeshComponent>(entity);
				if (!meshComponent.Visible)
					continue;

				if(auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh); mesh)
				{
					if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
					{
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);
						renderer->SubmitMesh(mesh, meshSource, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, meshSource));
					}
				}
			}
		}

		RenderAnimationDebug(renderer, true);
		RenderPhysicsDebug(renderer, true);

		renderer->EndScene();
		/////////////////////////////////////////////////////////////////////
		// Render 2D
		if (renderer->GetFinalPassImage())
		{
			Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();
			Ref<Renderer2D> screenSpaceRenderer2D = renderer->GetScreenSpaceRenderer2D();

			bool hasScreenSpaceTextEntities = false;
			bool hasScreenSpaceSpriteEntities = false;

			renderer2D->ResetStats();
			renderer2D->BeginScene(camera.GetProjectionMatrix() * cameraViewMatrix, cameraViewMatrix);
			renderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());
			{
				auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
				for (auto entity : view)
				{
					Entity e = Entity(entity, this);
					auto [transformComponent, spriteRendererComponent] = view.get<TransformComponent, SpriteRendererComponent>(entity);

					// Defer screen space elements to next pass
					if (spriteRendererComponent.ScreenSpace)
					{
						hasScreenSpaceSpriteEntities = true;
						continue;
					}

					if (spriteRendererComponent.Texture)
					{
						if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
						{
							Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
							renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture, spriteRendererComponent.TilingFactor,
							spriteRendererComponent.Color, spriteRendererComponent.UVStart, spriteRendererComponent.UVEnd);
						}
					}
					else
					{
						renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), spriteRendererComponent.Color);
					}
				}

				auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
				for (auto entity : group)
				{
					auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);

					// Defer screen space elements to next pass
					if (textComponent.ScreenSpace)
					{
						hasScreenSpaceTextEntities = true;
						continue;
					}

					Entity e = Entity(entity, this);
					auto font = Font::GetFontAssetForTextComponent(textComponent);
					renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
				}
			}

			// Save line width
			float lineWidth = renderer2D->GetLineWidth();

			// Debug Renderer
			{
				Ref<DebugRenderer> debugRenderer = renderer->GetDebugRenderer();
				auto& renderQueue = debugRenderer->GetRenderQueue();
				for (auto&& func : renderQueue)
					func(renderer2D);

				debugRenderer->ClearRenderQueue();
			}

			Render2DPhysicsDebug(renderer, renderer2D, true);

			renderer2D->EndScene();

			if (hasScreenSpaceTextEntities || hasScreenSpaceSpriteEntities)
			{
				// Render screen space elements
				screenSpaceRenderer2D->ResetStats();
				screenSpaceRenderer2D->BeginScene(renderer->GetScreenSpaceProjectionMatrix(), glm::mat4(1.0f));
				screenSpaceRenderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());

				if (hasScreenSpaceTextEntities)
				{
					auto view = m_Registry.view<TransformComponent, TextComponent>();
					for (auto entity : view)
					{
						auto [transformComponent, textComponent] = view.get<TransformComponent, TextComponent>(entity);
						// Already rendered non-screenspace elements
						if (!textComponent.ScreenSpace)
							continue;

						Entity e = Entity(entity, this);
						auto font = Font::GetFontAssetForTextComponent(textComponent);

						if (textComponent.DropShadow)
						{
							TransformComponent wsTransform = GetWorldSpaceTransform(e);
							glm::mat4 scale = glm::scale(glm::mat4(1.0f), wsTransform.Scale);
							glm::mat4 transformShadow = glm::translate(glm::mat4(1.0f), { wsTransform.Translation.x + textComponent.ShadowDistance, wsTransform.Translation.y - textComponent.ShadowDistance, wsTransform.Translation.z + 0.01f }) * scale;
							screenSpaceRenderer2D->DrawString(textComponent.TextString, font, transformShadow, textComponent.MaxWidth, textComponent.ShadowColor, textComponent.LineSpacing, textComponent.Kerning);
						}
						screenSpaceRenderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
					}
				}

				if (hasScreenSpaceSpriteEntities)
				{
					auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
					for (auto entity : view)
					{
						auto [transformComponent, spriteRendererComponent] = view.get<TransformComponent, SpriteRendererComponent>(entity);

						// Already rendered non-screenspace elements
						if (!spriteRendererComponent.ScreenSpace)
							continue;

						Entity e = Entity(entity, this);
						if (spriteRendererComponent.Texture)
						{
							if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
							{
								Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
								screenSpaceRenderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture, spriteRendererComponent.TilingFactor,
									spriteRendererComponent.Color, spriteRendererComponent.UVStart, spriteRendererComponent.UVEnd);
							}
						}
						else
						{
							screenSpaceRenderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), spriteRendererComponent.Color);
						}
					}
				}

				screenSpaceRenderer2D->EndScene();

				// Restore line width (in case it was changed)
				screenSpaceRenderer2D->SetLineWidth(lineWidth);
			}

			// Restore line width (in case it was changed)
			renderer2D->SetLineWidth(lineWidth);
		}
	}

	void Scene::OnRenderEditor(Ref<SceneRenderer> renderer, const EditorCamera& editorCamera)
	{
		HZ_PROFILE_FUNC();

		/////////////////////////////////////////////////////////////////////
		// RENDER 3D SCENE
		/////////////////////////////////////////////////////////////////////

		// Lighting
		{
			m_LightEnvironment = LightEnvironment();
			//Directional Lights
			{
				auto dirLights = m_Registry.group<DirectionalLightComponent>(entt::get<TransformComponent>);
				uint32_t directionalLightIndex = 0;
				for (auto entity : dirLights)
				{
					if (directionalLightIndex >= LightEnvironment::MaxDirectionalLights)
						break;

					auto [transformComponent, lightComponent] = dirLights.get<TransformComponent, DirectionalLightComponent>(entity);
					glm::vec3 direction = -glm::normalize(glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
					m_LightEnvironment.DirectionalLights[directionalLightIndex++] =
					{
						direction,
						lightComponent.Radiance,
						lightComponent.Intensity,
						lightComponent.ShadowAmount,
						lightComponent.CastShadows
					};
				}
			}
			// Point Lights
			{
				auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.PointLights.resize(pointLights.size());
				uint32_t pointLightIndex = 0;
				for (auto entity : pointLights)
				{
					auto [transformComponent, lightComponent] = pointLights.get<TransformComponent, PointLightComponent>(entity);
					auto transform = GetWorldSpaceTransform(Entity(entity, this));
					m_LightEnvironment.PointLights[pointLightIndex++] = {
						transform.Translation,
						lightComponent.Intensity,
						lightComponent.Radiance,
						lightComponent.MinRadius,
						lightComponent.Radius,
						lightComponent.Falloff,
						lightComponent.LightSize,
						lightComponent.CastsShadows,
					};

				}
			}
			// Spot Lights
			{
				auto spotLights = m_Registry.group<SpotLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.SpotLights.resize(spotLights.size());
				uint32_t spotLightIndex = 0;
				for (auto e : spotLights)
				{
					Entity entity(e, this);
					auto [transformComponent, lightComponent] = spotLights.get<TransformComponent, SpotLightComponent>(e);
					auto transform = entity.HasComponent<RigidBodyComponent>() ? entity.Transform() : GetWorldSpaceTransform(entity);
					glm::vec3 direction = glm::normalize(glm::rotate(transform.GetRotation(), glm::vec3(1.0f, 0.0f, 0.0f)));

					m_LightEnvironment.SpotLights[spotLightIndex++] = {
						transform.Translation,
						lightComponent.Intensity,
						direction,
						lightComponent.AngleAttenuation,
						lightComponent.Radiance,
						lightComponent.Range,
						lightComponent.Angle,
						lightComponent.Falloff,
						lightComponent.SoftShadows,
						{},
						lightComponent.CastsShadows
					};
				}
			}
		}

		{
			auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);

			for (auto entity : lights)
			{
				auto [transformComponent, skyLightComponent] = lights.get<TransformComponent, SkyLightComponent>(entity);

				if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
				{
					Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(skyLightComponent.TurbidityAzimuthInclination.x, skyLightComponent.TurbidityAzimuthInclination.y, skyLightComponent.TurbidityAzimuthInclination.z);
					skyLightComponent.SceneEnvironment = AssetManager::AddMemoryOnlyAsset(Ref<Environment>::Create(preethamEnv, preethamEnv));
				}

				m_Environment = AssetManager::GetAssetAsync<Environment>(skyLightComponent.SceneEnvironment);

				m_EnvironmentIntensity = skyLightComponent.Intensity;
				m_SkyboxLod = skyLightComponent.Lod;
			}

			bool invalidSkyLight = !m_Environment || lights.empty();

			if (invalidSkyLight)
			{
				m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());
				m_EnvironmentIntensity = 0.0f;
				m_SkyboxLod = 1.0f;
			}
		}

		renderer->SetScene(this);
		renderer->BeginScene({ editorCamera, editorCamera.GetViewMatrix(), editorCamera.GetNearClip(), editorCamera.GetFarClip(), editorCamera.GetVerticalFOV() });

		// Render Static Meshes
		{
			auto entities = GetAllEntitiesWith<StaticMeshComponent>();
			for (auto entity : entities)
			{
				auto& staticMeshComponent = entities.get<StaticMeshComponent>(entity);
				if (!staticMeshComponent.Visible)
					continue;

				AsyncAssetResult<StaticMesh> staticMeshResult = AssetManager::GetAssetAsync<StaticMesh>(staticMeshComponent.StaticMesh);
				if (staticMeshResult)
				{
					Ref<StaticMesh> staticMesh = staticMeshResult;
					AsyncAssetResult<MeshSource> meshSourceResult = AssetManager::GetAssetAsync<MeshSource>(staticMesh->GetMeshSource());
					if (meshSourceResult)
					{
						Ref<MeshSource> meshSource = meshSourceResult;
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

						if (SelectionManager::IsEntityOrAncestorSelected(e))
							renderer->SubmitSelectedStaticMesh(staticMesh, meshSource, staticMeshComponent.MaterialTable, transform);
						else
							renderer->SubmitStaticMesh(staticMesh, meshSource, staticMeshComponent.MaterialTable, transform);
					}
				}
			}
		}

		// Tile Renderer
		{
			auto entities = GetAllEntitiesWith<TileRendererComponent>();
			for (auto entity : entities)
			{
				auto& tileRendererComponent = entities.get<TileRendererComponent>(entity);

				AsyncAssetResult<StaticMesh> staticMeshResult = AssetManager::GetAssetAsync<StaticMesh>(tileRendererComponent.StaticMesh);
				if (staticMeshResult)
				{
					Ref<StaticMesh> staticMesh = staticMeshResult;
					AsyncAssetResult<MeshSource> meshSourceResult = AssetManager::GetAssetAsync<MeshSource>(staticMesh->GetMeshSource());
					if (meshSourceResult)
					{
						Ref<MeshSource> meshSource = meshSourceResult;
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

						for (uint32_t z = 0; z < tileRendererComponent.Height; z++)
						{
							for (uint32_t x = 0; x < tileRendererComponent.Width; x++)
							{
								glm::mat4 tileTransform = glm::translate(transform, glm::vec3(x, 0, z));

								size_t materialIndex = x + z * tileRendererComponent.Width;
								int materialID = materialIndex < tileRendererComponent.MaterialIDs.size() ? tileRendererComponent.MaterialIDs[materialIndex] : 0;
								Ref<MaterialTable> materialTable = materialID < tileRendererComponent.Materials.size() ? tileRendererComponent.Materials[materialID] : tileRendererComponent.Materials[0];
								renderer->SubmitStaticMesh(staticMesh, meshSource, materialTable, tileTransform);
							}
						}
					}
				}
			}
		}

		// Render Dynamic Meshes
		{
			auto entities = GetAllEntitiesWith<SubmeshComponent>();
			for (auto entity : entities)
			{
				auto& meshComponent = entities.get<SubmeshComponent>(entity);
				if (!meshComponent.Visible)
					continue;

				if (auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh); mesh)
				{
					if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
					{
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

						// TODO: Should we render (logically)
						if (SelectionManager::IsEntityOrAncestorSelected(e))
							renderer->SubmitSelectedMesh(mesh, meshSource, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, meshSource));
						else
							renderer->SubmitMesh(mesh, meshSource, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, meshSource));
					}
				}
			}
		}

		RenderAnimationDebug(renderer, false);
		RenderPhysicsDebug(renderer, false);

		renderer->EndScene();
		/////////////////////////////////////////////////////////////////////

		// Render 2D
		if (renderer->GetFinalPassImage())
		{
			Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();
			Ref<Renderer2D> screenSpaceRenderer2D = renderer->GetScreenSpaceRenderer2D();

			renderer2D->ResetStats();
			renderer2D->BeginScene(editorCamera.GetViewProjection(), editorCamera.GetViewMatrix());
			renderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());

			bool hasScreenSpaceTextEntities = false;
			bool hasScreenSpaceSpriteEntities = false;
			{
				auto srcView = m_Registry.view<TransformComponent, SpriteRendererComponent>();
				for (auto entity : srcView)
				{
					Entity e = Entity(entity, this);
					auto [transformComponent, spriteRendererComponent] = srcView.get<TransformComponent, SpriteRendererComponent>(entity);

					// Defer screen space elements to next pass
					if (spriteRendererComponent.ScreenSpace)
					{
						hasScreenSpaceSpriteEntities = true;
						continue;
					}

					if (spriteRendererComponent.Texture)
					{
						if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
						{
							Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
							renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture, spriteRendererComponent.TilingFactor,
							spriteRendererComponent.Color, spriteRendererComponent.UVStart, spriteRendererComponent.UVEnd);
						}
					}
					else
					{
						renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), spriteRendererComponent.Color);
					}
				}
				auto tcView = m_Registry.view<TransformComponent, TextComponent>();
				for (auto entity : tcView)
				{
					auto [transformComponent, textComponent] = tcView.get<TransformComponent, TextComponent>(entity);

					// Defer screen space elements to next pass
					if (textComponent.ScreenSpace)
					{
						hasScreenSpaceTextEntities = true;
						continue;
					}

					Entity e = Entity(entity, this);
					auto font = Font::GetFontAssetForTextComponent(textComponent);
					renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
				}
			}

			// Save line width
			float lineWidth = renderer2D->GetLineWidth();

			// Debug Renderer
			{
				Ref<DebugRenderer> debugRenderer = renderer->GetDebugRenderer();
				auto& renderQueue = debugRenderer->GetRenderQueue();
				for (auto&& func : renderQueue)
					func(renderer2D);

				debugRenderer->ClearRenderQueue();
			}

			Render2DPhysicsDebug(renderer, renderer2D, true);

			renderer2D->EndScene();
			// Restore line width (in case it was changed)
			renderer2D->SetLineWidth(lineWidth);

			if (hasScreenSpaceTextEntities || hasScreenSpaceSpriteEntities)
			{
				// Render screen space elements
				screenSpaceRenderer2D->ResetStats();
				screenSpaceRenderer2D->BeginScene(renderer->GetScreenSpaceProjectionMatrix(), glm::mat4(1.0f));
				screenSpaceRenderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());

				if (hasScreenSpaceTextEntities)
				{
					auto view = m_Registry.view<TransformComponent, TextComponent>();
					for (auto entity : view)
					{
						auto [transformComponent, textComponent] = view.get<TransformComponent, TextComponent>(entity);
						// Already rendered non-screenspace elements
						if (!textComponent.ScreenSpace)
							continue;

						Entity e = Entity(entity, this);
						auto font = Font::GetFontAssetForTextComponent(textComponent);

						if (textComponent.DropShadow)
						{
							TransformComponent wsTransform = GetWorldSpaceTransform(e);
							glm::mat4 scale = glm::scale(glm::mat4(1.0f), wsTransform.Scale);
							glm::mat4 transformShadow = glm::translate(glm::mat4(1.0f), { wsTransform.Translation.x + textComponent.ShadowDistance, wsTransform.Translation.y - textComponent.ShadowDistance, wsTransform.Translation.z + 0.01f }) * scale;
							screenSpaceRenderer2D->DrawString(textComponent.TextString, font, transformShadow, textComponent.MaxWidth, textComponent.ShadowColor, textComponent.LineSpacing, textComponent.Kerning);
						}
						screenSpaceRenderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
					}
				}

				if (hasScreenSpaceSpriteEntities)
				{
					auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
					for (auto entity : view)
					{
						auto [transformComponent, spriteRendererComponent] = view.get<TransformComponent, SpriteRendererComponent>(entity);

						// Already rendered non-screenspace elements
						if (!spriteRendererComponent.ScreenSpace)
							continue;

						Entity e = Entity(entity, this);
						if (spriteRendererComponent.Texture)
						{
							if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
							{
								Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
								screenSpaceRenderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture, spriteRendererComponent.TilingFactor,
									spriteRendererComponent.Color, spriteRendererComponent.UVStart, spriteRendererComponent.UVEnd);
							}
						}
						else
						{
							screenSpaceRenderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), spriteRendererComponent.Color);
						}
					}
				}

				screenSpaceRenderer2D->EndScene();

				// Restore line width (in case it was changed)
				screenSpaceRenderer2D->SetLineWidth(lineWidth);
			}

		}
	}


	void Scene::OnRenderSimulation(Ref<SceneRenderer> renderer, const EditorCamera& editorCamera)
	{
		HZ_PROFILE_FUNC();

		/////////////////////////////////////////////////////////////////////
		// RENDER 3D SCENE
		/////////////////////////////////////////////////////////////////////

		// Lighting
		{
			m_LightEnvironment = LightEnvironment();
			//Directional Lights
			{
				auto dirLights = m_Registry.group<DirectionalLightComponent>(entt::get<TransformComponent>);
				uint32_t directionalLightIndex = 0;
				for (auto entity : dirLights)
				{
					auto [transformComponent, lightComponent] = dirLights.get<TransformComponent, DirectionalLightComponent>(entity);
					glm::vec3 direction = -glm::normalize(glm::mat3(transformComponent.GetTransform()) * glm::vec3(1.0f));
					m_LightEnvironment.DirectionalLights[directionalLightIndex++] =
					{
						direction,
						lightComponent.Radiance,
						lightComponent.Intensity,
						lightComponent.ShadowAmount,
						lightComponent.CastShadows
					};
				}
			}
			// Point Lights
			{
				auto pointLights = m_Registry.group<PointLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.PointLights.resize(pointLights.size());
				uint32_t pointLightIndex = 0;
				for (auto e : pointLights)
				{
					Entity entity(e, this);
					auto [transformComponent, lightComponent] = pointLights.get<TransformComponent, PointLightComponent>(entity);
					auto transform = entity.HasComponent<RigidBodyComponent>() ? entity.Transform() : GetWorldSpaceTransform(entity);
					m_LightEnvironment.PointLights[pointLightIndex++] = {
						transform.Translation,
						lightComponent.Intensity,
						lightComponent.Radiance,
						lightComponent.MinRadius,
						lightComponent.Radius,
						lightComponent.Falloff,
						lightComponent.LightSize,
						lightComponent.CastsShadows,
					};

				}
			}
			// Spot Lights
			{
				auto spotLights = m_Registry.group<SpotLightComponent>(entt::get<TransformComponent>);
				m_LightEnvironment.SpotLights.resize(spotLights.size());
				uint32_t spotLightIndex = 0;
				for (auto e : spotLights)
				{
					Entity entity(e, this);
					auto [transformComponent, lightComponent] = spotLights.get<TransformComponent, SpotLightComponent>(e);
					auto transform = entity.HasComponent<RigidBodyComponent>() ? entity.Transform() : GetWorldSpaceTransform(entity);
					glm::vec3 direction = glm::normalize(glm::rotate(transform.GetRotation(), glm::vec3(1.0f, 0.0f, 0.0f)));

					m_LightEnvironment.SpotLights[spotLightIndex++] = {
						transform.Translation,
						lightComponent.Intensity,
						direction,
						lightComponent.AngleAttenuation,
						lightComponent.Radiance,
						lightComponent.Range,
						lightComponent.Angle,
						lightComponent.Falloff,
						lightComponent.SoftShadows,
						{},
						lightComponent.CastsShadows
					};
				}
			}
		}

		{
			auto lights = m_Registry.group<SkyLightComponent>(entt::get<TransformComponent>);
			if (lights.empty())
				m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());

			for (auto entity : lights)
			{
				auto [transformComponent, skyLightComponent] = lights.get<TransformComponent, SkyLightComponent>(entity);
				if (!AssetManager::IsAssetHandleValid(skyLightComponent.SceneEnvironment) && skyLightComponent.DynamicSky)
				{
					Ref<TextureCube> preethamEnv = Renderer::CreatePreethamSky(skyLightComponent.TurbidityAzimuthInclination.x, skyLightComponent.TurbidityAzimuthInclination.y, skyLightComponent.TurbidityAzimuthInclination.z);
					skyLightComponent.SceneEnvironment = AssetManager::AddMemoryOnlyAsset(Ref<Environment>::Create(preethamEnv, preethamEnv));
				}
				m_Environment = AssetManager::GetAsset<Environment>(skyLightComponent.SceneEnvironment);
				m_EnvironmentIntensity = skyLightComponent.Intensity;
				m_SkyboxLod = skyLightComponent.Lod;
			}

			if (!m_Environment)
			{
				m_Environment = Ref<Environment>::Create(Renderer::GetBlackCubeTexture(), Renderer::GetBlackCubeTexture());
				m_EnvironmentIntensity = 0.0f;
				m_SkyboxLod = 1.0f;
			}
		}

		auto group = m_Registry.group<SubmeshComponent>(entt::get<TransformComponent>);
		renderer->SetScene(this);
		renderer->BeginScene({ editorCamera, editorCamera.GetViewMatrix(), editorCamera.GetNearClip(), editorCamera.GetFarClip(), editorCamera.GetVerticalFOV() });

		// Render Static Meshes
		{
			auto entities = GetAllEntitiesWith<StaticMeshComponent>();
			for (auto entity : entities)
			{
				auto& staticMeshComponent = entities.get<StaticMeshComponent>(entity);
				if (!staticMeshComponent.Visible)
					continue;

				if (auto staticMesh = AssetManager::GetAsset<StaticMesh>(staticMeshComponent.StaticMesh); staticMesh)
				{
					if (auto meshSource = AssetManager::GetAsset<MeshSource>(staticMesh->GetMeshSource()); meshSource)
					{
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

						if (SelectionManager::IsEntityOrAncestorSelected(e))
							renderer->SubmitSelectedStaticMesh(staticMesh, meshSource, staticMeshComponent.MaterialTable, transform);
						else
							renderer->SubmitStaticMesh(staticMesh, meshSource, staticMeshComponent.MaterialTable, transform);
					}
				}
			}
		}

		// Tile Renderer
		{
			auto entities = GetAllEntitiesWith<TileRendererComponent>();
			for (auto entity : entities)
			{
				auto& tileRendererComponent = entities.get<TileRendererComponent>(entity);

				AsyncAssetResult<StaticMesh> staticMeshResult = AssetManager::GetAssetAsync<StaticMesh>(tileRendererComponent.StaticMesh);
				if (staticMeshResult)
				{
					Ref<StaticMesh> staticMesh = staticMeshResult;
					AsyncAssetResult<MeshSource> meshSourceResult = AssetManager::GetAssetAsync<MeshSource>(staticMesh->GetMeshSource());
					if (meshSourceResult)
					{
						Ref<MeshSource> meshSource = meshSourceResult;
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

						for (uint32_t z = 0; z < tileRendererComponent.Height; z++)
						{
							for (uint32_t x = 0; x < tileRendererComponent.Width; x++)
							{
								glm::mat4 tileTransform = glm::translate(transform, glm::vec3(x, 0, z));

								size_t materialIndex = x + z * tileRendererComponent.Width;
								int materialID = materialIndex < tileRendererComponent.MaterialIDs.size() ? tileRendererComponent.MaterialIDs[materialIndex] : 0;
								Ref<MaterialTable> materialTable = materialID < tileRendererComponent.Materials.size() ? tileRendererComponent.Materials[materialID] : tileRendererComponent.Materials[0];
								renderer->SubmitStaticMesh(staticMesh, meshSource, materialTable, tileTransform);
							}
						}
					}
				}
			}
		}

		// Render Dynamic Meshes
		{
			auto entities = GetAllEntitiesWith<SubmeshComponent>();
			for (auto entity : entities)
			{
				auto& meshComponent = entities.get<SubmeshComponent>(entity);
				if (!meshComponent.Visible)
					continue;

				if (auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh); mesh)
				{
					if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
					{
						Entity e = Entity(entity, this);
						glm::mat4 transform = GetWorldSpaceTransformMatrix(e);

						if (SelectionManager::IsEntityOrAncestorSelected(e))
							renderer->SubmitSelectedMesh(mesh, meshSource, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, meshSource));
						else
							renderer->SubmitMesh(mesh, meshSource, meshComponent.SubmeshIndex, meshComponent.MaterialTable, transform, GetModelSpaceBoneTransforms(meshComponent.BoneEntityIds, meshSource));
					}
				}
			}
		}

		RenderAnimationDebug(renderer, true);
		RenderPhysicsDebug(renderer, true);

		renderer->EndScene();

		// Render 2D
		if (renderer->GetFinalPassImage())
		{
			Ref<Renderer2D> renderer2D = renderer->GetRenderer2D();
			Ref<Renderer2D> screenSpaceRenderer2D = renderer->GetScreenSpaceRenderer2D();

			bool hasScreenSpaceEntities = false;

			renderer2D->ResetStats();
			renderer2D->BeginScene(editorCamera.GetViewProjection(), editorCamera.GetViewMatrix());
			renderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());
			{

				auto view = m_Registry.view<TransformComponent, SpriteRendererComponent>();
				for (auto entity : view)
				{
					Entity e = Entity(entity, this);
					auto [transformComponent, spriteRendererComponent] = view.get<TransformComponent, SpriteRendererComponent>(entity);
					if (spriteRendererComponent.Texture)
					{
						if (AssetManager::IsAssetHandleValid(spriteRendererComponent.Texture))
						{
							Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(spriteRendererComponent.Texture);
							renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), texture, spriteRendererComponent.TilingFactor,
							spriteRendererComponent.Color, spriteRendererComponent.UVStart, spriteRendererComponent.UVEnd);
						}
					}
					else
					{
						renderer2D->DrawQuad(GetWorldSpaceTransformMatrix(e), spriteRendererComponent.Color);
					}
				}
				auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
				for (auto entity : group)
				{
					auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);

					// Defer screen space elements to next pass
					if (textComponent.ScreenSpace)
					{
						hasScreenSpaceEntities = true;
						continue;
					}

					Entity e = Entity(entity, this);
					auto font = Font::GetFontAssetForTextComponent(textComponent);
					renderer2D->DrawString(textComponent.TextString, font, GetWorldSpaceTransformMatrix(e), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
				}
			}

			// Save line width
			float lineWidth = renderer2D->GetLineWidth();

			// Debug Renderer
			{
				Ref<DebugRenderer> debugRenderer = renderer->GetDebugRenderer();
				auto& renderQueue = debugRenderer->GetRenderQueue();
				for (auto&& func : renderQueue)
					func(renderer2D);

				debugRenderer->ClearRenderQueue();
			}

			Render2DPhysicsDebug(renderer, renderer2D, true);

			renderer2D->EndScene();

			if (hasScreenSpaceEntities)
			{
				// Render screen space elements
				screenSpaceRenderer2D->ResetStats();
				screenSpaceRenderer2D->BeginScene(renderer->GetScreenSpaceProjectionMatrix(), glm::mat4(1.0f));
				screenSpaceRenderer2D->SetTargetFramebuffer(renderer->GetExternalCompositeFramebuffer());

				{
					auto group = m_Registry.group<TransformComponent>(entt::get<TextComponent>);
					for (auto entity : group)
					{
						auto [transformComponent, textComponent] = group.get<TransformComponent, TextComponent>(entity);
						// Already rendered non-screenspace elements
						if (!textComponent.ScreenSpace)
							continue;

						Entity e = Entity(entity, this);
						auto font = Font::GetFontAssetForTextComponent(textComponent);

						if (textComponent.DropShadow)
						{
							glm::mat4 scale = glm::scale(glm::mat4(1.0f), transformComponent.Scale);
							glm::mat4 transformShadow = glm::translate(glm::mat4(1.0f), { transformComponent.Translation.x + textComponent.ShadowDistance, transformComponent.Translation.y - textComponent.ShadowDistance, transformComponent.Translation.z + 0.01f }) * scale;
							screenSpaceRenderer2D->DrawString(textComponent.TextString, font, transformShadow, textComponent.MaxWidth, textComponent.ShadowColor, textComponent.LineSpacing, textComponent.Kerning);
						}
						screenSpaceRenderer2D->DrawString(textComponent.TextString, font, transformComponent.GetTransform(), textComponent.MaxWidth, textComponent.Color, textComponent.LineSpacing, textComponent.Kerning);
					}
				}

				screenSpaceRenderer2D->EndScene();

				// Restore line width (in case it was changed)
				screenSpaceRenderer2D->SetLineWidth(lineWidth);
			}
		}
	}

	void Scene::RenderAnimationDebug(Ref<SceneRenderer> renderer, bool runtime)
	{
		if (!renderer->GetOptions().ShowAnimationDebug)
			return;

		if (SelectionManager::GetSelections(GetUUID()).empty())
			return;

		std::unordered_set<UUID> renderedEntities;

		for (UUID selectedEntityId : SelectionManager::GetSelections(GetUUID()))
		{
			Entity entity = GetEntityWithUUID(selectedEntityId);
			bool rendered = RenderSkeletonDebug(renderer, entity, renderedEntities, selectedEntityId);

			// Step up scene entity hierarchy until we successfully render some animation debug
			// In this way we will render the whole skeleton if, for example, the selected entity is a bone
			while (!rendered)
			{
				entity = entity.GetParent();
				if (!entity)
					break;

				rendered = RenderSkeletonDebug(renderer, entity, renderedEntities, selectedEntityId);
			}
		}
	}

	bool Scene::RenderSkeletonDebug(Ref<SceneRenderer> renderer, Entity entity, std::unordered_set<UUID> renderedEntities, UUID selectedEntityId)
	{
		if (renderedEntities.find(entity.GetUUID()) != renderedEntities.end())
			return true;

		bool rendered = false;
		if (entity.HasComponent<SubmeshComponent>())
		{
			const auto& mc = entity.GetComponent<SubmeshComponent>();
			if (auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh); mesh)
			{
				if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
				{
					rendered = true;
					const Skeleton* skeleton = meshSource->GetSkeleton();
					HZ_CORE_ASSERT(skeleton->GetNumBones() == mc.BoneEntityIds.size());

					for (uint32_t i = 0; i < skeleton->GetNumBones(); i++)
					{
						if (auto boneEntity = TryGetEntityWithUUID(mc.BoneEntityIds[i]); boneEntity)
						{
							TransformComponent boneTransform = GetWorldSpaceTransform(boneEntity);
#if 0
							// Render each bone using the "bone debug mesh"
							auto childBones = skeleton->GetChildBoneIndexes(i);
							renderer->SubmitAnimationDebugMesh(glm::scale(boneTransform.GetTransform(), glm::vec3{ skeleton->GetBoneLength(i) }), (boneEntity.GetUUID() == selectedEntityId));
#else
							// Render bones as simple lines

							uint32_t parentBoneIndex = skeleton->GetParentBoneIndex(i);
							if (parentBoneIndex != Skeleton::NullIndex)
							{
								Entity parentBoneEntity = GetEntityWithUUID(mc.BoneEntityIds[parentBoneIndex]);
								TransformComponent parentBoneTransform = GetWorldSpaceTransform(parentBoneEntity);

								renderer->GetDebugRenderer()->DrawLine(boneTransform.Translation, parentBoneTransform.Translation, glm::vec4{ 0.0f, 1.0f, 1.0f, 1.0f }, false);

								//// apply inverse bind and draw blue line back to result
								//// can be used to visually check that the inverse bind matrices are correct.

								//const auto& boneInfo = meshSource->GetBoneInfo(i);
								//if (boneInfo.BoneIndex != Skeleton::NullIndex)
								//{
								//
								//	auto offset = boneTransform.GetTransform() * boneInfo.InverseBindPose;
								//	glm::vec3 translation;
								//	glm::quat rotation;
								//	glm::vec3 scale;
								//	Math::DecomposeTransform(offset, translation, rotation, scale);
								//
								//	renderer->GetDebugRenderer()->DrawLine(boneTransform.Translation, translation, glm::vec4{ 0.0f, 0.0f, 1.0f, 1.0f }, true);
								//}
							}
#endif
						}
					}
				}
			}
		}

		for (UUID childId : entity.Children())
		{
			Entity childEntity = GetEntityWithUUID(childId);
			rendered |= RenderSkeletonDebug(renderer, childEntity, renderedEntities, selectedEntityId);
		}

		if (rendered)
			renderedEntities.insert(entity.GetUUID());

		return rendered;
	}


	void Scene::RenderPhysicsDebug(Ref<SceneRenderer> renderer, bool runtime)
	{
		if (!renderer->GetOptions().ShowPhysicsColliders)
			return;

		auto submitBoxCollider = [this, &renderer](Entity entity, Ref<StaticMesh> mesh, Ref<MeshSource> meshSource) {
			glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
			const auto& collider = entity.GetComponent<BoxColliderComponent>();
			glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), collider.HalfSize * 2.0f);
			renderer->SubmitPhysicsStaticDebugMesh(mesh, meshSource, transform * colliderTransform);
		};

		auto submitSphereCollider = [this, &renderer](Entity entity, Ref<StaticMesh> mesh, Ref<MeshSource> meshSource) {
			glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
			const auto& collider = entity.GetComponent<SphereColliderComponent>();
			glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f));
			renderer->SubmitPhysicsStaticDebugMesh(mesh, meshSource, transform * colliderTransform);
		};

		auto submitCapsuleCollider = [this, &renderer](Entity entity, Ref<StaticMesh> mesh, Ref<MeshSource> meshSource) {
			glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
			const auto& collider = entity.GetComponent<CapsuleColliderComponent>();
			glm::mat4 colliderTransform = glm::translate(glm::mat4(1.0), collider.Offset) * glm::scale(glm::mat4(1.0f), glm::vec3(collider.Radius * 2.0f, collider.HalfHeight * 2.0f, collider.Radius * 2.0f));
			renderer->SubmitPhysicsStaticDebugMesh(mesh, meshSource, transform * colliderTransform);
		};

		auto submitMeshCollider = [this, &renderer](Entity entity) {
			glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
			const auto& collider = entity.GetComponent<MeshColliderComponent>();

			if (Ref<MeshColliderAsset> colliderAsset = AssetManager::GetAsset<MeshColliderAsset>(collider.ColliderAsset); colliderAsset)
			{
				bool isSimpleCollider = colliderAsset->CollisionComplexity == ECollisionComplexity::UseComplexAsSimple ? false : true;
				if (Ref<Mesh> mesh = PhysicsSystem::GetMeshCache().GetDebugMesh(colliderAsset); mesh)
				{
					if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
					{
						renderer->SubmitPhysicsDebugMesh(mesh, meshSource, collider.SubmeshIndex, transform, isSimpleCollider);
					}
				}

				if (Ref<StaticMesh> staticMesh = PhysicsSystem::GetMeshCache().GetDebugStaticMesh(colliderAsset); staticMesh)
				{
					if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(staticMesh->GetMeshSource()); meshSource)
					{
						renderer->SubmitPhysicsStaticDebugMesh(staticMesh, meshSource, transform, isSimpleCollider);
					}
				}
			}
		};

		SceneRendererOptions::PhysicsColliderView colliderView = renderer->GetOptions().PhysicsColliderMode;
		if (colliderView == SceneRendererOptions::PhysicsColliderView::SelectedEntity)
		{
			if (SelectionManager::GetSelectionCount(GetUUID()) == 0)
				return;

			for (auto entityID : SelectionManager::GetSelections(GetUUID()))
			{
				Entity entity = GetEntityWithUUID(entityID);

				if (entity.HasComponent<BoxColliderComponent>())
				{
					if(Ref<StaticMesh> mesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetBoxDebugMesh()); mesh)
					{
						if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
						{
							submitBoxCollider(entity, mesh, meshSource);
						}
					}
				}

				if (entity.HasComponent<SphereColliderComponent>())
				{
					if (Ref<StaticMesh> mesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetSphereDebugMesh()); mesh)
					{
						if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
						{
							submitSphereCollider(entity, mesh, meshSource);
						}
					}
				}

				if (entity.HasComponent<CapsuleColliderComponent>())
				{
					if (Ref<StaticMesh> mesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetCapsuleDebugMesh()); mesh)
					{
						if (Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
						{
							submitCapsuleCollider(entity, mesh, meshSource);
						}
					}
				}

				if (entity.HasComponent<MeshColliderComponent>())
				{
					submitMeshCollider(entity);
				}
			}
		}
		else
		{
			if (Ref<StaticMesh> boxDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetBoxDebugMesh()); boxDebugMesh)
			{
				if (Ref<MeshSource> boxDebugMeshSource = AssetManager::GetAsset<MeshSource>(boxDebugMesh->GetMeshSource()); boxDebugMeshSource)
				{
					auto entities = GetAllEntitiesWith<BoxColliderComponent>();
					for (auto entity : entities)
					{
						submitBoxCollider({ entity, this }, boxDebugMesh, boxDebugMeshSource);
					}
				}
			}

			if (Ref<StaticMesh> sphereDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetSphereDebugMesh()); sphereDebugMesh)
			{
				if (Ref<MeshSource> sphereDebugMeshSource = AssetManager::GetAsset<MeshSource>(sphereDebugMesh->GetMeshSource()); sphereDebugMeshSource)
				{
					auto entities = GetAllEntitiesWith<SphereColliderComponent>();
					for (auto entity : entities)
					{
						submitSphereCollider({ entity, this }, sphereDebugMesh, sphereDebugMeshSource);
					}
				}
			}

			if (Ref<StaticMesh> capsuleDebugMesh = AssetManager::GetAsset<StaticMesh>(PhysicsSystem::GetMeshCache().GetCapsuleDebugMesh()); capsuleDebugMesh)
			{
				if (Ref<MeshSource> capsuleDebugMeshSource = AssetManager::GetAsset<MeshSource>(capsuleDebugMesh->GetMeshSource()); capsuleDebugMeshSource)
				{
					auto entities = GetAllEntitiesWith<CapsuleColliderComponent>();
					for (auto entity : entities)
					{
						submitCapsuleCollider({ entity, this }, capsuleDebugMesh, capsuleDebugMeshSource);
					}
				}
			}

			auto entities = GetAllEntitiesWith<MeshColliderComponent>();
			for (auto entity : entities)
			{
				submitMeshCollider({ entity, this });
			}
		}
	}

	void Scene::Render2DPhysicsDebug(Ref<SceneRenderer> renderer, Ref<Renderer2D> renderer2D, bool runtime)
	{
		if (!renderer->GetOptions().ShowPhysicsColliders)
			return;

		SceneRendererOptions::PhysicsColliderView colliderView = renderer->GetOptions().PhysicsColliderMode;

		if (colliderView == SceneRendererOptions::PhysicsColliderView::SelectedEntity)
		{
			if (SelectionManager::GetSelectionCount(GetUUID()) == 0)
				return;

			for (auto entityID : SelectionManager::GetSelections(GetUUID()))
			{
				Entity entity = GetEntityWithUUID(entityID);

				if (entity.HasComponent<BoxCollider2DComponent>())
				{
					const auto& tc = GetWorldSpaceTransform(entity);
					auto& bc2d = entity.GetComponent<BoxCollider2DComponent>();
					renderer2D->DrawRotatedRect(glm::vec2{ tc.Translation.x, tc.Translation.y } + bc2d.Offset, (2.0f * bc2d.Size) * glm::vec2(tc.Scale), tc.GetRotationEuler().z, { 0.25f, 0.6f, 1.0f, 1.0f });
				}

				if (entity.HasComponent<CircleCollider2DComponent>())
				{
					const auto& tc = GetWorldSpaceTransform(entity);
					auto& cc2d = entity.GetComponent<CircleCollider2DComponent>();
					renderer2D->DrawCircle(glm::vec3{ tc.Translation.x, tc.Translation.y, 0.0f } + glm::vec3(cc2d.Offset, 0.0f), glm::vec3(0.0f), cc2d.Radius * tc.Scale.x, { 0.25f, 0.6f, 1.0f, 1.0f });
				}
			}
		}
		else
		{
			{
				auto view = m_Registry.view<BoxCollider2DComponent>();
				for (auto entity : view)
				{
					Entity e = { entity, this };
					const auto& tc = GetWorldSpaceTransform(e);
					auto& bc2d = e.GetComponent<BoxCollider2DComponent>();
					renderer2D->DrawRotatedRect(glm::vec2{ tc.Translation.x, tc.Translation.y } + bc2d.Offset, (2.0f * bc2d.Size) * glm::vec2(tc.Scale), tc.GetRotationEuler().z, { 0.25f, 0.6f, 1.0f, 1.0f });
				}
			}

			{
				auto view = m_Registry.view<CircleCollider2DComponent>();
				for (auto entity : view)
				{
					Entity e = { entity, this };
					const auto& tc = GetWorldSpaceTransform(e);
					auto& cc2d = e.GetComponent<CircleCollider2DComponent>();
					renderer2D->DrawCircle(glm::vec3{ tc.Translation.x, tc.Translation.y, 0.0f } + glm::vec3(cc2d.Offset, 0.0f), glm::vec3(0.0f), cc2d.Radius * tc.Scale.x, { 0.25f, 0.6f, 1.0f, 1.0f });
				}
			}
		}
	}
#endif

	void Scene::OnEvent(Event& e)
	{
	}

	void Scene::OnRuntimeStart()
	{
		HZ_PROFILE_FUNC();
		HZ_CORE_INFO_TAG("Scene", "Starting scene {}", m_Name);

		m_IsPlaying = true;
		m_ShouldSimulate = true;

		HZ_NOT_HEADLESS(MiniAudioEngine::SetSceneContext(this));

		Ref<Scene> _this = this;
		Application::Get().DispatchEvent<ScenePreStartEvent, true>(_this);

		// Box2D physics
		// TODO (0x):  make box2d world consistent with 3d world  (e.g create it here, rather that getting it, also attach it to m_SceneEntity)
		auto sceneView = m_Registry.view<Box2DWorldComponent>();
		auto& world = m_Registry.get<Box2DWorldComponent>(sceneView.front()).World;
		{
			auto view = m_Registry.view<RigidBody2DComponent>();
			for (auto entity : view)
			{
				Entity e = { entity, this };
				UUID entityID = e.GetComponent<IDComponent>().ID;
				TransformComponent& transform = e.GetComponent<TransformComponent>();
				auto& rigidBody2D = m_Registry.get<RigidBody2DComponent>(entity);

				b2BodyDef bodyDef;
				if (rigidBody2D.BodyType == RigidBody2DComponent::Type::Static)
					bodyDef.type = b2_staticBody;
				else if (rigidBody2D.BodyType == RigidBody2DComponent::Type::Dynamic)
					bodyDef.type = b2_dynamicBody;
				else if (rigidBody2D.BodyType == RigidBody2DComponent::Type::Kinematic)
					bodyDef.type = b2_kinematicBody;
				bodyDef.position.Set(transform.Translation.x, transform.Translation.y);

				bodyDef.angle = transform.GetRotationEuler().z;

				b2Body* body = world->CreateBody(&bodyDef);
				body->SetFixedRotation(rigidBody2D.FixedRotation);
				body->SetGravityScale(rigidBody2D.GravityScale);
				body->SetLinearDamping(rigidBody2D.LinearDrag);
				body->SetAngularDamping(rigidBody2D.AngularDrag);
				body->SetBullet(rigidBody2D.IsBullet);
				body->GetUserData().pointer = (uintptr_t)entityID;
				rigidBody2D.RuntimeBody = body;
			}
		}

		{
			auto view = m_Registry.view<BoxCollider2DComponent>();
			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& transform = e.Transform();

				auto& boxCollider2D = m_Registry.get<BoxCollider2DComponent>(entity);
				if (e.HasComponent<RigidBody2DComponent>())
				{
					auto& rigidBody2D = e.GetComponent<RigidBody2DComponent>();
					HZ_CORE_VERIFY(rigidBody2D.RuntimeBody);
					b2Body* body = static_cast<b2Body*>(rigidBody2D.RuntimeBody);

					b2PolygonShape polygonShape;
					polygonShape.SetAsBox(transform.Scale.x * boxCollider2D.Size.x, transform.Scale.y * boxCollider2D.Size.y, b2Vec2(boxCollider2D.Offset.x, boxCollider2D.Offset.y), 0.0f);

					b2FixtureDef fixtureDef;
					fixtureDef.shape = &polygonShape;
					fixtureDef.density = boxCollider2D.Density;
					fixtureDef.friction = boxCollider2D.Friction;
					body->CreateFixture(&fixtureDef);
				}
			}
		}

		{
			auto view = m_Registry.view<CircleCollider2DComponent>();
			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& transform = e.Transform();

				auto& circleCollider2D = m_Registry.get<CircleCollider2DComponent>(entity);
				if (e.HasComponent<RigidBody2DComponent>())
				{
					auto& rigidBody2D = e.GetComponent<RigidBody2DComponent>();
					HZ_CORE_ASSERT(rigidBody2D.RuntimeBody);
					b2Body* body = static_cast<b2Body*>(rigidBody2D.RuntimeBody);

					b2CircleShape circleShape;
					circleShape.m_p = b2Vec2(circleCollider2D.Offset.x, circleCollider2D.Offset.y);
					circleShape.m_radius = transform.Scale.x * circleCollider2D.Radius;

					b2FixtureDef fixtureDef;
					fixtureDef.shape = &circleShape;
					fixtureDef.density = circleCollider2D.Density;
					fixtureDef.friction = circleCollider2D.Friction;
					body->CreateFixture(&fixtureDef);
				}
			}
		}

		{
			auto view = m_Registry.view<RigidBody2DComponent>();
			for (auto entity : view)
			{
				Entity e = { entity, this };
				UUID entityID = e.GetComponent<IDComponent>().ID;
				TransformComponent& transform = e.GetComponent<TransformComponent>();
				auto& rigidBody2D = m_Registry.get<RigidBody2DComponent>(entity);
				HZ_CORE_ASSERT(rigidBody2D.RuntimeBody);
				b2Body* body = static_cast<b2Body*>(rigidBody2D.RuntimeBody);

				b2MassData massData;
				body->GetMassData(&massData);
				massData.mass = rigidBody2D.Mass;
				body->SetMassData(&massData);
			}
		}

		auto& physicsSceneComponent = m_Registry.emplace<PhysicsSceneComponent>(m_SceneEntity);
		physicsSceneComponent.PhysicsWorld = PhysicsSystem::CreatePhysicsScene(_this);

		// NOTE: JP. We need to prepare audio for the new scene before ScriptEngine::InitializeRuntime,
		// because ScriptEngine::InitializeRuntime calls OnCreate script methods,
		// which internally can call Audio (and any other) API.
		HZ_NOT_HEADLESS(AudioSceneSubsystem::OnSceneStart(*this));

		{
			auto& scriptEngine = ScriptEngine::GetMutable();
			scriptEngine.SetCurrentScene(_this);

			auto view = m_Registry.view<IDComponent, ScriptComponent>();
			for (auto scriptEntityID : view)
			{
				const auto& idComponent = view.get<IDComponent>(scriptEntityID);
				auto& scriptComponent = view.get<ScriptComponent>(scriptEntityID);

				Entity entity = { scriptEntityID, this };
				if (!scriptEngine.IsValidScript(entity.Domain(), scriptComponent.ScriptID))
				{
					HZ_CORE_WARN_TAG("Scripting", "Entity '{}' has an invalid script id '{}'", idComponent.ID, scriptComponent.ScriptID);
					continue;
				}

				if (!m_ScriptStorage.EntityStorage.contains(idComponent.ID))
				{
					HZ_CORE_ERROR("Entity {} isn't in script storage", Entity{ scriptEntityID, this }.Name());
					HZ_CORE_VERIFY(false);
				}

				scriptComponent.Instance = scriptEngine.Instantiate(idComponent.ID, m_ScriptStorage, uint64_t(idComponent.ID));
			}

			for (auto scriptEntityID : view)
			{
				auto& scriptComponent = view.get<ScriptComponent>(scriptEntityID);

				Entity entity = { scriptEntityID, this };
				if (!scriptEngine.IsValidScript(entity.Domain(), scriptComponent.ScriptID))
				{
					continue;
				}

				scriptComponent.Instance.Invoke("OnCreate");
			}
		}

		physicsSceneComponent.PhysicsWorld->OnScenePostStart();

		Application::Get().DispatchEvent<ScenePostStartEvent, true>(_this);
	}

	void Scene::OnRuntimeStop()
	{
		Ref<Scene> _this = this;
		Application::Get().DispatchEvent<ScenePreStopEvent, true>(_this);

		auto& scriptEngine = ScriptEngine::GetMutable();

		auto view = m_Registry.view<IDComponent, ScriptComponent>();
		for (auto scriptEntityID : view)
		{
			const auto& idComponent = view.get<IDComponent>(scriptEntityID);
			auto& scriptComponent = view.get<ScriptComponent>(scriptEntityID);

			Entity entity = { scriptEntityID, this };
			if (!scriptEngine.IsValidScript(entity.Domain(), scriptComponent.ScriptID))
			{
				continue;
			}

			if (!m_ScriptStorage.EntityStorage.contains(idComponent.ID))
			{
				// Shouldn't happen
				HZ_CORE_VERIFY(false);
			}

			scriptComponent.Instance.Invoke("OnDestroy");

			scriptEngine.DestroyInstance(idComponent.ID, m_ScriptStorage);
		}

		// Must be called after ScriptEngine and before Physics shutdown
		HZ_NOT_HEADLESS(AudioSceneSubsystem::OnSceneStop(*this));

		// TODO: Destroy the entire scene

		auto& physicsSceneComponent = m_Registry.get<PhysicsSceneComponent>(m_SceneEntity);
		physicsSceneComponent.PhysicsWorld->Destroy();
		physicsSceneComponent.PhysicsWorld = nullptr;
		m_Registry.remove<PhysicsSceneComponent>(m_SceneEntity);

		m_IsPlaying = false;
		m_ShouldSimulate = false;

		Application::Get().DispatchEvent<ScenePostStopEvent, true>(_this);
	}

	void Scene::OnSimulationStart()
	{
		Ref<Scene> _this = this;
		Application::Get().DispatchEvent<ScenePreStartEvent, true>(_this);

		// Box2D physics
		auto sceneView = m_Registry.view<Box2DWorldComponent>();
		auto& world = m_Registry.get<Box2DWorldComponent>(sceneView.front()).World;

		{
			auto view = m_Registry.view<RigidBody2DComponent>();
			for (auto entity : view)
			{
				Entity e = { entity, this };
				UUID entityID = e.GetComponent<IDComponent>().ID;
				TransformComponent& transform = e.GetComponent<TransformComponent>();
				auto& rigidBody2D = m_Registry.get<RigidBody2DComponent>(entity);

				b2BodyDef bodyDef;
				if (rigidBody2D.BodyType == RigidBody2DComponent::Type::Static)
					bodyDef.type = b2_staticBody;
				else if (rigidBody2D.BodyType == RigidBody2DComponent::Type::Dynamic)
					bodyDef.type = b2_dynamicBody;
				else if (rigidBody2D.BodyType == RigidBody2DComponent::Type::Kinematic)
					bodyDef.type = b2_kinematicBody;
				bodyDef.position.Set(transform.Translation.x, transform.Translation.y);

				bodyDef.angle = transform.GetRotationEuler().z;

				b2Body* body = world->CreateBody(&bodyDef);
				body->SetFixedRotation(rigidBody2D.FixedRotation);
				body->GetUserData().pointer = (uintptr_t)new UUID(entityID);
				rigidBody2D.RuntimeBody = body;
			}
		}

		{
			auto view = m_Registry.view<BoxCollider2DComponent>();
			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& transform = e.Transform();

				auto& boxCollider2D = m_Registry.get<BoxCollider2DComponent>(entity);
				if (e.HasComponent<RigidBody2DComponent>())
				{
					auto& rigidBody2D = e.GetComponent<RigidBody2DComponent>();
					HZ_CORE_ASSERT(rigidBody2D.RuntimeBody);
					b2Body* body = static_cast<b2Body*>(rigidBody2D.RuntimeBody);

					b2PolygonShape polygonShape;
					polygonShape.SetAsBox(transform.Scale.x * boxCollider2D.Size.x, transform.Scale.y * boxCollider2D.Size.y, b2Vec2(boxCollider2D.Offset.x, boxCollider2D.Offset.y), 0.0f);

					b2FixtureDef fixtureDef;
					fixtureDef.shape = &polygonShape;
					fixtureDef.density = boxCollider2D.Density;
					fixtureDef.friction = boxCollider2D.Friction;
					body->CreateFixture(&fixtureDef);
				}
			}
		}

		{
			auto view = m_Registry.view<CircleCollider2DComponent>();
			for (auto entity : view)
			{
				Entity e = { entity, this };
				auto& transform = e.Transform();

				auto& circleCollider2D = m_Registry.get<CircleCollider2DComponent>(entity);
				if (e.HasComponent<RigidBody2DComponent>())
				{
					auto& rigidBody2D = e.GetComponent<RigidBody2DComponent>();
					HZ_CORE_ASSERT(rigidBody2D.RuntimeBody);
					b2Body* body = static_cast<b2Body*>(rigidBody2D.RuntimeBody);

					b2CircleShape circleShape;
					circleShape.m_p = b2Vec2(circleCollider2D.Offset.x, circleCollider2D.Offset.y);
					circleShape.m_radius = transform.Scale.x * circleCollider2D.Radius;

					b2FixtureDef fixtureDef;
					fixtureDef.shape = &circleShape;
					fixtureDef.density = circleCollider2D.Density;
					fixtureDef.friction = circleCollider2D.Friction;
					body->CreateFixture(&fixtureDef);
				}
			}
		}

		auto& physicsSceneComponent = m_Registry.emplace<PhysicsSceneComponent>(m_SceneEntity);
		physicsSceneComponent.PhysicsWorld = PhysicsSystem::CreatePhysicsScene(_this);

		m_ShouldSimulate = true;

		physicsSceneComponent.PhysicsWorld->OnScenePostStart();

		Application::Get().DispatchEvent<ScenePostStartEvent, true>(_this);
	}

	void Scene::OnSimulationStop()
	{
		Ref<Scene> _this = this;
		Application::Get().DispatchEvent<ScenePreStopEvent, true>(_this);

		{
			auto view = m_Registry.view<RigidBody2DComponent>();

			for (auto entity : view)
			{
				auto& rb2d = view.get<RigidBody2DComponent>(entity);
				b2Body* body = (b2Body*)rb2d.RuntimeBody;
				delete (UUID*)body->GetUserData().pointer;
			}
		}

		auto& physicsSceneComponent = m_Registry.get<PhysicsSceneComponent>(m_SceneEntity);
		physicsSceneComponent.PhysicsWorld->Destroy();
		physicsSceneComponent.PhysicsWorld = nullptr;
		m_Registry.remove<PhysicsSceneComponent>(m_SceneEntity);

		m_ShouldSimulate = false;

		Application::Get().DispatchEvent<ScenePostStopEvent, true>(_this);
	}

	void Scene::OnAudioComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_NOT_HEADLESS(AudioSceneSubsystem::OnAudioComponentConstruct(Entity{ entity, this }, *this));
	}

	void Scene::OnAudioComponentDestroy(entt::registry& registry, entt::entity entity)
	{
		HZ_NOT_HEADLESS(AudioSceneSubsystem::OnAudioComponentDestruct(Entity{ entity, this }, *this));
	}

#if HZ_HAS_SPATIAL_AUDIO
	void Scene::OnRoomComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_NOT_HEADLESS(SpatialAudioSceneSubsystem::OnRoomComponentConstruct(Entity(entity, this), *this));
	}

	void Scene::OnRoomComponentDestroy(entt::registry& registry, entt::entity entity)
	{
		HZ_NOT_HEADLESS(SpatialAudioSceneSubsystem::OnRoomComponentDestroy(Entity(entity, this), *this));
	}

	void Scene::OnLateReverbComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_NOT_HEADLESS(AudioSceneSubsystem::OnLateReverbComponentConstruct(Entity(entity, this), *this));
	}

	void Scene::OnLateReverbComponentDestroy(entt::registry& registry, entt::entity entity)
	{
		HZ_NOT_HEADLESS(AudioSceneSubsystem::OnLateReverbComponentDestroy(Entity(entity, this), *this));
	}

	void Scene::OnSourceReflectionConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_NOT_HEADLESS(SpatialAudioSceneSubsystem::OnSourceReflectionConstruct(Entity(entity, this), *this));
	}

	void Scene::OnSourceReflectionDestroy(entt::registry& registry, entt::entity entity)
	{
		HZ_NOT_HEADLESS(SpatialAudioSceneSubsystem::OnSourceReflectionDestroy(Entity(entity, this), *this));
	}
#endif // HZ_HAS_SPATIAL_AUDIO


	void Scene::OnMeshColliderComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_PROFILE_FUNC();

		Entity e = { entity, this };
		auto& component = e.GetComponent<MeshColliderComponent>();
		if (AssetManager::IsAssetHandleValid(component.ColliderAsset))
			PhysicsSystem::GetOrCreateColliderAsset(e, component);
	}


	std::vector<glm::mat4> Scene::GetModelSpaceBoneTransforms(const std::vector<UUID>& boneEntityIds, Ref<MeshSource> meshSource)
	{
		std::vector<glm::mat4> boneTransforms(boneEntityIds.size());
		if (meshSource)
		{
			if (const auto skeleton = meshSource->GetSkeleton(); skeleton)
			{
				// Can get mismatches if user changes which mesh an entity refers to after the bone entities have been set up
				// TODO(0x): need a better way to handle the bone entities
				//HZ_CORE_ASSERT(boneEntityIds.size() == skeleton.GetNumBones(), "Wrong number of boneEntityIds for mesh skeleton!");
				for (uint32_t i = 0; i < std::min(skeleton->GetNumBones(), (uint32_t)boneEntityIds.size()); ++i)
				{
					auto boneEntity = TryGetEntityWithUUID(boneEntityIds[i]);
					glm::mat4 localTransform = boneEntity ? boneEntity.GetComponent<TransformComponent>().GetTransform() : static_cast<glm::mat4>(skeleton->GetRestPoseTransform(i));
					auto parentIndex = skeleton->GetParentBoneIndex(i);
					boneTransforms[i] = (parentIndex == Skeleton::NullIndex) ? localTransform : boneTransforms[parentIndex] * localTransform;
				}
			}
		}
		return boneTransforms;
	}


	void HandleAnimationEvent(void* context, Identifier eventID)
	{
		auto* sc = static_cast<ScriptComponent*>(context);
		sc->Instance.Invoke("OnAnimationEventInternal", eventID);
	}

	void Scene::UpdateAnimation(Timestep ts, bool isRuntime, AnimationGraph::AnimationGraph::HandleOutgoingEventFn* animationEventHandler)
	{
		HZ_PROFILE_FUNC();

		const auto& scriptEngine = ScriptEngine::GetInstance();

		auto view = GetAllEntitiesWith<AnimationComponent>();
		for (auto e : view)
		{
			Entity entity = { e, this };
			auto& anim = entity.GetComponent<AnimationComponent>();

			// If animation component has no AnimationGraph, or no bone entities then there is nothing to do
			if (anim.AnimationGraph && anim.BoneEntityIds.size() > 0)
			{
				anim.AnimationGraph->Process(ts);

				// Note: assumption here is that anim.BoneEntityIds[i] <=> AnimationGraph.Transform[i+1]  (0 being the artificial track for root transform)
				// So there is no need to look up the mapping of mesh -> joint index
				// index 0 is root motion
				// index 1 is fake root bone
				const Pose* pose = anim.AnimationGraph->GetPose();
				const auto* poseBoneTransforms = pose->GetBoneTransforms();
				HZ_CORE_ASSERT(pose->NumBones >= anim.BoneEntityIds.size() + 1, "Pose has fewer bones than expected! (expected at least: {0}, actual: {1})", anim.BoneEntityIds.size() + 1, pose->NumBones);

				for (size_t i = 0; i < anim.BoneEntityIds.size(); ++i)
				{
					auto boneTransformEntity = TryGetEntityWithUUID(anim.BoneEntityIds[i]);
					if (boneTransformEntity)
					{
						// Note: we're assuming there is always a transform component
						auto& transform = boneTransformEntity.GetComponent<TransformComponent>();
						transform.Translation = poseBoneTransforms[i + 1].Translation;
						transform.SetRotation(poseBoneTransforms[i + 1].Rotation);
						transform.Scale = glm::vec3{ poseBoneTransforms[i + 1].Scale };
					}
				}

				if (isRuntime)
				{
					if (m_ShouldSimulate && entity.HasComponent<CharacterControllerComponent>())
					{
						// 1. target entity is a physics character controller
						//    => apply root motion to character pose
						//
						// There might not be a controller in the physics scene - creation may have failed (e.g. if the entity has no collider)
						if (auto controller = GetPhysicsScene()->GetCharacterController(entity); controller)
						{
							const glm::vec3 displacement = anim.RootBoneTransform * pose->RootMotion.Translation;
							controller->Move(displacement);
							controller->Rotate(pose->RootMotion.Rotation);
						}
					}
					else if (m_ShouldSimulate && entity.HasComponent<RigidBodyComponent>())
					{
						// 2. target entity is a physics rigid body.
						//    => apply root motion as kinematic target  (or do nothing if it isnt a kinematic rigidbody. We do not support attempting to convert root motion into physics impulses)
						//
						// QUESTION: Should we even support this?
						// Are there situations where you want to move a kinematic rigidbody via animation root motion? (vs. doing it with character controller, or without any physics at all)
						// NOTE(Peter): Removed this code path for now (with approval from 0x)
						//HZ_CORE_VERIFY(false);
					}
					else
					{
						auto& tc = entity.Transform();
						// 3. either we aren't simulating physics, or the target entity is not a physics body
						//    => apply root motion directly to the target entity's transform
						tc.Translation += anim.RootBoneTransform * pose->RootMotion.Translation;

						// Setting rotation involves some expensive (and not necessarily robust) trignometry.
						// Avoid it if the quaternion is identity.
						if (!glm::all(glm::equal(pose->RootMotion.Rotation, glm::identity<glm::quat>(), glm::epsilon<float>())))
							tc.SetRotation(tc.GetRotation() * pose->RootMotion.Rotation);
					}
				}

				if (entity.HasComponent<ScriptComponent>())
				{
					auto& sc = entity.GetComponent<ScriptComponent>();
					if (scriptEngine.IsValidScript(entity.Domain(), sc.ScriptID) && sc.Instance.IsValid())
					{
						anim.AnimationGraph->HandleOutgoingEvents(&sc, HandleAnimationEvent);
					}
				}
				anim.AnimationGraph->HandleOutgoingEvents(nullptr, animationEventHandler);

			}
		}
	}

	void Scene::OnRigidBody2DComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_PROFILE_FUNC();
		HZ_CORE_ASSERT(!m_IsEditorScene);

		if (!m_IsPlaying)
		{
			// Early out if the scene isn't playing.
			// (the physics world is fully reconstructed when scene starts playing)
			return;
		}

		// TODO (0x): entt registry has "context" which might be a better fit for the physics world
		//            or at least retrive via m_SceneEntity rather than view() here.
		auto sceneView = registry.view<Box2DWorldComponent>();
		auto& world = registry.get<Box2DWorldComponent>(sceneView.front()).World;

		Entity e = { entity, this };
		UUID entityID = e.GetComponent<IDComponent>().ID;
		TransformComponent& transform = e.GetComponent<TransformComponent>();
		auto& rigidBody2D = registry.get<RigidBody2DComponent>(entity);

		b2BodyDef bodyDef;
		if (rigidBody2D.BodyType == RigidBody2DComponent::Type::Static)
			bodyDef.type = b2_staticBody;
		else if (rigidBody2D.BodyType == RigidBody2DComponent::Type::Dynamic)
			bodyDef.type = b2_dynamicBody;
		else if (rigidBody2D.BodyType == RigidBody2DComponent::Type::Kinematic)
			bodyDef.type = b2_kinematicBody;
		bodyDef.position.Set(transform.Translation.x, transform.Translation.y);

		bodyDef.angle = transform.GetRotationEuler().z;

		b2Body* body = world->CreateBody(&bodyDef);
		body->SetFixedRotation(rigidBody2D.FixedRotation);
		b2MassData massData;
		body->GetMassData(&massData);
		massData.mass = rigidBody2D.Mass;
		body->SetMassData(&massData);
		body->SetGravityScale(rigidBody2D.GravityScale);
		body->SetLinearDamping(rigidBody2D.LinearDrag);
		body->SetAngularDamping(rigidBody2D.AngularDrag);
		body->SetBullet(rigidBody2D.IsBullet);
		body->GetUserData().pointer = (uintptr_t)entityID;
		rigidBody2D.RuntimeBody = body;

		// TODO (0x): shouldn't this also set the body shape?
		//            (box or circle, depending on collider)
	}

	void Scene::OnRigidBody2DComponentDestroy(entt::registry& registry, entt::entity entity)
	{
		HZ_PROFILE_FUNC();

		if (!m_IsPlaying)
		{
			// If the scene isn't playing, then there aren't any physics bodies to destroy
			return;
		}
		auto& world = m_Registry.get<Box2DWorldComponent>(m_SceneEntity).World;
		b2Body* body = (b2Body*)m_Registry.get<RigidBody2DComponent>(entity).RuntimeBody;
		world->DestroyBody(body);
	}

	void Scene::OnBoxCollider2DComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_PROFILE_FUNC();

		HZ_CORE_ASSERT(!m_IsEditorScene);

		if (!m_IsPlaying)
			return;

		Entity e = { entity, this };
		auto& transform = e.Transform();

		auto& boxCollider2D = registry.get<BoxCollider2DComponent>(entity);
		if (e.HasComponent<RigidBody2DComponent>())
		{
			auto& rigidBody2D = e.GetComponent<RigidBody2DComponent>();
			HZ_CORE_VERIFY(rigidBody2D.RuntimeBody);
			b2Body* body = static_cast<b2Body*>(rigidBody2D.RuntimeBody);

			b2PolygonShape polygonShape;
			polygonShape.SetAsBox(transform.Scale.x * boxCollider2D.Size.x, transform.Scale.y * boxCollider2D.Size.y);

			b2FixtureDef fixtureDef;
			fixtureDef.shape = &polygonShape;
			fixtureDef.density = boxCollider2D.Density;
			fixtureDef.friction = boxCollider2D.Friction;
			body->CreateFixture(&fixtureDef);
		}
	}


	void Scene::OnCircleCollider2DComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_PROFILE_FUNC();

		HZ_CORE_ASSERT(!m_IsEditorScene);

		if (!m_IsPlaying)
			return;

		Entity e = { entity, this };
		auto& transform = e.Transform();

		auto& circleCollider2D = registry.get<CircleCollider2DComponent>(entity);
		if (e.HasComponent<RigidBody2DComponent>())
		{
			auto& rigidBody2D = e.GetComponent<RigidBody2DComponent>();
			HZ_CORE_ASSERT(rigidBody2D.RuntimeBody);
			b2Body* body = static_cast<b2Body*>(rigidBody2D.RuntimeBody);

			b2CircleShape circleShape;
			circleShape.m_radius = transform.Scale.x * circleCollider2D.Radius;

			b2FixtureDef fixtureDef;
			fixtureDef.shape = &circleShape;
			fixtureDef.density = circleCollider2D.Density;
			fixtureDef.friction = circleCollider2D.Friction;
			body->CreateFixture(&fixtureDef);
		}
	}


	void Scene::OnScriptComponentDestroy(entt::registry& registry, entt::entity entity)
	{
		Entity e = { entity, this };

		auto& scriptComponent = registry.get<ScriptComponent>(entity);

		if (!m_ScriptStorage.EntityStorage.contains(e.GetUUID()))
			return;

		m_ScriptStorage.ShutdownEntityStorage(scriptComponent.ScriptID, e.GetUUID());
	}


	void Scene::OnRigidBodyComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_PROFILE_FUNC();
		HZ_CORE_ASSERT(!m_IsEditorScene);

		if (!m_IsPlaying)
		{
			// Early out if the scene isn't playing.
			// (the physics world is fully reconstructed when scene starts playing)
			return;
		}

		auto physicsScene = GetPhysicsScene();
		if (physicsScene)
		{
			physicsScene->CreateBody({ entity, this });
		}
	}


	void Scene::OnRigidBodyComponentDestroy(entt::registry& registry, entt::entity entity)
	{
		HZ_PROFILE_FUNC();
		HZ_CORE_ASSERT(!m_IsEditorScene);

		if (!m_IsPlaying)
		{
			// If the scene isn't playing then there aren't any physics bodies to destroy
			return;
		}

		auto physicsScene = GetPhysicsScene();
		if (physicsScene)
		{
			physicsScene->DestroyBody({ entity, this });
		}
	}


	void Scene::OnCharacterControllerComponentConstruct(entt::registry& registry, entt::entity entity)
	{
		HZ_PROFILE_FUNC();
		HZ_CORE_ASSERT(!m_IsEditorScene);

		if (!m_IsPlaying)
		{
			// Early out if the scene isn't playing.
			// (the physics world is fully reconstructed when scene starts playing)
			return;
		}

		auto physicsScene = GetPhysicsScene();
		if (physicsScene)
		{
			physicsScene->CreateCharacterController({ entity, this });
		}
	}


	void Scene::OnCharacterControllerComponentDestroy(entt::registry& registry, entt::entity entity)
	{
		HZ_PROFILE_FUNC();
		HZ_CORE_ASSERT(!m_IsEditorScene);

		if (!m_IsPlaying)
		{
			// If the scene isn't playing then there aren't any physics bodies to destroy
			return;
		}

		auto physicsScene = GetPhysicsScene();
		if (physicsScene)
		{
			physicsScene->DestroyCharacterController({ entity, this });
		}
	}


	void Scene::OnAssetReloaded(AssetHandle assetHandle)
	{
		// get the asset
		Ref<Asset> asset = AssetManager::GetAsset<Asset>(assetHandle);
		switch (asset->GetAssetType())
		{
			case AssetType::AnimationGraph:
			{
				OnAnimationGraphReloaded(assetHandle);
				break;
			}
			case AssetType::Animation:
			{
				OnAnimationReloaded(assetHandle);
				break;
			}
			case AssetType::Mesh:
			{
				OnMeshReloaded(assetHandle);
				break;
			}
			case AssetType::MeshSource:
			{
				OnMeshSourceReloaded(assetHandle);
				break;
			}
		}
	}


	void Scene::OnAnimationGraphReloaded(AssetHandle handle)
	{
		auto view = GetAllEntitiesWith<AnimationComponent>();
		for (auto entity : view)
		{
			Entity e = { entity, this };
			auto& anim = e.GetComponent<AnimationComponent>();
			if (anim.AnimationGraphHandle == handle)
			{
				auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(anim.AnimationGraphHandle);
				if (
					animationGraphAsset && animationGraphAsset->Prototype &&
					(!anim.AnimationGraph || anim.AnimationGraph->ID != animationGraphAsset->Prototype->ID)
				)
				{
					auto meshHandle = anim.AnimationGraph ? anim.AnimationGraph->GetMeshHandle() : animationGraphAsset->GetMeshHandle();
					anim.AnimationGraph = animationGraphAsset->CreateInstance(meshHandle, anim.AnimationGraph);

					// we could have a different skeleton now, so we need to re-find the bone entities
					anim.BoneEntityIds.clear();
					if (anim.AnimationGraph)
					{
						anim.BoneEntityIds = FindBoneEntityIds(e, e, anim.AnimationGraph->GetSkeleton());
					}
					anim.RootBoneTransform = FindRootBoneTransform(e, anim.BoneEntityIds);
				}
			}
		}
	}


	void Scene::OnAnimationReloaded(AssetHandle handle)
	{
		// Re-instantiate any animation graphs that refer to the reloaded Animation
		// You need to do this because the graph potentially holds a raw pointer to the (old) animation which does
		// not exist any more.
		auto animatedEntities = GetAllEntitiesWith<AnimationComponent>();
		for (auto e : animatedEntities)
		{
			Entity entity = { e, this };
			auto& anim = entity.GetComponent<AnimationComponent>();
			auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(anim.AnimationGraphHandle);
			if (animationGraphAsset)
			{
				auto animationHandles = animationGraphAsset->GetAnimationHandles();
				for (auto animationHandle : animationHandles)
				{
					if (animationHandle == handle)
					{
						// (re)instantiate the animation graph on same mesh as before.
						// If we don't yet have an animation graph, try instantiating on the graph assets mesh.
						AssetHandle meshHandle = anim.AnimationGraph ? anim.AnimationGraph->GetMeshHandle() : animationGraphAsset->GetMeshHandle();
						anim.AnimationGraph = animationGraphAsset->CreateInstance(meshHandle, anim.AnimationGraph);
						anim.RootBoneTransform = FindRootBoneTransform(entity, anim.BoneEntityIds);
						break;
					}
				}
			}
		}
	}


	void Scene::OnMeshReloaded(AssetHandle handle)
	{
		auto meshEntities = GetAllEntitiesWith<MeshComponent>();
		for (auto e : meshEntities)
		{
			Entity entity = { e, this };
			auto& mc = entity.GetComponent<MeshComponent>();
			if (auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh); mesh)
			{
				if (mesh->Handle == handle)
				{
					RebuildMeshEntityHierarchy(entity);
				}
			}
		}

		// Re-instantiate any animation graphs that refer to the reloaded mesh
		auto animatedEntities = GetAllEntitiesWith<AnimationComponent>();
		for (auto e : animatedEntities)
		{
			Entity entity = { e, this };
			auto& anim = entity.GetComponent<AnimationComponent>();
			auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(anim.AnimationGraphHandle);
			if (animationGraphAsset)
			{
				auto meshHandle = anim.AnimationGraph ? anim.AnimationGraph->GetMeshHandle() : animationGraphAsset->GetMeshHandle();
				if (meshHandle == handle)
				{
					anim.AnimationGraph = animationGraphAsset->CreateInstance(handle, anim.AnimationGraph);
					if (anim.AnimationGraph)
					{
						anim.BoneEntityIds = FindBoneEntityIds(entity, entity, anim.AnimationGraph->GetSkeleton());
					}
					anim.RootBoneTransform = FindRootBoneTransform(entity, anim.BoneEntityIds);
				}
			}
		}
	}


	void Scene::OnMeshSourceReloaded(AssetHandle meshSourceHandle)
	{
		// Re-instantiate any animation graphs that refer to the reloaded MeshSource
		//
		// Note (0x): Reloading MeshSource will also trigger reload of the rig and animation assets,
		// and then we will re-instantiate the graph _again_ when those are reloaded.
		// The reloads happen asynchronously though, so we can never be really sure exactly when they are
		// going to happen, which makes it difficult to avoid re-instantiating the graph multiple times.
		// We could just set the graph instance to null here (and then rely on the other reloads to re-instantiate it),
		// but that will destroy any graph input values that the animation component has.
		// (they will be reset to their default values when the new instance is created).
		// For now, I think the annoyance of having the inputs reset to default outweighs re-instantiating
		// the graph multiple times, so multiple re-instantiation is what we're doing.
		// Reload is infrequent enough that this is not really a big deal.
		auto animatedEntities = GetAllEntitiesWith<AnimationComponent>();
		for (auto e : animatedEntities)
		{
			Entity entity = { e, this };
			auto& anim = entity.GetComponent<AnimationComponent>();
			auto animationGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(anim.AnimationGraphHandle);
			if (animationGraphAsset)
			{
				bool needsReinstantiation = false;
				bool needsBoneEntityRebuild = false;

				auto meshHandle = anim.AnimationGraph ? anim.AnimationGraph->GetMeshHandle() : animationGraphAsset->GetMeshHandle();
				if (auto mesh = AssetManager::GetAsset<Mesh>(meshHandle); mesh && mesh->GetMeshSource() == meshSourceHandle)
				{
					needsReinstantiation = true;
					needsBoneEntityRebuild = true;
				}
				else
				{
					auto animationHandles = animationGraphAsset->GetAnimationHandles();
					for (auto animationHandle : animationHandles)
					{
						auto animation = AssetManager::GetAsset<AnimationAsset>(animationHandle);
						if (animation)
						{
							if (animation->GetAnimationSource() == meshSourceHandle)
							{
								needsReinstantiation = true;
								break;
							}

							if (auto mesh = AssetManager::GetAsset<Mesh>(animation->GetMeshHandle()); mesh && mesh->GetMeshSource() == meshSourceHandle)
							{
								needsReinstantiation = true;
								break;
							}
						}
					}
				}
				if (needsReinstantiation)
				{
					anim.AnimationGraph = animationGraphAsset->CreateInstance(meshHandle, anim.AnimationGraph);
					if (anim.AnimationGraph && needsBoneEntityRebuild)
					{
						anim.BoneEntityIds = FindBoneEntityIds(entity, entity, anim.AnimationGraph->GetSkeleton());
					}
					anim.RootBoneTransform = FindRootBoneTransform(entity, anim.BoneEntityIds);
				}
			}
		}
	}


	void Scene::SetViewportBounds(uint32_t left, uint32_t top, uint32_t right, uint32_t bottom)
	{
		m_ViewportLeft = left;
		m_ViewportTop = top;
		m_ViewportRight = right;
		m_ViewportBottom = bottom;
	}

	Entity Scene::GetMainCameraEntity()
	{
		HZ_PROFILE_FUNC();

		auto view = m_Registry.view<CameraComponent>();
		for (auto entity : view)
		{
			auto& comp = view.get<CameraComponent>(entity);
			if (comp.Primary)
			{
				HZ_CORE_ASSERT(comp.Camera.GetOrthographicSize() || comp.Camera.GetDegPerspectiveVerticalFOV(), "Camera is not fully initialized");
				return { entity, this };
			}
		}
		return {};
	}


	std::vector<UUID> Scene::GetAllChildren(Entity entity) const
	{
		std::vector<UUID> result;

		for (auto childID : entity.Children())
		{
			result.push_back(childID);

			std::vector<UUID> childChildrenIDs = GetAllChildren(GetEntityWithUUID(childID));
			result.reserve(result.size() + childChildrenIDs.size());
			result.insert(result.end(), childChildrenIDs.begin(), childChildrenIDs.end());
		}

		return result;
	}

	Entity Scene::CreateEntity(const std::string& name)
	{
		return CreateChildEntity({}, name);
	}

	Entity Scene::CreateChildEntity(Entity parent, const std::string& name)
	{
		HZ_PROFILE_FUNC();

		auto entity = Entity{ m_Registry.create(), this };
		auto& idComponent = entity.AddComponent<IDComponent>();
		idComponent.ID = {};
		
		entity.AddComponent<DomainComponent>();

		entity.AddComponent<TransformComponent>();
		if (!name.empty())
			entity.AddComponent<TagComponent>(name);

		entity.AddComponent<RelationshipComponent>();

		if (parent)
			entity.SetParent(parent);

		m_EntityIDMap[idComponent.ID] = entity;

		SortEntities();

		return entity;
	}

	Entity Scene::CreateEntityWithID(UUID uuid, EntityDomain domain, const std::string& name, bool shouldSort)
	{
		HZ_PROFILE_FUNC();

		auto entity = Entity{ m_Registry.create(), this };
		auto& idComponent = entity.AddComponent<IDComponent>();
		idComponent.ID = uuid;

		entity.AddComponent<DomainComponent>(domain);

		entity.AddComponent<TransformComponent>();
		if (!name.empty())
			entity.AddComponent<TagComponent>(name);

		entity.AddComponent<RelationshipComponent>();

		HZ_CORE_ASSERT(m_EntityIDMap.find(uuid) == m_EntityIDMap.end());
		m_EntityIDMap[uuid] = entity;

		if (shouldSort)
			SortEntities();

		return entity;
	}

	void Scene::SubmitToDestroyEntity(Entity entity)
	{
		bool isValid = m_Registry.valid((entt::entity)entity);
		if (!isValid)
		{
			HZ_CORE_WARN_TAG("Scene", "Trying to destroy invalid entity! entt={0}", (uint32_t)entity);
			return;
		}

		SubmitPostUpdateFunc([entity]() { entity.m_Scene->DestroyEntity(entity); });
	}

	void Scene::DestroyEntity(Entity entity, bool excludeChildren, bool first)
	{
		HZ_PROFILE_FUNC();

		if (!entity)
			return;

		// Destroy child entities (if relevant) before we start destroying this entity
		if (!excludeChildren)
		{
			// NOTE(Yan): don't make this a foreach loop because entt will move the children
			//            vector in memory as entities/components get deleted
			for (size_t i = 0; i < entity.Children().size(); i++)
			{
				auto childId = entity.Children()[i];
				Entity child = GetEntityWithUUID(childId);
				DestroyEntity(child, excludeChildren, false);
			}
		}

		// Call entity destroyed callback _before_ we start destroying this entity
		if (m_OnEntityDestroyedCallback)
			m_OnEntityDestroyedCallback(entity);

		UUID id = entity.GetUUID();

#ifndef HZ_HEADLESS
		if (SelectionManager::IsSelected(id))
			SelectionManager::Deselect(id);
#endif

		if (first)
		{
			if (auto parent = entity.GetParent(); parent)
				parent.RemoveChild(entity);
		}

		// Remove components for which there exist on_destroy handlers
		// This ensures that if the handlers rely on other entity components (in particular
		// the IDComponent and the TransformComponent), they can still access them.
		entity.RemoveComponentIfExists<ScriptComponent>();
		HZ_NOT_HEADLESS(entity.RemoveComponentIfExists<AudioComponent>());
		entity.RemoveComponentIfExists<RigidBody2DComponent>();
		entity.RemoveComponentIfExists<RigidBodyComponent>();
		entity.RemoveComponentIfExists<CharacterControllerComponent>();

		m_Registry.destroy(entity.m_EntityHandle);
		m_EntityIDMap.erase(id);

		SortEntities();
	}

	void Scene::DestroyEntity(UUID entityID, bool excludeChildren, bool first)
	{
		auto it = m_EntityIDMap.find(entityID);
		if (it == m_EntityIDMap.end())
			return;

		DestroyEntity(it->second, excludeChildren, first);
	}

	void Scene::ResetTransformsToMesh(Entity entity, bool resetChildren)
	{
		if (entity.HasComponent<SubmeshComponent>())
		{
			auto& mc = entity.GetComponent<SubmeshComponent>();
			if (AssetManager::IsAssetHandleValid(mc.Mesh))
			{
				if (auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh); mesh)
				{
					if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
					{
						const auto& submeshes = meshSource->GetSubmeshes();
						if (mc.SubmeshIndex < submeshes.size())
						{
							entity.Transform().SetTransform(submeshes[mc.SubmeshIndex].Transform);
						}
					}
				}
			}
		}

		if (resetChildren)
		{
			for (UUID childID : entity.Children())
			{
				Entity child = GetEntityWithUUID(childID);
				ResetTransformsToMesh(child, resetChildren);
			}

		}
	}

	template<typename T>
	static void CopyComponent(entt::registry& dstRegistry, entt::registry& srcRegistry, const std::unordered_map<UUID, entt::entity>& enttMap)
	{
		auto srcEntities = srcRegistry.view<T>();
		for (auto srcEntity : srcEntities)
		{
			UUID srcEntityID = srcRegistry.get<IDComponent>(srcEntity).ID;

			if (!enttMap.contains(srcEntityID))
				continue; // Possibly in different EntityDomain

			entt::entity destEntity = enttMap.at(srcEntityID);

			auto& srcComponent = srcRegistry.get<T>(srcEntity);
			auto& destComponent = dstRegistry.emplace_or_replace<T>(destEntity, srcComponent);
		}
	}

	Entity Scene::DuplicateEntity(Entity entity)
	{
		HZ_PROFILE_FUNC();

		auto parentNewEntity = [&entity, scene = this](Entity newEntity)
		{
			if (auto parent = entity.GetParent(); parent)
			{
				newEntity.SetParentUUID(parent.GetUUID());
				parent.Children().push_back(newEntity.GetUUID());
			}
		};

		if (entity.HasComponent<PrefabComponent>())
		{
			auto prefabID = entity.GetComponent<PrefabComponent>().PrefabID;
			HZ_CORE_VERIFY(AssetManager::IsAssetHandleValid(prefabID));
			const auto& entityTransform = entity.GetComponent<TransformComponent>();
			glm::vec3 rotation = entityTransform.GetRotationEuler();
			Entity prefabInstance = Instantiate(AssetManager::GetAsset<Prefab>(prefabID), &entityTransform.Translation, &rotation, &entityTransform.Scale);
			parentNewEntity(prefabInstance);
			return prefabInstance;
		}

		Entity newEntity = CreateEntity();

		auto copyComponentIfExists = [this, newEntity, entity]<typename TComponent>()
		{
			CopyComponentIfExists<TComponent>(newEntity, m_Registry, entity);
		};
		CopyableComponents::InvokeOnRegisteredTypesExcluding<PrefabComponent>(copyComponentIfExists);

		// RigidBody and CharacterController components must be copied last because they depend on Transform and Collider components
		CopyComponentIfExists<RigidBodyComponent>(newEntity, m_Registry, entity);
		CopyComponentIfExists<CharacterControllerComponent>(newEntity, m_Registry, entity);

#if _DEBUG && 0
		// Check that nothing has been forgotten...
		bool foundAll = true;
		m_Registry.visit(entity, [&](entt::id_type type)
		{
			if (type != entt::type_index<RelationshipComponent>().value())
				bool foundOne = false;
			m_Registry.visit(newEntity, [type, &foundOne](entt::id_type newType) {if (newType == type) foundOne = true; });
			foundAll = foundAll && foundOne;
		});
		HZ_CORE_ASSERT(foundAll, "At least one component was not duplicated - have you added a new component type and not dealt with it here?");
#endif

		if (newEntity.HasComponent<AnimationComponent>())
		{
			entity.m_Scene->DuplicateAnimationInstance(newEntity, entity);
		}

		auto childIds = entity.Children(); // need to take a copy of children here, because the collection is mutated below
		for (auto childId : childIds)
		{
			Entity childDuplicate = DuplicateEntity(GetEntityWithUUID(childId));

			// At this point childDuplicate is a child of entity, we need to remove it from that entity
			UnparentEntity(childDuplicate, false);

			childDuplicate.SetParentUUID(newEntity.GetUUID());
			newEntity.Children().push_back(childDuplicate.GetUUID());
		}

		parentNewEntity(newEntity);

		BuildBoneEntityIds(newEntity);

		if (!m_IsEditorScene)
		{
			if (newEntity.HasAny<BoxColliderComponent, SphereColliderComponent, CapsuleColliderComponent, MeshColliderComponent>() && !newEntity.HasComponent<RigidBodyComponent>())
			{
				newEntity.AddComponent<RigidBodyComponent>(); // This will also create a body in the physics world due signal on RigidBodyComponent creation
			}
		}

		if (newEntity.HasComponent<ScriptComponent>())
		{
			const auto& scriptComponent = newEntity.GetComponent<ScriptComponent>();
			m_ScriptStorage.InitializeEntityStorage(scriptComponent.ScriptID, newEntity.GetUUID());
			m_ScriptStorage.CopyEntityStorage(entity.GetUUID(), newEntity.GetUUID(), m_ScriptStorage);
		}

		return newEntity;
	}

	Entity Scene::CreatePrefabEntity(Entity entity, Entity parent, const glm::vec3* translation, const glm::vec3* rotation, const glm::vec3* scale)
	{
		HZ_PROFILE_FUNC();

		HZ_CORE_VERIFY(entity.HasComponent<PrefabComponent>());

		Entity newEntity = CreateEntity();
		if (parent)
			newEntity.SetParent(parent);

		auto copyComponentIfExists = [this, newEntity, entity]<typename TComponent>()
		{
			entity.m_Scene->CopyComponentIfExists<TComponent>(newEntity, m_Registry, entity);
		};
		CopyableComponents::InvokeOnRegisteredTypes(copyComponentIfExists);

		if (translation)
			newEntity.Transform().Translation = *translation;
		if (rotation)
			newEntity.Transform().SetRotationEuler(*rotation);
		if (scale)
			newEntity.Transform().Scale = *scale;

		// RigidBody and CharacterController components must be copied last because they depend on Transform and Collider components
		entity.m_Scene->CopyComponentIfExists<RigidBodyComponent>(newEntity, m_Registry, entity);
		entity.m_Scene->CopyComponentIfExists<CharacterControllerComponent>(newEntity, m_Registry, entity);

		if (newEntity.HasComponent<AnimationComponent>())
		{
			entity.m_Scene->DuplicateAnimationInstance(newEntity, entity);
		}

		// Create children
		for (auto childId : entity.Children())
			CreatePrefabEntity(entity.m_Scene->GetEntityWithUUID(childId), newEntity);

		BuildBoneEntityIds(newEntity);

		if (!m_IsEditorScene)
		{
			if (newEntity.HasAny<BoxColliderComponent, SphereColliderComponent, CapsuleColliderComponent, MeshColliderComponent>() && !newEntity.HasComponent<RigidBodyComponent>() && !newEntity.HasComponent<CharacterControllerComponent>())
			{
				newEntity.AddComponent<RigidBodyComponent>(); // This will also create a body in the physics world due signal on RigidBodyComponent creation
			}
		}

		if (newEntity.HasComponent<ScriptComponent>())
		{
			auto& scriptComponent = newEntity.GetComponent<ScriptComponent>();
			m_ScriptStorage.InitializeEntityStorage(scriptComponent.ScriptID, newEntity.GetUUID());
			entity.m_Scene->m_ScriptStorage.CopyEntityStorage(entity.GetUUID(), newEntity.GetUUID(), m_ScriptStorage);

			const auto& scriptEngine = ScriptEngine::GetInstance();
			if (m_IsPlaying && scriptEngine.IsValidScript(entity.Domain(), scriptComponent.ScriptID))
			{
				scriptComponent.Instance = ScriptEngine::GetMutable().Instantiate(newEntity.GetUUID(), m_ScriptStorage, uint64_t(newEntity.GetUUID()));
				scriptComponent.Instance.Invoke("OnCreate");
			}
		}

		return newEntity;
	}

	Entity Scene::Instantiate(Ref<Prefab> prefab, const glm::vec3* translation, const glm::vec3* rotation, const glm::vec3* scale)
	{
		HZ_PROFILE_FUNC();

		Entity result;

		// TODO: we need a better way of retrieving the "root" entity
		auto entities = prefab->m_Scene->GetAllEntitiesWith<RelationshipComponent>();
		for (auto e : entities)
		{
			Entity entity = { e, prefab->m_Scene.Raw() };
			if (!entity.GetParent())
			{
				result = CreatePrefabEntity(entity, {}, translation, rotation, scale);
				break;
			}
		}

		return result;
	}

	Entity Scene::InstantiateChild(Ref<Prefab> prefab, Entity parent, const glm::vec3* translation /*= nullptr*/, const glm::vec3* rotation /*= nullptr*/, const glm::vec3* scale /*= nullptr*/)
	{
		HZ_PROFILE_FUNC();

		Entity result;

		// TODO: we need a better way of retrieving the "root" entity
		auto entities = prefab->m_Scene->GetAllEntitiesWith<RelationshipComponent>();
		for (auto e : entities)
		{
			Entity entity = { e, prefab->m_Scene.Raw() };
			Entity currentParent = {};

			if (entity.GetParentUUID() == 0)
				currentParent = parent;

			if (!entity.GetParent())
			{
				result = CreatePrefabEntity(entity, currentParent, translation, rotation, scale);
				break;
			}
		}

		return result;
	}

	void Scene::BuildMeshEntityHierarchy(Entity parent, Ref<Mesh> mesh, const MeshNode& node)
	{
		Ref<MeshSource> meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource());

		// capture meshSource and nodes so we don't have to keep getting them as we recurse
		std::function<void(Entity, const MeshNode&)> recurse = [&](Entity parent, const MeshNode& node)
		{
			// Note (0x): Skip "empty" root node where possible.  We do this because:
			// 1) Assimp forces a single root node and will insert one if the asset has multiple nodes at top level.
			//    We don't need or want this so remove it.
			// 2) It simplifies the entity hierarchy in Hazel
			// 3) It's one less matrix multiplication that has to be done every time you
			//    need to calculate the world transform of an entity.
			//
			// "empty" means the node is not itself a mesh.
			//
			// Skipping an empty root node can only be done if:
			// - The root node's transform is identity
			// - OR neither the root node nor any of its immediate children are part of an animated mesh's skeleton
			//   (see comment below)
			//
			// When we skip the root node, we must still apply its transform to its children so that everything ends up
			// in the right place and the right size.
			// However, later on animation will apply its own transforms to the nodes.  The animation system has no way of knowing
			// that we've secretly fiddled with transforms here.  So animation will undo the application of skipped root node's
			// transform and will mess everything up.
			auto canSkipRoot = [meshSource](const MeshNode& node)
			{
				if (node.Submeshes.size() > 0)
				{
					return false;
				}

				if (node.LocalTransform == glm::identity<glm::mat4>())
				{
					return true;
				}

				if (auto* skeleton = meshSource->GetSkeleton(); skeleton && !skeleton->IsEmpty())
				{
					if (node.Name == skeleton->GetBoneName(0))
					{
						return false;
					}
					for (uint32_t child : node.Children)
					{
						if (meshSource->GetNodes()[child].Name == skeleton->GetBoneName(0))
						{
							return false;
						}
					}
				}

				return true;
			};

			// Non-root nodes in the asset can be skipped if:
			// - They have no meshes attached
			// - AND they are not animated (i.e. are not part of the skeleton)
			// - AND they have no children with meshes or bones
			//
			// This is mainly useful for removing default "Camera" and "Light" nodes that Blender
			// may have added to the scene (and the user may have forgotten to exclude during export from Blender)
			std::function<bool(const MeshNode&)> canSkipNode = [&](const MeshNode& node)
			{
				if (node.Submeshes.size() > 0)
				{
					return false;
				}

				if (auto* skeleton = meshSource->GetSkeleton(); skeleton && !skeleton->IsEmpty())
				{
					if (std::find(skeleton->GetBoneNames().begin(), skeleton->GetBoneNames().end(), node.Name) != skeleton->GetBoneNames().end())
					{
						return false;
					}
				}

				for (uint32_t child : node.Children)
				{
					if (!canSkipNode(meshSource->GetNodes()[child]))
					{
						return false;
					}
				}

				return true;
			};

			const auto& nodes = meshSource->GetNodes();
			if (node.IsRoot() && canSkipRoot(node))
			{
				for (uint32_t child : node.Children)
				{
					MeshNode childNode = nodes[child];
					childNode.LocalTransform = node.LocalTransform * childNode.LocalTransform;
					recurse(parent, childNode);
				}
				return;
			}

			if (!canSkipNode(node))
			{
				Entity nodeEntity = CreateChildEntity(parent, node.Name);
				nodeEntity.Transform().SetTransform(node.LocalTransform);
				nodeEntity.AddComponent<MeshTagComponent>(); // TODO: (0x) Add correct root entity id

				if (node.Submeshes.size() == 1)
				{
					// Node == Mesh in this case
					uint32_t submeshIndex = node.Submeshes[0];
					auto& mc = nodeEntity.AddComponent<SubmeshComponent>(mesh->Handle, submeshIndex);

					if (mesh->ShouldGenerateColliders())
					{
						auto& colliderComponent = nodeEntity.AddComponent<MeshColliderComponent>();
						Ref<MeshColliderAsset> colliderAsset = PhysicsSystem::GetOrCreateColliderAsset(nodeEntity, colliderComponent);
						colliderComponent.ColliderAsset = colliderAsset->Handle;
						colliderComponent.SubmeshIndex = submeshIndex;
						colliderComponent.UseSharedShape = colliderAsset->AlwaysShareShape;
						nodeEntity.AddComponent<RigidBodyComponent>();
					}
				}
				else if (node.Submeshes.size() > 1)
				{
					// Create one entity per child mesh, parented under node
					for (uint32_t i = 0; i < node.Submeshes.size(); i++)
					{
						uint32_t submeshIndex = node.Submeshes[i];

						// NOTE(Yan): original implemenation use to use "mesh name" from assimp;
						//            we don't store that so use node name instead. Maybe we
						//            should store it?
						Entity childEntity = CreateChildEntity(nodeEntity, node.Name);

						childEntity.AddComponent<MeshTagComponent>(); // TODO: (0x) Add correct root entity id
						childEntity.AddComponent<SubmeshComponent>(mesh->Handle, submeshIndex);

						if (mesh->ShouldGenerateColliders())
						{
							auto& colliderComponent = childEntity.AddComponent<MeshColliderComponent>();
							Ref<MeshColliderAsset> colliderAsset = PhysicsSystem::GetOrCreateColliderAsset(childEntity, colliderComponent);
							colliderComponent.ColliderAsset = colliderAsset->Handle;
							colliderComponent.SubmeshIndex = submeshIndex;
							colliderComponent.UseSharedShape = colliderAsset->AlwaysShareShape;
							childEntity.AddComponent<RigidBodyComponent>();
						}
					}
				}

				for (uint32_t child : node.Children)
				{
					recurse(nodeEntity, nodes[child]);
				}
			}
		};

		recurse(parent, node);
	}


	Entity Scene::InstantiateMesh(Ref<Mesh> mesh)
	{
		auto assetData = Project::GetEditorAssetManager()->GetMetadata(mesh->Handle);
		Entity rootEntity = CreateEntity(assetData.FilePath.stem().string());
		rootEntity.AddComponent<MeshComponent>(mesh->Handle);
		if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
		{
			BuildMeshEntityHierarchy(rootEntity, mesh, meshSource->GetRootNode());
			BuildBoneEntityIds(rootEntity);
		}
		return rootEntity;
	}


	// Reparent any child entities that do not have the MeshTagComponent to the root entity.
	// This is used during mesh asset reload to preserve any non-mesh entities that may have
	// been added in to the scene entity hierarchy.
	void ReparentNonMeshChildren(Scene& context, Entity entity, Entity rootEntity)
	{
		auto childIds = entity.Children();
		for (auto childId : childIds)
		{
			Entity child = context.TryGetEntityWithUUID(childId);
			if (child && !child.HasComponent<MeshTagComponent>())
			{
				child.SetParent(rootEntity);
			}
			else
			{
				ReparentNonMeshChildren(context, child, rootEntity);
			}
		}
	}

	// Destroy any child entities that have the MeshTagComponent.
	// This is used during mesh asset reload to remove the old mesh entity hierarchy.
	void DestroyMeshChildren(Scene& context, Entity entity)
	{
		auto childIds = entity.Children();
		for (auto childId : childIds)
		{
			Entity child = context.TryGetEntityWithUUID(childId);
			if (child && child.HasComponent<MeshTagComponent>())
			{
				context.DestroyEntity(child);
			}
		}
	}


	void Scene::RebuildMeshEntityHierarchy(Entity rootEntity)
	{
		HZ_CORE_ASSERT(rootEntity.HasComponent<MeshComponent>(), "Attempted to RebuildMeshEntityHierarchy() for an entity that has no MeshComponent!");

		// The user may have added other entities in to the original mesh entity hierarchy
		// We reparent all of these to the root entity (so that subsequent Destroy... step does not destroy them)
		// Obviously this is not ideal, but I think it is a better solution than just destroying everything.
		// I thought about trying to restore the correct parents once we have re-built the mesh entity hierarchy,
		// but there is no reliable way to determine which entity in the new hierarchy corresponded to which entity
		// in the original hierarchy.  (matching on Tag is not sufficient)
		ReparentNonMeshChildren(*this, rootEntity, rootEntity);

		// Destroy and then re-create the mesh entity hierarchy
		DestroyMeshChildren(*this, rootEntity);

		auto& mc = rootEntity.GetComponent<MeshComponent>();
		if (auto mesh = AssetManager::GetAsset<Mesh>(mc.Mesh); mesh)
		{
			if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
			{
				BuildMeshEntityHierarchy(rootEntity, mesh, meshSource->GetRootNode());
				BuildBoneEntityIds(rootEntity);
			}
		}
	}


	Entity Scene::InstantiateStaticMesh(Ref<StaticMesh> mesh)
	{
		auto assetData = Project::GetEditorAssetManager()->GetMetadata(mesh->Handle);
		Entity rootEntity = CreateEntity(assetData.FilePath.stem().string());
		rootEntity.AddComponent<StaticMeshComponent>(mesh->Handle);
		const auto& meshMetadata = Project::GetEditorAssetManager()->GetMetadata(mesh->Handle);
		if (mesh->ShouldGenerateColliders())
		{
			auto& colliderComponent = rootEntity.AddComponent<MeshColliderComponent>();
			Ref<MeshColliderAsset> colliderAsset = PhysicsSystem::GetOrCreateColliderAsset(rootEntity, colliderComponent);
			colliderComponent.ColliderAsset = colliderAsset->Handle;
			colliderComponent.SubmeshIndex = 0;
			colliderComponent.UseSharedShape = colliderAsset->AlwaysShareShape;
			rootEntity.AddComponent<RigidBodyComponent>();
		}
		return rootEntity;
	}

	void Scene::BuildBoneEntityIds(Entity entity)
	{
		BuildMeshBoneEntityIds(entity, entity);

		// AnimationComponent may not be a direct child of the entity.
		// We must rebuild the animation component bone entity ids from the oldest ancestor
		Entity animationEntity = entity;
		Entity parent = entity.GetParent();
		while (parent)
		{
			if (parent.HasComponent<AnimationComponent>())
			{
				animationEntity = parent;
			}
			parent = parent.GetParent();
		}

		BuildAnimationBoneEntityIds(animationEntity, animationEntity);
	}

	void Scene::BuildMeshBoneEntityIds(Entity entity, Entity rootEntity)
	{
		if (auto mc = entity.TryGetComponent<SubmeshComponent>(); mc)
		{
			// note: we must re-lookup the Mesh asset (even when recursing into this function)
			//       because there is no guarantee that the child entities all refer to the same mesh
			if (auto mesh = AssetManager::GetAsset<Mesh>(mc->Mesh); mesh)
			{
				if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
				{
					mc->BoneEntityIds = FindBoneEntityIds(entity, rootEntity, meshSource->GetSkeleton());
				}
			}
		}
		for (auto childId : entity.Children())
		{
			Entity child = GetEntityWithUUID(childId);
			BuildMeshBoneEntityIds(child, rootEntity);
		}
	}

	void Scene::BuildAnimationBoneEntityIds(Entity entity, Entity rootEntity)
	{
		if (auto anim = entity.TryGetComponent<AnimationComponent>(); anim && anim->AnimationGraph)
		{
			anim->BoneEntityIds = FindBoneEntityIds(entity, rootEntity, anim->AnimationGraph->GetSkeleton());
			anim->RootBoneTransform = FindRootBoneTransform(entity, anim->BoneEntityIds);
		}
		for (auto childId : entity.Children())
		{
			Entity child = GetEntityWithUUID(childId);
			BuildAnimationBoneEntityIds(child, rootEntity);
		}
	}

	AssetHandle Scene::FindMesh(Entity entity) const
	{
		Entity parentEntity = entity ? entity.GetParent() : entity;
		Entity e = entity;
		while (e && e != parentEntity)
		{
			Entity meshEntity = TryGetDescendantEntityWithComponent<MeshComponent>(e);
			if (meshEntity)
			{
				auto& meshComponent = meshEntity.GetComponent<MeshComponent>();
				if (auto mesh = AssetManager::GetAsset<Mesh>(meshComponent.Mesh); mesh)
				{
					return meshComponent.Mesh;
				}
			}
			e = e.GetParent();
		}
		return 0;
	}

	std::vector<UUID> Scene::FindBoneEntityIds(Entity entity, Entity rootEntity, const Skeleton* skeleton) const
	{
		std::vector<UUID> boneEntityIds;

		// given an entity, find descendant entities holding the transforms for the specified mesh's bones
		if (skeleton)
		{
			Entity rootParentEntity = rootEntity ? rootEntity.GetParent() : rootEntity;
			{
				auto boneNames = skeleton->GetBoneNames();
				boneEntityIds.reserve(boneNames.size());
				bool foundAtLeastOne = false;
				for (const auto& boneName : boneNames)
				{
					bool found = false;
					Entity e = entity;
					while (e && e != rootParentEntity)
					{
						Entity boneEntity = TryGetDescendantEntityWithTag(e, boneName);
						if (boneEntity)
						{
							boneEntityIds.emplace_back(boneEntity.GetUUID());
							found = true;
							break;
						}
						e = e.GetParent();
					}
					if (found)
						foundAtLeastOne = true;
					else
						boneEntityIds.emplace_back(0);
				}
				if (!foundAtLeastOne)
					boneEntityIds.resize(0);
			}
		}
		return boneEntityIds;
	}

	glm::mat3 Scene::FindRootBoneTransform(Entity entity, const std::vector<UUID>& boneEntityIds) const
	{
		// work out transform of animated root bone relative to entity
		if (boneEntityIds.empty()) {
			return glm::identity<glm::mat3>();
		}

		glm::mat4 transform = glm::identity<glm::mat4>();
		auto rootBoneEntity = TryGetEntityWithUUID(boneEntityIds.front());
		if (rootBoneEntity)
		{
			auto parentEntity = rootBoneEntity.GetParent();
			while (parentEntity && parentEntity != entity)
			{
				transform = parentEntity.Transform().GetTransform() * transform;
				parentEntity = parentEntity.GetParent();
			}
		}

		// we only need the rotation and scale
		return glm::mat3{ transform };
	}

	Entity Scene::GetEntityWithUUID(UUID id) const
	{
		//HZ_PROFILE_FUNC();
		HZ_CORE_VERIFY(m_EntityIDMap.find(id) != m_EntityIDMap.end(), "Invalid entity ID or entity doesn't exist in scene!");
		return m_EntityIDMap.at(id);
	}

	Entity Scene::TryGetEntityWithUUID(UUID id) const
	{
		//HZ_PROFILE_FUNC();
		if (const auto iter = m_EntityIDMap.find(id); iter != m_EntityIDMap.end())
			return iter->second;
		return Entity{};
	}

	Entity Scene::TryGetEntityWithTag(const std::string& tag)
	{
		//HZ_PROFILE_FUNC();
		auto entities = GetAllEntitiesWith<TagComponent>();
		for (auto e : entities)
		{
			if (entities.get<TagComponent>(e).Tag == tag)
				return Entity(e, const_cast<Scene*>(this));
		}
		return Entity{};
	}

	Entity Scene::TryGetDescendantEntityWithTag(Entity entity, const std::string& tag) const
	{
		//HZ_PROFILE_FUNC();
		if (entity)
		{
			if (auto* tc = entity.TryGetComponent<TagComponent>(); tc && tc->Tag == tag)
				return entity;

			for (const auto childId : entity.Children())
			{
				Entity descendant = TryGetDescendantEntityWithTag(GetEntityWithUUID(childId), tag);
				if (descendant)
					return descendant;
			}
		}
		return {};
	}

	void Scene::SortEntities()
	{
		m_Registry.sort<IDComponent>([&](const auto lhs, const auto rhs)
		{
			auto lhsEntity = m_EntityIDMap.find(lhs.ID);
			auto rhsEntity = m_EntityIDMap.find(rhs.ID);
			return static_cast<uint32_t>(lhsEntity->second) < static_cast<uint32_t>(rhsEntity->second);
		});
	}

	void Scene::ConvertToLocalSpace(Entity entity)
	{
		HZ_PROFILE_FUNC();

		Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());

		if (!parent)
			return;

		auto& transform = entity.Transform();
		glm::mat4 parentTransform = GetWorldSpaceTransformMatrix(parent);
		glm::mat4 localTransform = glm::inverse(parentTransform) * transform.GetTransform();
		transform.SetTransform(localTransform);
	}

	void Scene::ConvertToWorldSpace(Entity entity)
	{
		HZ_PROFILE_FUNC();

		Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());

		if (!parent)
			return;

		glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
		auto& entityTransform = entity.Transform();
		entityTransform.SetTransform(transform);
	}

	glm::mat4 Scene::GetWorldSpaceTransformMatrix(Entity entity)
	{
		HZ_PROFILE_FUNC();

		glm::mat4 transform(1.0f);

		Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());
		if (parent)
			transform = GetWorldSpaceTransformMatrix(parent);

		return transform * entity.Transform().GetTransform();
	}

	void Scene::SetWorldSpaceTransformMatrix(Entity entity, const glm::mat4& transform)
	{
		HZ_PROFILE_FUNC();

		Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());
		glm::mat4 parentTransform = parent ? GetWorldSpaceTransformMatrix(parent) : glm::mat4(1.0f);
		glm::mat4 localTransform = glm::inverse(parentTransform) * transform;
		entity.Transform().SetTransform(localTransform);
	}

	// TODO: Definitely cache this at some point
	TransformComponent Scene::GetWorldSpaceTransform(Entity entity)
	{
		HZ_PROFILE_FUNC();

		glm::mat4 transform = GetWorldSpaceTransformMatrix(entity);
		TransformComponent transformComponent;
		transformComponent.SetTransform(transform);
		return transformComponent;
	}

	void Scene::SetWorldSpaceTransform(Entity entity, const TransformComponent& transform)
	{
		HZ_PROFILE_FUNC();

		Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());
		glm::mat4 parentTransform = parent ? GetWorldSpaceTransformMatrix(parent) : glm::mat4(1.0f);
		glm::mat4 localTransform = glm::inverse(parentTransform) * transform.GetTransform();
		entity.Transform().SetTransform(localTransform);
	}

	void Scene::ParentEntity(Entity entity, Entity parent)
	{
		HZ_PROFILE_FUNC();

		if (parent.IsDescendantOf(entity))
		{
			UnparentEntity(parent);

			Entity newParent = TryGetEntityWithUUID(entity.GetParentUUID());
			if (newParent)
			{
				UnparentEntity(entity);
				ParentEntity(parent, newParent);
			}
		}
		else
		{
			Entity previousParent = TryGetEntityWithUUID(entity.GetParentUUID());

			if (previousParent)
				UnparentEntity(entity);
		}

		entity.SetParentUUID(parent.GetUUID());
		parent.Children().push_back(entity.GetUUID());

		ConvertToLocalSpace(entity);
	}

	void Scene::UnparentEntity(Entity entity, bool convertToWorldSpace)
	{
		HZ_PROFILE_FUNC();

		Entity parent = TryGetEntityWithUUID(entity.GetParentUUID());
		if (!parent)
			return;

		auto& parentChildren = parent.Children();
		parentChildren.erase(std::remove(parentChildren.begin(), parentChildren.end(), entity.GetUUID()), parentChildren.end());

		if (convertToWorldSpace)
			ConvertToWorldSpace(entity);

		entity.SetParentUUID(0);
	}

	// Copy to runtime
	void Scene::CopyTo(Ref<Scene>& target, EntityDomain includeDomain)
	{
		HZ_PROFILE_FUNC();
		target->m_Name = m_Name;

		// Environment
		target->m_Light = m_Light;
		target->m_LightMultiplier = m_LightMultiplier;

		target->m_Environment = m_Environment;
		target->m_SkyboxLod = m_SkyboxLod;

		std::unordered_map<UUID, entt::entity> enttMap;
		auto idComponents = m_Registry.view<IDComponent>();
		for (auto entity : idComponents)
		{
			auto uuid = m_Registry.get<IDComponent>(entity).ID;
			auto name = m_Registry.get<TagComponent>(entity).Tag;
			auto domain = m_Registry.get<DomainComponent>(entity).Domain;
			if (domain == includeDomain)
			{
				Entity e = target->CreateEntityWithID(uuid, domain, name, /*shouldSort=*/false);
				enttMap[uuid] = e.m_EntityHandle;
			}
		}

		// Sort IdComponent by by entity handle (which is essentially the order in which they were created)
		// This ensures a consistent ordering when iterating IdComponent (for example: when rendering scene hierarchy panel)
		target->SortEntities();

		auto copyComponent = [this, &target, &enttMap]<typename TComponent>()
		{
			CopyComponent<TComponent>(target->m_Registry, m_Registry, enttMap);
		};
		CopyableComponents::InvokeOnRegisteredTypes(copyComponent);

		CopyComponent<RelationshipComponent>(target->m_Registry, m_Registry, enttMap);

		CopyComponent<RigidBodyComponent>(target->m_Registry, m_Registry, enttMap);
		CopyComponent<CharacterControllerComponent>(target->m_Registry, m_Registry, enttMap);

		target->SetPhysics2DGravity(GetPhysics2DGravity());

		target->m_ViewportLeft = m_ViewportLeft;
		target->m_ViewportTop = m_ViewportTop;
		target->m_ViewportRight = m_ViewportRight;
		target->m_ViewportBottom = m_ViewportBottom;

		// Each entity with an animation component needs to be given its own
		// independent instance of the animation graph.
		// Otherwise things that happen in runtime scene animation graphs will propagate
		// back to the editor scene animation graphs.
		for (auto src : m_Registry.view<AnimationComponent>())
		{
			auto dest = enttMap.at(m_Registry.get<IDComponent>(src).ID);

			Entity srcEntity = { src, this };
			Entity destEntity = { dest, target.Raw() };
			DuplicateAnimationInstance(destEntity, srcEntity);
			//BuildBoneEntityIds(destEntity);  // Note (0x): rebuilding bone entity ids is not needed because the ids are the same in the target
			auto& anim = destEntity.GetComponent<AnimationComponent>();
			anim.RootBoneTransform = FindRootBoneTransform(destEntity, anim.BoneEntityIds);
		}

		m_ScriptStorage.CopyTo(target->m_ScriptStorage);
	}

	Ref<Scene> Scene::GetScene(UUID uuid)
	{
		if (s_ActiveScenes.find(uuid) != s_ActiveScenes.end())
			return s_ActiveScenes.at(uuid);

		return {};
	}

	float Scene::GetPhysics2DGravity() const
	{
		return m_Registry.get<Box2DWorldComponent>(m_SceneEntity).World->GetGravity().y;
	}

	void Scene::SetPhysics2DGravity(float gravity)
	{
		m_Registry.get<Box2DWorldComponent>(m_SceneEntity).World->SetGravity({ 0.0f, gravity });
	}

	Ref<PhysicsScene> Scene::GetPhysicsScene() const
	{
		if (!m_Registry.has<PhysicsSceneComponent>(m_SceneEntity))
			return nullptr;
		return m_Registry.get<PhysicsSceneComponent>(m_SceneEntity).PhysicsWorld;
	}

	void Scene::OnSceneTransition(AssetHandle scene)
	{
		if (m_OnSceneTransitionCallback)
			m_OnSceneTransitionCallback(scene);

		// Debug
		if (!m_OnSceneTransitionCallback)
		{
			HZ_CORE_WARN("Cannot transition scene - no callback set!");
		}
	}


	// For copied AnimationComponent, need to create an independent AnimationGraph instance.
	void Scene::DuplicateAnimationInstance(Entity dest, Entity src)
	{
		HZ_CORE_ASSERT(dest.HasComponent<AnimationComponent>(), "Destination entity does not have AnimationComponent!");
		auto& animDest = dest.GetComponent<AnimationComponent>();
		if (animDest.AnimationGraph)
		{
			if(auto animGraphAsset = AssetManager::GetAsset<AnimationGraphAsset>(animDest.AnimationGraphHandle); animGraphAsset)
			{
				animDest.AnimationGraph = animGraphAsset->CreateInstance(animDest.AnimationGraph->GetMeshHandle());
			}

			auto& animSrc = src.GetComponent<AnimationComponent>();
			for (auto [id, srcValue] : animSrc.AnimationGraph->Ins)
			{
				try
				{
					auto dstValue = animDest.AnimationGraph->InValue(id);
					if (dstValue.isInt32())        dstValue.set(srcValue.getInt32());
					else if (dstValue.isInt64())   dstValue.set(srcValue.getInt64());
					else if (dstValue.isFloat32()) dstValue.set(srcValue.getFloat32());
					else if (dstValue.isFloat64()) dstValue.set(srcValue.getFloat64());
					else if (dstValue.isBool())    dstValue.set(srcValue.getBool());
				}
				catch (const std::out_of_range&)
				{
					;
				}
			}
		}
	}


	Ref<Scene> Scene::CreateEmpty()
	{
		return Ref<Scene>::Create("Empty", false, false);
	}


	static bool IsEntityInDomain(Entity entity, EntityDomain domain)
	{
		EntityDomain entityDomain = entity.Domain();
		return domain == EntityDomain::Both || entityDomain == domain;
	}
	
	
	std::pair<std::unordered_set<AssetHandle>, std::unordered_set<AssetHandle>> Scene::GetAssetList(EntityDomain includeDomain)
	{
		std::unordered_set<AssetHandle> assetList;
		std::unordered_set<AssetHandle> missingAssets;

		auto insertMeshMaterials = [](AssetHandle meshSource, std::unordered_set<AssetHandle>& assetList)
		{
			if (auto meshSourceAsset = AssetManager::GetAsset<MeshSource>(meshSource); meshSourceAsset)
			{
				// Mesh materials
				const auto& materials = meshSourceAsset->GetMaterials();
				assetList.insert(materials.begin(), materials.end());

				for (AssetHandle handle : materials)
				{
					Ref<MaterialAsset> ma = AssetManager::GetAsset<MaterialAsset>(handle);
					std::array<Ref<Texture2D>, 4> textures = {
						ma->GetAlbedoMap(),
						ma->GetNormalMap(),
						ma->GetMetalnessMap(),
						ma->GetRoughnessMap()
					};

					// Textures
					for (auto texture : textures)
					{
						// ignore default 1x1 white texture (handle = 0)
						if (texture && AssetManager::IsAssetHandleValid(texture->Handle))
							assetList.insert(texture->Handle);
					}
				}
			}
		};


		auto insertMaterialTable = [](Ref<MaterialTable> materialTable, std::unordered_set<AssetHandle>& assetList, std::unordered_set<AssetHandle>& missingAssets)
		{
			if (materialTable)
			{
				auto& materialAssets = materialTable->GetMaterials();
				for (auto& [index, materialAssetHandle] : materialAssets)
				{
					if (AssetManager::IsAssetHandleValid(materialAssetHandle))
					{
						assetList.insert(materialAssetHandle);
						Ref<MaterialAsset> materialAsset = AssetManager::GetAsset<MaterialAsset>(materialAssetHandle);
						std::array<Ref<Texture2D>, 4> textures = {
							materialAsset->GetAlbedoMap(),
							materialAsset->GetNormalMap(),
							materialAsset->GetMetalnessMap(),
							materialAsset->GetRoughnessMap()
						};
						// Textures
						for (auto texture : textures)
						{
							if (texture && AssetManager::IsAssetHandleValid(texture->Handle))
								assetList.insert(texture->Handle);
						}
					}
					else
					{
						missingAssets.insert(materialAssetHandle);
					}
				}
			}
		};

		// MeshComponent
		{
			auto view = m_Registry.view<SubmeshComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;

				auto& mc = m_Registry.get<SubmeshComponent>(entity);
				if (mc.Mesh)
				{
					if (AssetManager::GetMemoryAsset(mc.Mesh))
						continue;

					if (AssetManager::IsAssetHandleValid(mc.Mesh))
					{
						assetList.insert(mc.Mesh);

						// MeshSource is required too

						// Note (0x): it's dubious to continue if mesh asset cannot be retrieved.
						//            the result will be that Hazelnut says its successfully built your asset pack,
						//            and you'll be none the wiser as to why when you play the game you can't see some characters
						Ref<Mesh> mesh = AssetManager::GetAsset<Mesh>(mc.Mesh);
						if (!mesh)
							continue;

						auto meshSourceHandle = mesh->GetMeshSource();

						if (auto meshSource = AssetManager::GetAsset<MeshSource>(meshSourceHandle); meshSource)
						{
							assetList.insert(meshSourceHandle);
							insertMeshMaterials(meshSourceHandle, assetList);
						}
						else
						{
							missingAssets.insert(meshSourceHandle);
						}
					}
					else
					{
						missingAssets.insert(mc.Mesh);
					}
				}

				insertMaterialTable(mc.MaterialTable, assetList, missingAssets);
			}
		}

		// StaticMeshComponent
		{
			auto view = m_Registry.view<StaticMeshComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;

				auto& mc = m_Registry.get<StaticMeshComponent>(entity);
				if (mc.StaticMesh)
				{
					if (AssetManager::GetMemoryAsset(mc.StaticMesh))
						continue;

					if (AssetManager::IsAssetHandleValid(mc.StaticMesh))
					{
						assetList.insert(mc.StaticMesh);

						// MeshSource is required too
						Ref<StaticMesh> mesh = AssetManager::GetAsset<StaticMesh>(mc.StaticMesh);
						// Note (0x): it's dubious to continue if mesh asset cannot be retrieved.
						//            the result will be that Hazelnut says its successfully built your asset pack,
						//            and you'll be none the wiser as to why when you play the game you can't see some objects
						if (!mesh)
							continue;

						auto meshSourceHandle = mesh->GetMeshSource();

						if (auto meshSource = AssetManager::GetAsset<MeshSource>(meshSourceHandle); meshSource)
						{
							assetList.insert(meshSourceHandle);
							insertMeshMaterials(meshSourceHandle, assetList);
						}
						else
						{
							missingAssets.insert(meshSourceHandle);
						}
					}
					else
					{
						missingAssets.insert(mc.StaticMesh);
					}
				}

				insertMaterialTable(mc.MaterialTable, assetList, missingAssets);
			}
		}

		// TileRendererComponent
		{
			auto view = m_Registry.view<TileRendererComponent>();
			for (auto entity : view)
			{
			
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;
			
				auto& trc = m_Registry.get<TileRendererComponent>(entity);
				if (trc.StaticMesh)
				{
					if (AssetManager::GetMemoryAsset(trc.StaticMesh))
						continue;

					if (AssetManager::IsAssetHandleValid(trc.StaticMesh))
					{
						assetList.insert(trc.StaticMesh);

						// MeshSource is required too
						Ref<StaticMesh> mesh = AssetManager::GetAsset<StaticMesh>(trc.StaticMesh);
						// Note (0x): it's dubious to continue if mesh asset cannot be retrieved.
						//            the result will be that Hazelnut says its successfully built your asset pack,
						//            and you'll be none the wiser as to why when you play the game you can't see some objects
						if (!mesh)
							continue;

						auto meshSourceHandle = mesh->GetMeshSource();

						if (auto meshSource = AssetManager::GetAsset<MeshSource>(meshSourceHandle); meshSource)
						{
							assetList.insert(meshSourceHandle);
							insertMeshMaterials(meshSourceHandle, assetList);
						}
						else
						{
							missingAssets.insert(meshSourceHandle);
						}
					}
					else
					{
						missingAssets.insert(trc.StaticMesh);
					}
				}

				for (const auto& materialTable : trc.Materials)
				{
					insertMaterialTable(materialTable, assetList, missingAssets);
				}
			}
		}

		// AnimationComponent
		{
			auto view = m_Registry.view<AnimationComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;

				const auto& ac = m_Registry.get<AnimationComponent>(entity);
				if (AssetManager::GetMemoryAsset(ac.AnimationGraphHandle))
					continue;

				if (AssetManager::IsAssetHandleValid(ac.AnimationGraphHandle) && ac.AnimationGraph)
				{
					if (auto animationGraph = AssetManager::GetAsset<AnimationGraphAsset>(ac.AnimationGraphHandle); animationGraph)
					{
						assetList.insert(ac.AnimationGraphHandle);

						auto meshHandle = animationGraph->GetMeshHandle();
						if (auto mesh = AssetManager::GetAsset<Mesh>(meshHandle); mesh)
						{
							assetList.insert(mesh->Handle);
							if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
							{
								assetList.insert(meshSource->Handle);
							}
							else
							{
								missingAssets.insert(mesh->GetMeshSource());
							}
						}

						const auto& animationHandles = animationGraph->GetAnimationHandles();
						for (auto animationHandle : animationHandles)
						{
							if (auto animationAsset = AssetManager::GetAsset<AnimationAsset>(animationHandle); animationAsset && animationAsset->GetAnimation())
							{
								assetList.insert(animationAsset->Handle);

								auto meshSource = animationAsset->GetAnimationSource();
								if (meshSource && AssetManager::IsAssetHandleValid(meshSource))
								{
									assetList.insert(meshSource);
									// Don't need materials for animation mesh source
									//InsertMeshMaterials(source, assetList);
								}
								else
								{
									missingAssets.insert(meshSource);
								}

								if (auto meshHandle = animationAsset->GetMeshHandle(); meshHandle && AssetManager::IsAssetHandleValid(meshHandle))
								{
									assetList.insert(meshHandle);
									if (auto mesh = AssetManager::GetAsset<Mesh>(meshHandle); mesh)
									{
										if (auto meshSource = AssetManager::GetAsset<MeshSource>(mesh->GetMeshSource()); meshSource)
										{
											assetList.insert(meshSource->Handle);
											// Don't need materials for animated mesh;s mesh source
											//InsertMeshMaterials(source, assetList);
										}
										else
										{
											missingAssets.insert(mesh->GetMeshSource());
										}
									}
								}
							}
							else
							{
								missingAssets.insert(animationHandle);
							}
						}
					}
					else
					{
						missingAssets.insert(ac.AnimationGraphHandle);
					}
				}
			}
		}

		// ScriptComponent
		{
			auto view = m_Registry.view<IDComponent, ScriptComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;

				const auto& idComponent = m_Registry.get<IDComponent>(entity);
				const auto& sc = m_Registry.get<ScriptComponent>(entity);

				if (sc.ScriptID && false) // These are referenced script classes (no need to load)
				{
					if (AssetManager::GetMemoryAsset(sc.ScriptID))
						continue;

					if (AssetManager::IsAssetHandleValid(sc.ScriptID))
					{
						assetList.insert(sc.ScriptID);
					}
					else
					{
						missingAssets.insert(sc.ScriptID);
					}
				}

				if (m_ScriptStorage.EntityStorage.contains(idComponent.ID))
				{
					const auto& scriptStorage = m_ScriptStorage.EntityStorage.at(idComponent.ID);

					for (const auto&[fieldID, fieldStorage] : scriptStorage.Fields)
					{
						if (FieldUtils::IsAssetType(fieldStorage.GetType()))
						{
							if (!fieldStorage.IsArray())
							{
								AssetHandle handle = fieldStorage.GetValue<uint64_t>();

								if (AssetManager::GetMemoryAsset(handle))
									continue;

								if (AssetManager::IsAssetHandleValid(handle))
								{
									assetList.insert(handle);
								}
								else
								{
									missingAssets.insert(handle);
								}
							}
							else
							{
								for (uint32_t i = 0; i < (uint32_t)fieldStorage.GetLength(); i++)
								{
									AssetHandle handle = fieldStorage.GetValue<uint64_t>(i);

									if (AssetManager::GetMemoryAsset(handle))
										continue;

									if (AssetManager::IsAssetHandleValid(handle))
										assetList.insert(handle);
									else
										missingAssets.insert(handle);
								}
							}
						}
					}
				}
			}
		}

		// SpriteRendererComponent
		{
			auto view = m_Registry.view<SpriteRendererComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;


				const auto& src = m_Registry.get<SpriteRendererComponent>(entity);
				if (src.Texture)
				{
					if (AssetManager::GetMemoryAsset(src.Texture))
						continue;

					if (AssetManager::IsAssetHandleValid(src.Texture))
					{
						assetList.insert(src.Texture);
					}
					else
					{
						missingAssets.insert(src.Texture);
					}
				}
			}
		}

		// TextComponent
		{
			auto view = m_Registry.view<TextComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;

				const auto& tc = m_Registry.get<TextComponent>(entity);
				if (tc.FontHandle)
				{
					if (AssetManager::GetMemoryAsset(tc.FontHandle))
						continue;

					if (AssetManager::IsAssetHandleValid(tc.FontHandle))
					{
						assetList.insert(tc.FontHandle);
					}
					else
					{
						missingAssets.insert(tc.FontHandle);
					}
				}
			}
		}

		// BoxColliderComponent
		{
			auto view = m_Registry.view<BoxColliderComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;


				const auto& bcc = m_Registry.get<BoxColliderComponent>(entity);
			}
		}

		// SphereColliderComponent
		{
			auto view = m_Registry.view<SphereColliderComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;

				const auto& scc = m_Registry.get<SphereColliderComponent>(entity);
			}
		}

		// CapsuleColliderComponent
		{
			auto view = m_Registry.view<CapsuleColliderComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;

				const auto& ccc = m_Registry.get<CapsuleColliderComponent>(entity);
			}
		}

		// MeshColliderComponent
		{
			auto view = m_Registry.view<MeshColliderComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;

				const auto& mcc = m_Registry.get<MeshColliderComponent>(entity);
				if (mcc.ColliderAsset)
				{
					if (AssetManager::GetMemoryAsset(mcc.ColliderAsset))
						continue;

					if (AssetManager::IsAssetHandleValid(mcc.ColliderAsset))
					{
						assetList.insert(mcc.ColliderAsset);
					}
					else
					{
						missingAssets.insert(mcc.ColliderAsset);
					}
				}
			}
		}

		// SkyLightComponent
		{
			auto view = m_Registry.view<SkyLightComponent>();
			for (auto entity : view)
			{
				if (!IsEntityInDomain(Entity(entity, this), includeDomain))
					continue;

				const auto& slc = m_Registry.get<SkyLightComponent>(entity);
				if (slc.SceneEnvironment)
				{
					if (AssetManager::GetMemoryAsset(slc.SceneEnvironment))
						continue;

					if (AssetManager::IsAssetHandleValid(slc.SceneEnvironment))
					{
						assetList.insert(slc.SceneEnvironment);
					}
					else
					{
						missingAssets.insert(slc.SceneEnvironment);
					}
				}
			}
		}

		// Prefabs
		if (false)
		{
			SceneSerializer serializer(nullptr);
			const auto& sceneMetadata = Project::GetEditorAssetManager()->GetMetadata(Handle);
			serializer.DeserializeReferencedPrefabs(Project::GetActiveAssetDirectory() / sceneMetadata.FilePath, assetList);
		}

		//HZ_CORE_WARN("{} assets ({} missing)", assetList.size(), missingAssets.size());
		return { assetList, missingAssets };
	}

}
