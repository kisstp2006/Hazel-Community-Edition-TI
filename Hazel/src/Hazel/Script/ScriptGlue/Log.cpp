#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Script/ScriptGlue/Types/Log.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	void Log_LogMessage(LogLevel level, Coral::String inFormattedMessage)
	{
		std::string message = inFormattedMessage;
		switch (level)
		{
			case LogLevel::Trace:
				HZ_CONSOLE_LOG_TRACE(message);
				break;
			case LogLevel::Debug:
				HZ_CONSOLE_LOG_INFO(message);
				break;
			case LogLevel::Info:
				HZ_CONSOLE_LOG_INFO(message);
				break;
			case LogLevel::Warn:
				HZ_CONSOLE_LOG_WARN(message);
				break;
			case LogLevel::Error:
				HZ_CONSOLE_LOG_ERROR(message);
				break;
			case LogLevel::Critical:
				HZ_CONSOLE_LOG_FATAL(message);
				break;
		}
		Coral::String::Free(inFormattedMessage);
	}
}
