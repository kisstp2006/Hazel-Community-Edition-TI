#include "hzpch.h"
#include "SimpleEffects.h"

#if HZ_HAS_SPATIAL_AUDIO

#include "Hazel/Audio/Audio.h"
#include "Hazel/Audio/SampleBufferOperations.h"

#include "Hazel/Audio/SpatialAudio/Spatializer/Spatializer.h"
#include "Hazel/Audio/AudioEngine.h"
#include "Hazel/Audio/SourceManager.h"

#include <JPLSpatial/VBAP.h>
#include <JPLSpatial/Services/PanningService.h>

namespace Hazel::Audio::DSP
{
	void PanningGains::process_gains::Process(JPL::ProcessCallbackData& processBlock)
	{
		//! Currently PanningGains supprts only a single bus (may or may not change in the future)

		if (GainsDirty.CheckAndResetIfDirty())
		{
			GainsRead gains(Gains);
			ma_gainer_set_gains(&gainer, gains->data());
		}

		// Simple pass through
		const auto inputBuffer = processBlock.GetInputBuffer(0);
		const auto outputBuffer = processBlock.GetOutputBuffer(0);

		// TODO: for some reason this is clicking, while my simple gain ramp in Spatializer process callback isn't
		ma_gainer_process_pcm_frames(&gainer, outputBuffer.data.data, inputBuffer.data.data, processBlock.GetInputFrameCount());
	}

	PanningGains::PanningGains(uint32_t numChannels)
	{
		if (!Initialize(numChannels))
		{
			Uninitialize();
		}
	}

	bool PanningGains::Initialize(uint32_t numChannels)
	{
		const JPL::NodeLayout layout = JPL::NodeLayout().WithInputs(numChannels).WithOutputs(numChannels);

		static constexpr bool bInitializeStarted = false;

		if (m_Node.Init(layout, bInitializeStarted))
		{
			const ma_gainer_config config = ma_gainer_config_init(numChannels, JPL::GetMiniaudioEngine(nullptr)->gainSmoothTimeInFrames);
			const ma_result result = ma_gainer_init(&config, &JPL::gEngineAllocationCallbacks, &m_Node->gainer);

			if (result != MA_SUCCESS)
			{
				// reset here instead of Uninitialize(), because we don't need to uninit gainer
				m_Node.reset();
				return false;
			}

			{
				GainsWrite gains(m_Node->Gains);
				gains->resize(numChannels);
			}

			if (m_Node.OutputBus(0).AttachTo(JPL::GetMiniaudioEngine(nullptr).GetEndpointBus()))
			{
				return m_Node.StartNode();
			}
			else
			{
				return false;
			}
		}
		else
		{
			Uninitialize();
			return false;
		}
	}

	void PanningGains::Uninitialize()
	{
		if (m_Node)
		{
			ma_gainer_uninit(&m_Node->gainer, &JPL::gEngineAllocationCallbacks);
			m_Node.reset();
		}
	}

	void PanningGains::SetGains(std::span<float> newGains)
	{
		if (m_Node)
		{
			GainsWrite gains(m_Node->Gains);

			HZ_CORE_ASSERT(newGains.size() == gains->size());

			auto gain = newGains.begin();

			for (auto& channel : *gains.get())
			{
				channel = *gain++;
			}
			m_Node->GainsDirty.SetDirty();
		}
	}

	//==========================================================================
	VBAPPanner::VBAPPanner() = default;
	VBAPPanner::~VBAPPanner() = default;

	void VBAPPanner::process_vbap_gains::Process(JPL::ProcessCallbackData& processBlock)
	{
		processBlock.FillOutputWithSilence();

		const auto inputBuffer = processBlock.GetInputBuffer(0);
		const auto outputBuffer = processBlock.GetOutputBuffer(0);

		const uint32_t numImputChannels = inputBuffer.getNumChannels();
		const uint32_t numOutputChannels = outputBuffer.getNumChannels();

		if (GainsDirty.CheckAndResetIfDirty())
		{
			GainsRead gainsPtr(Gains);
			auto& gains = *gainsPtr;

			for (uint32_t i = 0; i < gains.size(); ++i)
			{
				std::memcpy(NewGains[i].data(), gains[i].data(), sizeof(float) * numImputChannels);
			}
		}

		auto* pFramesOutSpatialized = outputBuffer.data.data;
		const float* ppFramesIn = inputBuffer.data.data;
		const uint32_t frameCount = processBlock.GetOutputFrameCount();

		// Update master volume (e.g. driven by distance attenuation)
		const float masterVolume = MasterVolume.load();

		// Apply panning gains to the output
		// Push data from all input channels to all output channels applying channel gains
		for (uint32_t iChannelIn = 0; iChannelIn < numImputChannels; ++iChannelIn)
		{
			auto& channelGroupOldGains = OldGains[iChannelIn];
			const auto& channelGroupNewGains = NewGains[iChannelIn];

			for (uint32_t iChannelOut = 0; iChannelOut < numOutputChannels; ++iChannelOut)
			{
				const float startGain = channelGroupOldGains[iChannelOut];
				const float endGain = channelGroupNewGains[iChannelOut] * masterVolume;

				// TODO: this is uggly
				SampleBufferOperations::AddAndApplyGainRamp(
					pFramesOutSpatialized,
					ppFramesIn,
					iChannelOut,
					iChannelIn,
					numOutputChannels,
					numImputChannels,
					frameCount,
					startGain,
					endGain);

				channelGroupOldGains[iChannelOut] = endGain;
			}
		}
	}

	VBAPPanner::VBAPPanner(uint32_t numChannels)
	{
		if (!Initialize(numChannels))
		{
			Uninitialize();
		}
	}

	bool VBAPPanner::Initialize(uint32_t numChannels)
	{
		auto* spatializer = MiniAudioEngine::Get().GetSourceManager()->GetSpatializer();
		if (!spatializer)
			return false;
		
		const JPL::PanningService* panningService = spatializer->GetPanningService();
		if (!panningService)
			return false;

		const JPL::NodeLayout layout = JPL::NodeLayout().WithInputs(numChannels).WithOutputs(numChannels);

		static constexpr bool bInitializeStarted = false;

		if (m_Node.Init(layout, bInitializeStarted))
		{
			const auto channelMap = JPL::ChannelMap::FromNumChannels(numChannels);
			m_Node->TargetChannelMap = channelMap;
			
			// Initialize channel gains

			//? If we initialize everyting to 0, does it mean when we start playing, we'll always have initial fade in?

			m_Node->OldGains.resize(numChannels);
			m_Node->NewGains.resize(numChannels);
			for (auto& gains : m_Node->OldGains)
			{
				gains.resize(numChannels);
				std::ranges::fill(gains, 0.0f);
			}
			for (auto& gains : m_Node->NewGains)
			{
				gains.resize(numChannels);
				std::ranges::fill(gains, 0.0f);
			}
			{
				GainsWrite gains(m_Node->Gains);
				gains->resize(numChannels); // TODO: this should be number of output channels when we support different number of source vs destination channels here
				for (auto& channelGains : *gains)
				{
					channelGains.resize(numChannels);
					std::ranges::fill(channelGains, 0.0f);
				}
			}

			if (m_Node.OutputBus(0).AttachTo(JPL::GetMiniaudioEngine(nullptr).GetEndpointBus()))
			{
				return true;
			}
		}

		Uninitialize();
		return false;
	}

	void VBAPPanner::Uninitialize()
	{
		m_Node.reset();
		m_CurrentAzimuthValues.clear();
	}

	void VBAPPanner::SetAzimuth(std::span<float> newAzimuthPerChannel)
	{
		if (!m_Node) [[unlikely]]
		{
			HZ_CORE_ASSERT(false);
			return;
		}

		const bool bNeedUpdate = [&]
		{
			if (m_CurrentAzimuthValues.empty())
				return true;

			for (uint32_t channel = 0; channel < newAzimuthPerChannel.size(); ++channel)
			{
				if (std::abs(newAzimuthPerChannel[channel] - m_CurrentAzimuthValues[channel]) > 1e-6f)
					return true;
			}

			return false;
		}();

		if (!bNeedUpdate)
			return;

		auto* spatializer = MiniAudioEngine::Get().GetSourceManager()->GetSpatializer();
		if (!spatializer)
			return;

		const JPL::PanningService* panningService = spatializer->GetPanningService();
		if (!panningService)
			return;

		m_CurrentAzimuthValues = newAzimuthPerChannel;

		const uint32_t numOutputChannels = GetOutput().GetNumChannels();

		const JPL::StandartPanner* panner = panningService->GetPannerFor(m_Node->TargetChannelMap);
		if (!panner)
			return;

		{
			// NOTE: If we'd be using multiple virtual sources/angles per source channel,
			// then we'd need to normalize gains.
			
			GainsWrite gainsPtr(m_Node->Gains);
			auto& gains = *gainsPtr.get();

			if (HZ_CORE_ENSURE(newAzimuthPerChannel.size() == gains.size()))
			{
				for (uint32_t channel = 0; channel < newAzimuthPerChannel.size(); ++channel)
				{
					panner->GetSpeakerGains(newAzimuthPerChannel[channel], gains[channel]);
				}
			}

			// Set initial panning gains and start the node
			if (!bInitialPositionSet)
			{
				for (uint32_t i = 0; i < gains.size(); ++i)
				{
					std::copy_n(gains[i].data(), numOutputChannels, m_Node->OldGains[i].data());
					std::copy_n(gains[i].data(), numOutputChannels, m_Node->NewGains[i].data());
				}
				m_Node.StartNode();
				bInitialPositionSet = true;
			}
		}

		m_Node->GainsDirty.SetDirty();
	}

	void VBAPPanner::SetMasterVolume(float newVolume)
	{
		if (m_Node)
		{
			m_Node->MasterVolume = newVolume;
		}
	}

} // namespace Hazel::Audio::DSP

#endif
