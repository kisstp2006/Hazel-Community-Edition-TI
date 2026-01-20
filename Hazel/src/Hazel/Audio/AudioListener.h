#pragma once

namespace Hazel
{
	//==============================================================================
	/* 
	    Object representing current state of the Audio Listener
	*/
	struct AudioListener
	{
		void SetNewTransform(const Audio::Transform& newTransform)
		{
			m_Transform = newTransform;
			Changed.SetDirty();
		}

		void SetNewVelocity(const Audio::Vec3& newVelocity)
		{
			m_LastVelocity = newVelocity;
			Changed.SetDirty();
		}

		void SetNewConeAngles(float innerAngle, float outerAngle, float outerGain)
		{
			m_InnerAngle = innerAngle;
			m_OuterAngle = outerAngle;
			m_OuterGain = outerGain;
			Changed.SetDirty();
		}

		[[nodiscard]] std::pair<float, float> GetConeInnerOuterAngles() const
		{
			return { m_InnerAngle, m_OuterAngle };
		}

		[[nodiscard]] float GetConeOuterGain() const
		{
			return m_OuterGain;
		}

		Audio::Vec3 GetVelocity() const
		{
			return m_LastVelocity;
		}

		const Audio::Transform& GetTransform() const
		{
			return m_Transform;
		}

	public:
		Flag Changed;

	private:
		Audio::Vec3 m_LastVelocity = Audio::Vec3(0, 0, 0);
		Audio::Transform m_Transform;
		float m_InnerAngle{ 6.283185f }, m_OuterAngle{ 6.283185f }, m_OuterGain{ 0.0f };
	};
	
} // namespace Hazel
