#pragma once

#include "Hazel/Editor/Properties/GenericProperty.h"

namespace Hazel::Properties
{
	inline void ConvertDegreesToRadians(float* value, float degrees)
	{
		*value = glm::radians(degrees);
	};

	inline float ConvertRadiansToDegrees(float* radians)
	{
		return glm::degrees(*radians);
	};

	template<std::floating_point T>
	struct PropDisplayDegrees : traits::Tooltip, traits::DisplayName
	{
		T* Value;
		T Min = 0.0f;
		T Max = 360.0f;
		T Delta = 1.0f;

		std::function<T(T*)> Get = ConvertRadiansToDegrees;
		std::function<void(T*, T)> Set = ConvertDegreesToRadians;
	};

	// TODO: dB display version and dB underlying value version
	template<std::floating_point T>
	struct PropGain : traits::Tooltip, traits::DisplayName
	{
		T* Value;
		const T Min = 0.0f;
		T Max = 1.0f;
		T Delta = 0.01f;
	};
} //namespace Hazel::Properties
