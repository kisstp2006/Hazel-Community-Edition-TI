#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Audio/AudioPlayback.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	//============================================================================================
	/// Audio Parameters Interface
	void Audio_SetParameterFloat(Audio::CommandID parameterID, uint64_t objectID, float value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetParameterFloat(parameterID, objectID, value));
	}

	void Audio_SetParameterInt(Audio::CommandID parameterID, uint64_t objectID, int value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetParameterInt(parameterID, objectID, value));
	}

	void Audio_SetParameterBool(Audio::CommandID parameterID, uint64_t objectID, Coral::Bool32 value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetParameterBool(parameterID, objectID, value));

	}

	void Audio_SetParameterFloatForAC(Audio::CommandID parameterID, uint64_t entityID, float value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetParameterFloatForAC(parameterID, entityID, value));
	}

	void Audio_SetParameterIntForAC(Audio::CommandID parameterID, uint64_t entityID, int value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetParameterIntForAC(parameterID, entityID, value));
	}

	void Audio_SetParameterBoolForAC(Audio::CommandID parameterID, uint64_t entityID, Coral::Bool32 value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetParameterBoolForAC(parameterID, entityID, value));
	}

	void Audio_SetParameterFloatForEvent(Audio::CommandID parameterID, uint32_t eventID, float value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetParameterFloat(parameterID, eventID, value));
	}

	void Audio_SetParameterIntForEvent(Audio::CommandID parameterID, uint32_t eventID, int value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetParameterInt(parameterID, eventID, value));
	}

	void Audio_SetParameterBoolForEvent(Audio::CommandID parameterID, uint32_t eventID, Coral::Bool32 value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetParameterBool(parameterID, eventID, value));
	}

	//============================================================================================
	void Audio_PreloadEventSources(Audio::CommandID eventID)
	{
		HZ_NOT_HEADLESS(AudioPlayback::PreloadEventSources(eventID));
	}

	void Audio_UnloadEventSources(Audio::CommandID eventID)
	{
		HZ_NOT_HEADLESS(AudioPlayback::UnloadEventSources(eventID));
	}

	void Audio_SetLowPassFilterValue(uint64_t objectID, float value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetLowPassFilterValueObj(objectID, value));
	}

	void Audio_SetHighPassFilterValue(uint64_t objectID, float value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetHighPassFilterValueObj(objectID, value));
	}

	void Audio_SetLowPassFilterValue_Event(Audio::CommandID eventID, float value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetLowPassFilterValue(eventID, value));
	}

	void Audio_SetHighPassFilterValue_Event(Audio::CommandID eventID, float value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetHighPassFilterValue(eventID, value));
	}

	void Audio_SetLowPassFilterValue_AC(uint64_t entityID, float value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetLowPassFilterValueAC(entityID, value));
	}

	void Audio_SetHighPassFilterValue_AC(uint64_t entityID, float value)
	{
		HZ_NOT_HEADLESS(AudioPlayback::SetHighPassFilterValueAC(entityID, value));
	}
}
