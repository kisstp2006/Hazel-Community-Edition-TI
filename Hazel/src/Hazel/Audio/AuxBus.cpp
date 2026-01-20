#include "hzpch.h"
#include "AuxBus.h"

namespace Hazel::Audio
{
	AuxFade::AuxFade(const AuxSendData& data)
	{
		AuxBusID = data.SendValue.AuxBusID;
		IsFadingOut = false;
		m_CurrentValue = 0.0f;
		m_FadeValue = data.FadeValue;
	}

	bool AuxFade::Update(Timestep ts)
	{
		if (IsFadingOut || m_CurrentValue != m_FadeValue.TargetValue)
		{
			const float delta = m_FadeValue.FadeRate * m_FadeValue.TargetValue * ts;
			if (IsFadingOut)
			{
				if ((m_CurrentValue -= delta) <= 0.0f)
					return false;
			}
			else
			{
				m_CurrentValue = std::min(m_FadeValue.TargetValue, m_CurrentValue + delta);
			}
		}

		return true;
	}

	void AuxFade::UpdateValues(const AuxFadeValue& value)
	{
		m_FadeValue = value;
	}
	
} // namespace Hazel::Audio
