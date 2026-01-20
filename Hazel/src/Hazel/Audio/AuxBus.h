#pragma once

#include "Hazel/Core/TimeStep.h"
#include "Hazel/Core/UUID.h"

namespace Hazel::Audio
{
	struct AuxSendValue
	{
		//BusID AuxBusID; // TODO: this is going to be used when users can reate busses
		UUID AuxBusID;
		float SendValue;

		inline bool operator==(const AuxSendValue& sendValue) const = default;
	};

	struct AuxFadeValue
	{
		float TargetValue;
		float FadeRate;
		float Priority;
	};

	struct AuxSendData
	{
		AuxSendValue SendValue;
		AuxFadeValue FadeValue; // TODO: a bit redunt to have TargetValue from AuxFadeValue and SendValue from AuxSendValue
	};

	struct AuxFade
	{
	public:
		explicit AuxFade(const AuxSendData& data);
		bool Update(Timestep ts);
		void UpdateValues(const AuxFadeValue& value);

		inline bool operator==(const AuxSendValue& sendValue) const
		{
			return AuxBusID == sendValue.AuxBusID && m_CurrentValue == sendValue.SendValue;
		}

		AuxSendValue GetSendValue() const { return AuxSendValue{ .AuxBusID = AuxBusID, .SendValue = m_CurrentValue }; }

	public:
		//BusID AuxBusID; // TODO: this is going to be used when users can reate busses
		UUID AuxBusID;
		bool IsFadingOut = false;

	private:
		float m_CurrentValue = 0.0f;
		AuxFadeValue m_FadeValue;
	};
} // namespace Hazel::Audio
