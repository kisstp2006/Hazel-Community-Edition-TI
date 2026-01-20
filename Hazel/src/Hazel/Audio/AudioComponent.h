#pragma once

#ifndef HZ_HEADLESS

#include "Audio.h"
#include "AudioEvents/CommandID.h"

#include "Hazel/Reflection/TypeDescriptor.h"

namespace Hazel
{
	struct SoundSourcePositionUpdate
	{
		uint64_t EntityID;
		Audio::Transform Transform;
		Audio::Vec3 Velocity;
	};

	struct SoundSourceParametersUpdate
	{
		uint64_t EntityID;
		float VolumeMultiplier;
		float PitchMultiplier;
	};


	/*  =========================================================================
		Entity Component, contains data to initialize playback instances

		Playback of Sound Sources controlled via association with AudioComponent
		------------------------------------------------------------------------
	*/
	struct AudioComponent
	{
		//? not used?
		//UUID ParentHandle;

		std::string StartEvent;
		Audio::CommandID StartCommandID; // Internal

		/* If set to 'true', AudioEngine will initialize and play SoundObject for this AudioComponent
		   when the AudioComponent gets enabled (temp: when a scene containing instance of this AC starts).
		*/
		bool PlayOnAwake = false;
		bool StopIfEntityDestroyed = true;
		
		// Overrides muliplier of the SoundConfig.
		float VolumeMultiplier = 1.0f;
		float PitchMultiplier = 1.0f;

		// Used for "one-shots". If set to 'true', owning entity is destroyed when playback finished!
		bool AutoDestroy = false;

		// Trnsient. Caching transform to check if it has changed
		Audio::Transform CachedTransform;

		//AudioComponent() = default;
		//explicit AudioComponent(UUID parent) : ParentHandle(parent) {}
	};

	namespace Type
	{
		DESCRIBED(AudioComponent,
			&AudioComponent::StartEvent,
			&AudioComponent::StartCommandID,
			&AudioComponent::PlayOnAwake,
			&AudioComponent::StopIfEntityDestroyed,
			&AudioComponent::VolumeMultiplier,
			&AudioComponent::PitchMultiplier,
			&AudioComponent::AutoDestroy
		);
	} // namespace Type 

} // namespace Hazel

#endif // HZ_HEADLESS
