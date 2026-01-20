#include "hzpch.h"
#include "Project.h"

#include "Hazel/Asset/AssetManager.h"

#include "Hazel/Physics/PhysicsSystem.h"

#include "Hazel/Script/ScriptEngine.h"

#ifndef HZ_HEADLESS
#include "Hazel/Audio/AudioEngine.h"
#include "Hazel/Audio/AudioEvents/AudioCommandRegistry.h"
#endif

namespace Hazel {

	Project::Project()
	{
		HZ_NOT_HEADLESS(m_AudioCommands = Ref<AudioCommandRegistry>::Create());
	}

	Project::~Project()
	{
	}

	void Project::ReloadScriptEngine()
	{
		auto& scriptEngine = ScriptEngine::GetMutable();
		scriptEngine.Shutdown();
		scriptEngine.Initialize(this);
		scriptEngine.LoadProjectAssembly();
	}

	void Project::SetActive(Ref<Project> project)
	{
		if (s_ActiveProject)
		{
			s_AssetManager->Shutdown();
			HZ_CORE_ASSERT(s_AssetManager->GetRefCount() == 1); // We are shutting everything down.  There should be nothing else holding on to asset manager.
			s_AssetManager = nullptr;
			ScriptEngine::GetMutable().Shutdown();
			PhysicsSystem::Shutdown();
			HZ_NOT_HEADLESS(AudioCommandRegistry::Shutdown());
		}

		s_ActiveProject = project;
		if (s_ActiveProject)
		{
			PhysicsAPI::SetCurrentAPI(s_ActiveProject->GetConfig().CurrentPhysicsAPI);

			s_AssetManager = Ref<EditorAssetManager>::Create();
			PhysicsSystem::Init();

#ifndef HZ_HEADLESS
			MiniAudioEngine::Get().OnProjectLoaded();

			// AudioCommandsRegistry must be deserialized after AssetManager,
			// otherwise all of the command action targets are going to be invalid and cleared!
			WeakRef<AudioCommandRegistry> audioCommands = s_ActiveProject->m_AudioCommands;
			AudioCommandRegistry::Init(audioCommands);
#endif

			ScriptEngine::GetMutable().Initialize(project);
		}
	}

	void Project::SetActiveRuntime(Ref<Project> project, Ref<AssetPack> assetPack)
	{
		if (s_ActiveProject)
		{
			s_AssetManager = nullptr;
			ScriptEngine::GetMutable().Shutdown();
			PhysicsSystem::Shutdown();
			HZ_NOT_HEADLESS(AudioCommandRegistry::Shutdown());
		}

		s_ActiveProject = project;
		if (s_ActiveProject)
		{
			s_AssetManager = Ref<RuntimeAssetManager>::Create();
			Project::GetRuntimeAssetManager()->SetAssetPack(assetPack);

			PhysicsSystem::Init();

#ifndef HZ_HEADLESS
			// AudioCommandsRegistry must be deserialized after AssetManager,
			// otherwise all of the command action targets are going to be invalid and cleared!
			WeakRef<AudioCommandRegistry> audioCommands = s_ActiveProject->m_AudioCommands;
			//if (!runtime)
			MiniAudioEngine::Get().OnProjectLoaded();
			AudioCommandRegistry::Init(audioCommands);
#endif
			ScriptEngine::GetMutable().Initialize(project);
		}
	}

	void Project::OnSerialized()
	{
		HZ_NOT_HEADLESS(m_AudioCommands->WriteRegistryToFile(std::filesystem::path(m_Config.ProjectDirectory) / m_Config.AudioCommandsRegistryPath));
	}

	void Project::OnDeserialized()
	{
	}

}
