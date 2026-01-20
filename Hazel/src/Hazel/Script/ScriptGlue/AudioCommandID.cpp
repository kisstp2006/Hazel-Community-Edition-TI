#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Audio/AudioEvents/CommandID.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	uint32_t AudioCommandID_Constructor(Coral::String inCommandName)
	{
		std::string commandName = inCommandName;
		return Audio::CommandID(commandName.c_str());
	}
}
