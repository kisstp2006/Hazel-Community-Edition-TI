#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"
#include "Hazel/Script/ScriptGlue/Types/Transform.h"

#include "Hazel/Audio/AudioPlayback.h"
#include "Hazel/Audio/AudioComponent.h"
#include "Hazel/Audio/AudioEvents/AudioCommandRegistry.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	uint32_t Audio_PostEvent(Audio::CommandID eventID, uint64_t entityID)
	{
#ifdef HZ_HEADLESS
		return 0;
#else
		if (!AudioCommandRegistry::DoesCommandExist<Audio::TriggerCommand>(eventID))
			return 0;

		return AudioPlayback::PostTrigger(eventID, entityID);
#endif
	}

	uint32_t Audio_PostEventFromAC(Audio::CommandID eventID, uint64_t entityID)
	{
#ifdef HZ_HEADLESS
		return 0;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);


		if (!AudioCommandRegistry::DoesCommandExist<Audio::TriggerCommand>(eventID))
		{
			ErrorWithTrace("Unable to find TriggerCommand with ID {0}", (uint32_t)eventID);
			return 0;
		}

		return AudioPlayback::PostTriggerFromAC(eventID, entityID);
#endif
	}

	uint32_t Audio_PostEventAtLocation(Audio::CommandID eventID, Transform* inLocation)
	{
#ifdef HZ_HEADLESS
		return 0;
#else
		if (!AudioCommandRegistry::DoesCommandExist<Audio::TriggerCommand>(eventID))
		{
			ErrorWithTrace("Unable to find TriggerCommand with ID {0}", (uint32_t)eventID);
			return 0;
		}

		if (inLocation == nullptr)
		{
			ErrorWithTrace("Cannot post audio event at a location of 'null'!");
			return 0;
		}

		return AudioPlayback::PostTriggerAtLocation(eventID, inLocation->Translation, inLocation->Rotation, inLocation->Scale);
#endif
	}

	Coral::Bool32 Audio_StopEventID(uint32_t playingEventID)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return AudioPlayback::StopEventID(playingEventID);
#endif
	}

	Coral::Bool32 Audio_PauseEventID(uint32_t playingEventID)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return AudioPlayback::PauseEventID(playingEventID);
#endif
	}

	Coral::Bool32 Audio_ResumeEventID(uint32_t playingEventID)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return AudioPlayback::ResumeEventID(playingEventID);
#endif
	}

	uint64_t Audio_CreateAudioEntity(Audio::CommandID eventID, Transform* inLocation, float volume, float pitch)
	{
#ifdef HZ_HEADLESS
		return 0;
#else
		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_VERIFY(scene, "No active scene");
		Entity entity = scene->CreateEntity("AudioEntity");

		if (!AudioCommandRegistry::DoesCommandExist<Audio::TriggerCommand>(eventID))
		{
			ErrorWithTrace("Unable to find TriggerCommand with ID {0}", (uint32_t)eventID);
			return 0;
		}

		auto& component = entity.AddComponent<AudioComponent>();
		component.StartCommandID = eventID;
		component.StartEvent = AudioCommandRegistry::GetCommand<Audio::TriggerCommand>(eventID).DebugName;
		component.VolumeMultiplier = volume;
		component.PitchMultiplier = pitch;

		return entity.GetUUID();
#endif
	}
}
