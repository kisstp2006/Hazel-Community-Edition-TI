#include "hzpch.h"
#include "ScriptGlue.h"

#include "Hazel/Animation/AnimationGraph.h"
#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Core/Application.h"
#include "Hazel/Core/Events/EditorEvents.h"
#include "Hazel/Core/Hash.h"
#include "Hazel/Core/Math/Noise.h"
#include "Hazel/ImGui/ImGuiEx.h"
#include "Hazel/Physics/PhysicsLayer.h"
#include "Hazel/Physics2D/Physics2D.h"
#include "Hazel/Reflection/TypeName.h"
#include "Hazel/Renderer/MeshFactory.h"
#include "Hazel/Renderer/SceneRenderer.h"
#include "Hazel/Scene/Scene.h"
#include "Hazel/Scene/Prefab.h"
#include "Hazel/Script/ScriptEngine.h"
#include "Hazel/Utilities/AnimationUtils.h"
#include "Hazel/Utilities/TypeInfo.h"

#ifndef HZ_HEADLESS
#include "Hazel/Audio/AudioComponent.h"
#include "Hazel/Audio/AudioEngine.h"
#include "Hazel/Audio/AudioEvents/AudioCommandRegistry.h"
#include "Hazel/Audio/AudioPlayback.h"

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#endif

#include <box2d/box2d.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Hazel/Script/ScriptGlueHelpers.h"

namespace Hazel {
	std::unordered_map<Coral::TypeId, std::function<void(Entity&)>> s_CreateComponentFuncs;
	std::unordered_map<Coral::TypeId, std::function<bool(Entity&)>> s_HasComponentFuncs;
	std::unordered_map<Coral::TypeId, std::function<void(Entity&)>> s_RemoveComponentFuncs;

	void ScriptGlue::RegisterGlue(Coral::ManagedAssembly& coreAssembly)
	{
		if (!s_CreateComponentFuncs.empty())
		{
			s_CreateComponentFuncs.clear();
			s_HasComponentFuncs.clear();
			s_RemoveComponentFuncs.clear();
		}

		RegisterComponentTypes(coreAssembly);
		InternalCalls::RegisterInternalCalls(coreAssembly);

		coreAssembly.UploadInternalCalls();
	}

	void ScriptGlue::RegisterComponentTypes(Coral::ManagedAssembly& coreAssembly)
	{
		// TODO(Emily): I would like to move component declarations into script glue
		//  			and simplify the process of adding a component with codegen but
		//  			it would require a lot more rework and probably needs some
		//  			consensus from the team.

		RegisterManagedComponent<TransformComponent>(coreAssembly);
		RegisterManagedComponent<TagComponent>(coreAssembly);
		RegisterManagedComponent<SubmeshComponent>(coreAssembly); // Note: C++ SubmeshComponent is mapped to C# MeshComponent (so as to not break old scripts)
		RegisterManagedComponent<StaticMeshComponent>(coreAssembly);
		RegisterManagedComponent<AnimationComponent>(coreAssembly);
		RegisterManagedComponent<ScriptComponent>(coreAssembly);
		RegisterManagedComponent<CameraComponent>(coreAssembly);
		RegisterManagedComponent<DirectionalLightComponent>(coreAssembly);
		RegisterManagedComponent<PointLightComponent>(coreAssembly);
		RegisterManagedComponent<SpotLightComponent>(coreAssembly);
		RegisterManagedComponent<SkyLightComponent>(coreAssembly);
		RegisterManagedComponent<TileRendererComponent>(coreAssembly);
		RegisterManagedComponent<SpriteRendererComponent>(coreAssembly);
		RegisterManagedComponent<RigidBody2DComponent>(coreAssembly);
		RegisterManagedComponent<BoxCollider2DComponent>(coreAssembly);
		RegisterManagedComponent<RigidBodyComponent>([](Entity& entity)
		{
			RigidBodyComponent component;
			component.EnableDynamicTypeChange = true;
			entity.AddComponent<RigidBodyComponent>(component);
		}, coreAssembly);
		RegisterManagedComponent<BoxColliderComponent>(coreAssembly);
		RegisterManagedComponent<SphereColliderComponent>(coreAssembly);
		RegisterManagedComponent<CapsuleColliderComponent>(coreAssembly);
		RegisterManagedComponent<MeshColliderComponent>(coreAssembly);
		RegisterManagedComponent<CharacterControllerComponent>(coreAssembly);
		RegisterManagedComponent<TextComponent>(coreAssembly);
		HZ_NOT_HEADLESS(RegisterManagedComponent<AudioListenerComponent>(coreAssembly));
		HZ_NOT_HEADLESS(RegisterManagedComponent<AudioComponent>(coreAssembly));
	}


	namespace InternalCallsHelpers {

		Entity GetEntity(uint64_t entityID)
		{
			Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
			HZ_CORE_VERIFY(scene, "No active scene!");
			return scene->TryGetEntityWithUUID(entityID);
		}

		void TeleportPhysicsBody(Entity& entity)
		{
			if (auto* rbc = entity.TryGetComponent<RigidBodyComponent>(); rbc)
			{
				if (auto rigidBody = GetRigidBody(entity.GetUUID()); rigidBody)
				{
					Ref<Scene> scene = Scene::GetScene(entity.GetSceneUUID());
					HZ_CORE_VERIFY(scene, "No scene active?");

					const TransformComponent worldTransform = scene->GetWorldSpaceTransform(entity);

					switch (rbc->BodyType)
					{
						case EBodyType::Dynamic:
							WarnWithTrace("Setting the transform on a dynamic RigidBody. This will 'teleport' the body!");
							[[fallthrough]];
						case EBodyType::Kinematic:
							GetPhysicsScene()->Teleport(entity, worldTransform.Translation, worldTransform.GetRotation(), true);
							break;
						case EBodyType::Static:
							rigidBody->SetTranslation(worldTransform.Translation);
							rigidBody->SetRotation(worldTransform.GetRotation());
							break;
					}
				}
				else
				{
					ErrorWithTrace("No rigid body found for entity '{}'!", entity.Name());
				}
			}
			else if (auto* ccc = entity.TryGetComponent<CharacterControllerComponent>(); ccc)
			{
				if (auto characterController = GetCharacterController(entity.GetUUID()); characterController)
				{
					WarnWithTrace("Setting the translation on a character controller. This will 'teleport' the character!");

					Ref<Scene> scene = Scene::GetScene(entity.GetSceneUUID());
					HZ_CORE_VERIFY(scene, "No scene active?");
					const TransformComponent worldTransform = scene->GetWorldSpaceTransform(entity);
					characterController->SetTranslation(worldTransform.Translation);
					characterController->SetRotation(worldTransform.GetRotation());
				}
				else
				{
					ErrorWithTrace("No character controller found for entity '{}'!", entity.Name());
				}
			}
		}

		Ref<PhysicsScene> GetPhysicsScene()
		{
			Ref<Scene> entityScene = ScriptEngine::GetInstance().GetCurrentScene();

			if (!entityScene->IsPlaying())
				return nullptr;

			return entityScene->GetPhysicsScene();
		}

		Ref<PhysicsBody> GetRigidBody(uint64_t entityID)
		{
			Ref<Scene> entityScene = ScriptEngine::GetInstance().GetCurrentScene();

			if (!entityScene->IsPlaying())
				return nullptr;

			Entity entity = entityScene->TryGetEntityWithUUID(entityID);
			HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

			Ref<PhysicsScene> physicsScene = entityScene->GetPhysicsScene();

			if (!physicsScene)
				return nullptr;

			return physicsScene->GetBody(entity);
		}

		Ref<CharacterController> GetCharacterController(uint64_t entityID)
		{
			Ref<Scene> entityScene = ScriptEngine::GetInstance().GetCurrentScene();

			if (!entityScene->IsPlaying())
				return nullptr;

			Entity entity = entityScene->TryGetEntityWithUUID(entityID);
			HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

			Ref<PhysicsScene> physicsScene = entityScene->GetPhysicsScene();

			if (!physicsScene)
				return nullptr;

			return physicsScene->GetCharacterController(entity);
		}

		Ref<CharacterController> GetPhysicsController(Entity entity)
		{
			Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
			HZ_CORE_ASSERT(scene, "No scene active!");
			Ref<PhysicsScene> physicsScene = scene->GetPhysicsScene();
			HZ_CORE_ASSERT(physicsScene, "No physics scene active!");
			return physicsScene->GetCharacterController(entity);
		}

		Ref<MaterialAsset> GetMaterialAsset(const char* functionName, uint64_t entityID, AssetHandle meshHandle, AssetHandle materialHandle)
		{
			if (!AssetManager::IsAssetHandleValid(meshHandle))
			{
				// NOTE(Peter): This means the material is expected to be an actual asset, referenced directly
				Ref<MaterialAsset> material = AssetManager::GetAsset<MaterialAsset>(materialHandle);

				if (!material)
				{
					ErrorWithTrace("Failed to get a material asset with handle {}, no such asset exists!", materialHandle);
					return nullptr;
				}

				return material;
			}

			Ref<MaterialTable> materialTable = nullptr;
			if (entityID == 0)
			{

				if (AssetManager::GetAssetType(meshHandle) == AssetType::Mesh)
				{
					auto mesh = AssetManager::GetAsset<Mesh>(meshHandle);

					if (!mesh)
					{
						ErrorWithTrace("Invalid mesh instance!");
						return nullptr;
					}

					materialTable = mesh->GetMaterials();
				}
				else if (AssetManager::GetAssetType(meshHandle) == AssetType::StaticMesh)
				{
					auto staticMesh = AssetManager::GetAsset<StaticMesh>(meshHandle);

					if (!staticMesh)
					{
						ErrorWithTrace("Invalid mesh instance!");
						return nullptr;
					}

					materialTable = staticMesh->GetMaterials();
				}
				else
				{
					ErrorWithTrace("meshHandle doesn't correspond with a Mesh? AssetType: {}", Hazel::Utils::AssetTypeToString(AssetManager::GetAssetType(meshHandle)));
					return nullptr;
				}
			}
			else
			{
				// This material is expected to be on a component
				auto entity = GetEntity(entityID);
				HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

				if (entity.HasComponent<SubmeshComponent>())
				{
					materialTable = entity.GetComponent<SubmeshComponent>().MaterialTable;
				}
				else if (entity.HasComponent<StaticMeshComponent>())
				{
					materialTable = entity.GetComponent<StaticMeshComponent>().MaterialTable;
				}
				else
				{
					ErrorWithTrace("Invalid component!");
					return nullptr;
				}
			}

			if (materialTable == nullptr || materialTable->GetMaterialCount() == 0)
			{
				ErrorWithTrace("Mesh has no materials!");
				return nullptr;
			}

			Ref<MaterialAsset> materialInstance = nullptr;

			for (const auto& [materialIndex, material] : materialTable->GetMaterials())
			{
				if (material == materialHandle)
				{
					materialInstance = AssetManager::GetAsset<MaterialAsset>(material);
					break;
				}
			}

			if (materialInstance == nullptr)
				ErrorWithTrace("This appears to be an invalid Material!");

			return materialInstance;
		}
	}
}
