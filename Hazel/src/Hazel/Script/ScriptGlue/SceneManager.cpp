#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Scene/Scene.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 SceneManager_IsSceneValid(Coral::String inScene)
	{
		return FileSystem::Exists(Project::GetActiveAssetDirectory() / std::string(inScene));
	}

	Coral::Bool32 SceneManager_IsSceneIDValid(Handle sceneHandle)
	{
		return AssetManager::GetAsset<Scene>(sceneHandle) != nullptr;
	}

	void SceneManager_LoadScene(Handle sceneHandle)
	{
		Ref<Scene> activeScene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_ASSERT(activeScene, "No active scene!");
		HZ_ICALL_VALIDATE_PARAM(AssetManager::IsAssetHandleValid(sceneHandle));

		activeScene->OnSceneTransition(sceneHandle);
	}

	void SceneManager_LoadSceneByID(Handle sceneHandle)
	{
		Ref<Scene> activeScene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(activeScene, "No active scene!");

		// TODO(Yan): OnSceneTransition should take scene by AssetHandle, NOT filepath (because this won't work in runtime)
		const auto& metadata = Project::GetEditorAssetManager()->GetMetadata(sceneHandle);

		if (metadata.Type != AssetType::Scene || !metadata.IsValid())
		{
			ErrorWithTrace("Tried to load a scene with an invalid ID ('{}')", (Handle)sceneHandle);
			return;
		}

		activeScene->OnSceneTransition(sceneHandle);
	}

	uint64_t SceneManager_GetCurrentSceneID() {
		return ScriptEngine::GetInstance().GetCurrentScene()->GetUUID();
	}

	Coral::String SceneManager_GetCurrentSceneName()
	{
		//TODO: It would be good if this could take an AssetHandle and return the name of the specified scene
		//return activeScene = AssetManager::GetAsset<Scene>(assetHandle)->GetName();

		Ref<Scene> activeScene = ScriptEngine::GetInstance().GetCurrentScene();
		return Coral::String::New(activeScene->GetName());
	}
}
