#include "hzpch.h"
#include "Prefab.h"

#include "CopyableComponents.h"
#include "Scene.h"

#include "Hazel/Asset/AssetImporter.h"
#include "Hazel/Asset/AssetManager.h"

#ifndef HZ_HEADLESS
#include "Hazel/Audio/AudioComponent.h"
#endif

namespace Hazel {

	Entity Prefab::CreatePrefabFromEntity(Entity entity)
	{
		HZ_CORE_ASSERT(Handle);

		Entity newEntity = m_Scene->CreateEntity();

		newEntity.AddComponent<PrefabComponent>(Handle, newEntity.GetComponent<IDComponent>().ID);

		auto copyComponentIfExists = [this, newEntity, entity]<typename TComponent>()
		{
			entity.m_Scene->CopyComponentIfExists<TComponent>(newEntity, m_Scene->m_Registry, entity);
		};
		CopyableComponents::InvokeOnRegisteredTypesExcluding<PrefabComponent>(copyComponentIfExists);

		// RigidBody and CharacterController components must be copied last because they depend on Transform and Collider components
		entity.m_Scene->CopyComponentIfExists<RigidBodyComponent>(newEntity, m_Scene->m_Registry, entity);
		entity.m_Scene->CopyComponentIfExists<CharacterControllerComponent>(newEntity, m_Scene->m_Registry, entity);

#if _DEBUG && 0
		// Check that nothing has been forgotten...
		bool foundAll = true;
		entity.m_Scene->m_Registry.visit(entity, [&](entt::id_type type) {
			if (type != entt::type_index<RelationshipComponent>().value())
			{
				bool foundOne = false;
				m_Scene->m_Registry.visit(newEntity, [type, &foundOne](entt::id_type newType) {if (newType == type) foundOne = true; });
				foundAll = foundAll && foundOne;
			}
		});
		HZ_CORE_ASSERT(foundAll, "At least one component was not duplicated - have you added a new component type and not dealt with it here?");
#endif

		if (newEntity.HasComponent<AnimationComponent>())
		{
			entity.m_Scene->DuplicateAnimationInstance(newEntity, entity);
		}

		for (auto childId : entity.Children())
		{
			Entity childDuplicate = CreatePrefabFromEntity(entity.m_Scene->GetEntityWithUUID(childId));

			childDuplicate.SetParentUUID(newEntity.GetUUID());
			newEntity.Children().push_back(childDuplicate.GetUUID());
		}

		if (newEntity.HasComponent<ScriptComponent>())
		{
			const auto& scriptComponent = newEntity.GetComponent<ScriptComponent>();
			newEntity.m_Scene->m_ScriptStorage.InitializeEntityStorage(scriptComponent.ScriptID, newEntity.GetUUID());
			entity.m_Scene->m_ScriptStorage.CopyEntityStorage(entity.GetUUID(), newEntity.GetUUID(), newEntity.m_Scene->m_ScriptStorage);
		}

		return newEntity;
	}

	Prefab::Prefab()
	{
		m_Scene = Scene::CreateEmpty();
	}

	Prefab::~Prefab()
	{
	}

	void Prefab::Create(Entity entity, bool serialize)
	{
		// Create new scene
		m_Scene = Scene::CreateEmpty();
		m_Entity = CreatePrefabFromEntity(entity);

		// Need to rebuild mapping of meshes -> bones because the prefab entity
		// will have newly generated UUIDs for all the bone entities.
		// This has to be done after the entire hierarchy of entities in the prefab
		// has been created.
		m_Scene->BuildBoneEntityIds(m_Entity);

		if (serialize)
			AssetImporter::Serialize(this);
	}

	std::pair<std::unordered_set<AssetHandle>, std::unordered_set<AssetHandle>> Prefab::GetAssetList(bool recursive)
	{
		auto [prefabAssetList, missingPrefabAssets] = m_Scene->GetAssetList();
		if (!recursive)
			return { prefabAssetList, missingPrefabAssets };

		for (AssetHandle handle : prefabAssetList)
		{
			if (!AssetManager::IsAssetHandleValid(handle))
				continue;

			const auto& metadata = Project::GetEditorAssetManager()->GetMetadata(handle);
			if (metadata.Type == AssetType::Prefab)
			{
				Ref<Prefab> prefab = AssetManager::GetAsset<Prefab>(handle);
				auto [childPrefabAssetList, childPrefabMissingAssets] = prefab->GetAssetList(true);
				prefabAssetList.insert(childPrefabAssetList.begin(), childPrefabAssetList.end());
				missingPrefabAssets.insert(childPrefabMissingAssets.begin(), childPrefabMissingAssets.end());
			}
		}

		return { prefabAssetList, missingPrefabAssets };
	}

}
