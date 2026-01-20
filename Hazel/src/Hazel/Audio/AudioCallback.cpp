#include <hzpch.h>
#include "AudioCallback.h"

namespace Hazel::Audio
{
#if 0
	static void processing_node_process_pcm_frames(ma_node* pNode, const float** ppFramesIn, ma_uint32* pFrameCountIn, float** ppFramesOut, ma_uint32* pFrameCountOut)
	{
		AudioCallback::processing_node* node = (AudioCallback::processing_node*)pNode;

		AudioCallback* callback = node->callback;
		if (!callback->IsSuspended())
		{
			ma_silence_pcm_frames(ppFramesOut[0], *pFrameCountOut, ma_format_f32, 2);
			// TODO: the issue with soul player and miniaudio doppler effect is that miniaudio requests number of samples less than default block size to pitch down,
			//?		but on my end I don't handle it in any way.
			callback->ProcessBlockBase(ppFramesIn, pFrameCountIn, ppFramesOut, pFrameCountOut);
		}
		else
		{
			ma_silence_pcm_frames(ppFramesOut[0], *pFrameCountOut, ma_format_f32, 2);
		}
	}

	ma_node_vtable processing_node_vtable =
	{
		processing_node_process_pcm_frames,
		nullptr,
		1, // 1 input bus.
		1, // 1 output bus.
		MA_NODE_FLAG_CONTINUOUS_PROCESSING | MA_NODE_FLAG_ALLOW_NULL_INPUT// Default flags.
	};
#endif

	void AudioCallback::processing_node::Process(JPL::ProcessCallbackData& processBlock)
	{
		processBlock.FillOutputWithSilence();
	
		if (!callback->IsSuspended())
			callback->ProcessBlockBase(processBlock);
	}

	bool AudioCallback::Initialize(const JPL::BusConfig& busConfig)
	{
		m_BusConfig = busConfig;

		JPL::Engine& engine = JPL::GetMiniaudioEngine(nullptr);

		const uint32_t sampleRate = engine->pDevice->sampleRate;
		const uint32_t blockSize = engine->pDevice->playback.internalPeriodSizeInFrames;

		HZ_CORE_ASSERT(!busConfig.Inputs.empty() && !busConfig.Outputs.empty()); //? might want to allow 0 input buses
		for (const auto& b : busConfig.Inputs) { HZ_CORE_ASSERT(b > 0); }
		for (const auto& b : busConfig.Outputs) { HZ_CORE_ASSERT(b > 0); }

		if (m_Node)
		{
			m_Node.reset();
		}

		bool result = m_Node.Init(JPL::NodeLayout().WithBusConfig(busConfig), false);

		HZ_CORE_ASSERT(result);

		m_Node->callback = this;
		result = m_Node.OutputBus(0).AttachTo(engine.GetEndpointBus());
		HZ_CORE_ASSERT(result);

		return InitBase(sampleRate, blockSize, busConfig);
	}

	void AudioCallback::Uninitialize()
	{
		if (m_Node)
		{
			m_Node.reset();
		}

		ReleaseResources();
	}

	bool AudioCallback::StartNode()
	{
		if (m_Node)
			ma_node_set_state(m_Node, ma_node_state_started);

		return m_Node;
	}
} // namespace Hazel::Audio
