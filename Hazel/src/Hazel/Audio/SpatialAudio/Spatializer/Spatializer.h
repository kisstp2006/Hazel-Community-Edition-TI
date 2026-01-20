#pragma once

#include "miniaudio/include/miniaudio_incl.h"
#include "Hazel/Audio/Audio.h"
#include "Hazel/Audio/Sound.h"
#include "Hazel/Audio/Types.h"

#include <JPLSpatial/Containers/FlatMap.h>

#include <algorithm>

namespace Hazel
{
    struct SpatializationConfig;
}

namespace Hazel::Audio::DSP
{
	struct SpatialManager;

	class Spatializer
	{
	public:
		Spatializer();
		~Spatializer();
		
		bool Initialize();
		void Uninitialize();

		bool InitSource(uint32_t sourceID,
						JPL::NodeIO& insertionPoint,
						ma_engine_node* engineNode /* for doppler pitch */,
						const Ref<SpatializationConfig>& config);

		bool ReleaseSource(uint32_t sourceID);

		void UpdateSourcePosition(uint32_t sourceID,
								const Audio::Transform& transform,
								Vec3 velocity = Vec3(0, 0 , 0));

		void UpdateListener(const Audio::Transform& transform, Vec3 velocity = Vec3(0, 0, 0));
		const Audio::Transform& GetListenerPosition() const;

		// This must be called to update spatial audio, usually every frame
		void UpdateSpatialAudio();

		std::size_t GetMemoryUsage() const;

	private:
		struct Source;

	private:
		Scope<SpatialManager> m_JPLSpatial{ nullptr };
		JPL::FlatMap<uint32_t, Source> m_Sources;

		// TODO: obsolete, delete this
		Audio::Transform m_DefaultListenerTransform;
		Vec3 m_DefaultListenerVelocity = Vec3(0, 0, 0);

#ifndef HZ_DIST
		std::size_t m_MemoryUsage{ 0 };
		struct ScopedMemUsageUpdater;
#endif
	};


	//==============================================================================
	inline float ProcessDopplerPitch(
		const Vec3& relativePosition,
		const Vec3& sourceVelocity,
		const Vec3& listenVelocity,
		float speedOfSound,
		float dopplerFactor)
	{
		const float len = Length(relativePosition);
		float vls;
		float vss;

		if (len == 0)
			return 1.0;

		const float lenInv = 1.0f / len;

		vls = DotProduct(relativePosition, listenVelocity) * lenInv;
		vss = DotProduct(relativePosition, sourceVelocity) * lenInv;

		const float speedFactor = speedOfSound / dopplerFactor;
		vls = std::min(vls, speedFactor);
		vss = std::min(vss, speedFactor);

		return (speedOfSound - dopplerFactor * vls) / (speedOfSound - dopplerFactor * vss);
	}

} // namespace Hazel::Audio::DSP

