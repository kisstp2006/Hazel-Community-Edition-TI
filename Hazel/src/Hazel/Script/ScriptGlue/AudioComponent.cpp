#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Audio/AudioComponent.h"
#include "Hazel/Audio/AudioPlayback.h"
#include "Hazel/Audio/AudioEvents/AudioCommandRegistry.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 AudioComponent_IsPlaying(uint64_t entityID)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		return AudioPlayback::IsPlaying(entityID);
#endif
	}

	Coral::Bool32 AudioComponent_Play(uint64_t entityID, float startTime)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		return AudioPlayback::Play(entityID, startTime);
#endif
	}

	Coral::Bool32 AudioComponent_Stop(uint64_t entityID)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		return AudioPlayback::StopActiveSound(entityID);
#endif
	}

	Coral::Bool32 AudioComponent_Pause(uint64_t entityID)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		return AudioPlayback::PauseActiveSound(entityID);
#endif
	}

	Coral::Bool32 AudioComponent_Resume(uint64_t entityID)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		return AudioPlayback::Resume(entityID);
#endif
	}

	float AudioComponent_GetVolumeMult(uint64_t entityID)
	{
#ifdef HZ_HEADLESS
		return 1.0f;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		return entity.GetComponent<AudioComponent>().VolumeMultiplier;
#endif
	}

	void AudioComponent_SetVolumeMult(uint64_t entityID, float volumeMultiplier)
	{
#ifdef HZ_HEADLESS
		return;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		entity.GetComponent<AudioComponent>().VolumeMultiplier = volumeMultiplier;
#endif
	}

	float AudioComponent_GetPitchMult(uint64_t entityID)
	{
#ifdef HZ_HEADLESS
		return 1.0f;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		return entity.GetComponent<AudioComponent>().PitchMultiplier;
#endif
	}

	void AudioComponent_SetPitchMult(uint64_t entityID, float pitchMultiplier)
	{
#ifdef HZ_HEADLESS
		return;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		entity.GetComponent<AudioComponent>().PitchMultiplier = pitchMultiplier;
#endif
	}

	void AudioComponent_SetEvent(uint64_t entityID, Audio::CommandID eventID)
	{
#ifdef HZ_HEADLESS
		return;
#else
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<AudioComponent>());

		if (!AudioCommandRegistry::DoesCommandExist<Audio::TriggerCommand>(eventID))
		{
			ErrorWithTrace("TriggerCommand with ID {0} does not exist!", (uint32_t)eventID);
			return;
		}

		auto& component = entity.GetComponent<AudioComponent>();
		component.StartCommandID = eventID;
		component.StartEvent = AudioCommandRegistry::GetCommand<Audio::TriggerCommand>(eventID).DebugName;
#endif
	}
}
