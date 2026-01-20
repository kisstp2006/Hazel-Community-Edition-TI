#pragma once

namespace Hazel::InternalCalls {
	enum class LogLevel : int32_t
	{
		Trace = BIT(0),
		Debug = BIT(1),
		Info = BIT(2),
		Warn = BIT(3),
		Error = BIT(4),
		Critical = BIT(5)
	};
}
