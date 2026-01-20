#pragma once

#if HZ_HAS_SPATIAL_AUDIO
#include "miniaudio/include/miniaudio_incl.h"

#include "farbot/RealtimeObject.hpp"

#include <JPLSpatial/ChannelMap.h>


namespace Hazel::Audio::DSP
{
	/*namespace Internal {
		struct process_effect
		{
			ma_node_base base;
			void Process(JPL::ProcessCallbackData& processBlock);

			static constexpr int FLAGS = MA_NODE_FLAG_CONTINUOUS_PROCESSING;
		};
	}*/


	//==========================================================================
	/// Effect is a wrapper around a function processing input audio frames
	struct PanningGains
	{
		PanningGains() = default;
		explicit PanningGains(uint32_t numChannels);
		bool Initialize(uint32_t numChannels);
		void Uninitialize();

		JPL::InputBus GetInput() { return m_Node.InputBus(0); }
		JPL::OutputBus GetOutput() { return m_Node.OutputBus(0); }
		JPL::NodeIO GetIO() { return { GetInput(), GetOutput() }; }

		// TODO: this doesn't work for spatialization because we need to set amout of signal
		//		from each source channel to each output channel, not just volume of the output channels (i.e. stearing gains)
		void SetGains(std::span<float> newGains);

	private:
		using RealtimeGains = farbot::RealtimeObject<choc::SmallVector<float, 2>, farbot::RealtimeObjectOptions::nonRealtimeMutatable>;
		using GainsWrite = RealtimeGains::ScopedAccess<farbot::ThreadType::nonRealtime>;
		using GainsRead = RealtimeGains::ScopedAccess<farbot::ThreadType::realtime>;

		struct process_gains
		{
			ma_node_base base;
			ma_gainer gainer;

			RealtimeGains Gains;
			AtomicFlag GainsDirty;

			void Process(JPL::ProcessCallbackData& processBlock);

			static constexpr int FLAGS = MA_NODE_FLAG_CONTINUOUS_PROCESSING;
		};

		JPL::TBaseNode<process_gains> m_Node;
	};

	//==========================================================================
	/* TODO
			- If the source audio has more channels than the Output Bus, the content is first downmixed.
			- If the source audio has fewer channels than the Output Bus, the content is not upmixed.
				- channels not existing in the source audio will be silent in the Output Bus unless the Speaker Panner is used to redistribute audio towards those channels
	*/
	struct SteeringPanner
	{

	};
	
	//==========================================================================
	struct VBAPPanner
	{
		VBAPPanner();
		~VBAPPanner();

		// TODO: number of output channels should be determined by the destination and VBAP is adjusted accordingly
		explicit VBAPPanner(uint32_t numChannels);
		bool Initialize(uint32_t numChannels);
		void Uninitialize();

		JPL::InputBus GetInput() { return m_Node.InputBus(0); }
		JPL::OutputBus GetOutput() { return m_Node.OutputBus(0); }
		JPL::NodeIO GetIO() { return { GetInput(), GetOutput() }; }

		void SetAzimuth(std::span<float> newAzimuthPerChannel);
		void SetMasterVolume(float newVolume);

	private:
		using RealtimeGains = farbot::RealtimeObject<JPH::Array<choc::SmallVector<float, 2>>, farbot::RealtimeObjectOptions::nonRealtimeMutatable>;
		using GainsWrite = RealtimeGains::ScopedAccess<farbot::ThreadType::nonRealtime>;
		using GainsRead = RealtimeGains::ScopedAccess<farbot::ThreadType::realtime>;

		struct process_vbap_gains
		{
			ma_node_base base;
			JPH::Array<ma_gainer> gainers;

			// Gains per source channel
			RealtimeGains Gains;
			AtomicFlag GainsDirty;
			std::atomic<float> MasterVolume{ 1.0f };

			// TODO: we may not need channel map here
			JPL::ChannelMap TargetChannelMap;
			// TODO: can we flatten these multi-dimentional arrays?
			choc::SmallVector<choc::SmallVector<float, 2>, 2> OldGains;
			choc::SmallVector<choc::SmallVector<float, 2>, 2> NewGains;

			void Process(JPL::ProcessCallbackData& processBlock);

			static constexpr int FLAGS = MA_NODE_FLAG_CONTINUOUS_PROCESSING;
		};
		JPL::TBaseNode<process_vbap_gains> m_Node;

		// Caching azimuths to prevent expansive processing when values don't change
		choc::SmallVector<float, 2> m_CurrentAzimuthValues;
		bool bInitialPositionSet = false;
	};

} // namespace Hazel::Audio::DSP
#endif
