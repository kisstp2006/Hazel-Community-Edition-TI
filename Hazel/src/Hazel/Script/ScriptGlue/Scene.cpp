#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Core/Application.h"
#include "Hazel/Core/Events/EditorEvents.h"
#include "Hazel/Project/Project.h"
#include "Hazel/Scene/Prefab.h"

#include <Coral/Type.hpp>
#include <Coral/String.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	uint64_t Scene_FindEntityByTag(Coral::String tag)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		Entity entity = scene->TryGetEntityWithTag(tag);
		return entity ? entity.GetUUID() : UUID(0);
	}

	Coral::Bool32 Scene_IsEntityValid(uint64_t entityID)
	{
		if (entityID == 0)
			return false;

		return (Coral::Bool32)(ScriptEngine::GetInstance().GetCurrentScene()->TryGetEntityWithUUID(entityID));
	}

	uint64_t Scene_CreateEntity(Coral::String tag)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		return scene->CreateEntity(tag).GetUUID();
	}

	uint64_t Scene_InstantiatePrefab(Handle prefabHandle)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");

		Ref<Prefab> prefab = AssetManager::GetAsset<Prefab>(prefabHandle);
		if (prefab == nullptr)
		{
			WarnWithTrace("Cannot instantiate prefab. No prefab with handle {} found.", prefabHandle);
			return 0;
		}

		return scene->Instantiate(prefab).GetUUID();
	}

	uint64_t Scene_InstantiatePrefabWithTRS(Handle prefabHandle, glm::vec3* inTranslation, glm::vec3* inRotation, glm::vec3* inScale)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");

		Ref<Prefab> prefab = AssetManager::GetAsset<Prefab>(prefabHandle);
		if (prefab == nullptr)
		{
			WarnWithTrace("Cannot instantiate prefab. No prefab with handle {} found.", prefabHandle);
			return 0;
		}

		return scene->Instantiate(prefab, inTranslation, inRotation, inScale).GetUUID();
	}

	uint64_t Scene_InstantiatePrefabWithT(Handle prefabHandle, glm::vec3* inTranslation)
	{
		return Scene_InstantiatePrefabWithTRS(prefabHandle, inTranslation, nullptr, nullptr);
	}

	uint64_t Scene_InstantiatePrefabWithTR(Handle prefabHandle, glm::vec3* inTranslation, glm::vec3* inRotation)
	{
		return Scene_InstantiatePrefabWithTRS(prefabHandle, inTranslation, inRotation, nullptr);
	}

	uint64_t Scene_InstantiateChildPrefab(uint64_t parentID, Handle prefabHandle)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		Entity parent = scene->TryGetEntityWithUUID(parentID);
		HZ_ICALL_VALIDATE_PARAM_V(parent, parentID);

		Ref<Prefab> prefab = AssetManager::GetAsset<Prefab>(prefabHandle);
		if (prefab == nullptr)
		{
			ErrorWithTrace("Cannot instantiate prefab. No prefab with handle {} found.", prefabHandle);
			return 0;
		}

		return scene->InstantiateChild(prefab, parent, nullptr, nullptr, nullptr).GetUUID();
	}

	uint64_t Scene_InstantiateChildPrefabWithT(uint64_t parentID, Handle prefabHandle, glm::vec3* inTranslation)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		Entity parent = scene->TryGetEntityWithUUID(parentID);
		HZ_ICALL_VALIDATE_PARAM_V(parent, parentID);

		Ref<Prefab> prefab = AssetManager::GetAsset<Prefab>(prefabHandle);
		if (prefab == nullptr)
		{
			ErrorWithTrace("Cannot instantiate prefab. No prefab with handle {} found.", prefabHandle);
			return 0;
		}

		return scene->InstantiateChild(prefab, parent, inTranslation, nullptr, nullptr).GetUUID();
	}

	uint64_t Scene_InstantiateChildPrefabWithTR(uint64_t parentID, Handle prefabHandle, glm::vec3* inTranslation, glm::vec3* inRotation)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		Entity parent = scene->TryGetEntityWithUUID(parentID);
		HZ_ICALL_VALIDATE_PARAM_V(parent, parentID);

		Ref<Prefab> prefab = AssetManager::GetAsset<Prefab>(prefabHandle);
		if (prefab == nullptr)
		{
			ErrorWithTrace("Cannot instantiate prefab. No prefab with handle {} found.", prefabHandle);
			return 0;
		}

		return scene->InstantiateChild(prefab, parent, inTranslation, inRotation, nullptr).GetUUID();
	}

	uint64_t Scene_InstantiateChildPrefabWithTRS(uint64_t parentID, Handle prefabHandle, glm::vec3* inTranslation, glm::vec3* inRotation, glm::vec3* inScale)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		Entity parent = scene->TryGetEntityWithUUID(parentID);
		HZ_ICALL_VALIDATE_PARAM_V(parent, parentID);

		Ref<Prefab> prefab = AssetManager::GetAsset<Prefab>(prefabHandle);
		if (prefab == nullptr)
		{
			ErrorWithTrace("Cannot instantiate prefab. No prefab with handle {} found.", prefabHandle);
			return 0;
		}

		return scene->InstantiateChild(prefab, parent, inTranslation, inRotation, inScale).GetUUID();
	}

	void Scene_DestroyEntity(uint64_t entityID)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		scene->SubmitToDestroyEntity(entity);
	}

	void Scene_DestroyAllChildren(uint64_t entityID)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		const std::vector<UUID> children = entity.Children();
		for (UUID id : children)
			scene->DestroyEntity(id);
	}

	Coral::Array<uint64_t> Scene_GetEntities()
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");

		auto entities = scene->GetAllEntitiesWith<IDComponent>();
		auto result = Coral::Array<uint64_t>::New(int32_t(entities.size()));
		uint32_t i = 0;
		for (auto entity : entities)
			result[i++]= entities.get<IDComponent>(entity).ID;

		return result;
	}

	Coral::Array<uint64_t> Scene_GetChildrenIDs(uint64_t entityID)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		const auto& children = entity.Children();
		auto result = Coral::Array<uint64_t>::New(int32_t(children.size()));

		for (size_t i = 0; i < children.size(); i++)
			result[i] = children[i];

		return result;
	}

	void Scene_SetTimeScale(float timeScale)
	{
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene!");
		scene->SetTimeScale(timeScale);
	}
}
