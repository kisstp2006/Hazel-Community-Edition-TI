#pragma once

#include "Hazel/Reflection/TypeDescriptor.h"

namespace Hazel::Audio
{
#if 0 // Testing
	struct ReverbCustomProp
	{
		int i = 5;
		float f = 0.4f;
	};

	struct ReverbDescribedProp
	{
		int DescribedInt = 42;
		float DescribedFloat = 1.8f;
	};
#endif

	struct ReverbParameters
	{
		float PreDelay	= 25.0f;
		float RoomSize	= 0.60f;
		float Damp		= 0.98f;
		float Width		= 1.00f;
		float Wet		= 1.00f;
		float Dry		= 0.00f;

#if 0 // Testing
		ReverbCustomProp CustomProp;
		ReverbDescribedProp DescribedProps;
#endif
	};
} // namespace Hazel::Audio

namespace Hazel::Type
{
	DESCRIBED(Audio::ReverbParameters,
				&Audio::ReverbParameters::PreDelay,
				&Audio::ReverbParameters::RoomSize,
				&Audio::ReverbParameters::Damp,
				&Audio::ReverbParameters::Width,
				&Audio::ReverbParameters::Wet,
				&Audio::ReverbParameters::Dry
			);
} // namespace Hazel::Type
