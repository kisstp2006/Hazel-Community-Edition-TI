#include "hzpch.h"
#include "MultiSend.h"

#include "Audio.h"
#include "SampleBufferOperations.h"

namespace Hazel::Audio
{
	void MultiSend::input_passthrough::Process(JPL::ProcessCallbackData& processBlock)
	{
		processBlock.CopyInputsToOutputs();
	}

	void MultiSend::process_multi_send::Process(JPL::ProcessCallbackData& processBlock)
	{
		processBlock.FillOutputWithSilence();
		
		if (processBlock.IsNullInput())
		{
			return;
		}

		const auto inputBuffer = processBlock.GetInputBuffer(0);

		// This must be the same as the number of sends
		const uint32_t outputCount = processBlock.OutputBusCount;

		//if (SendsDirty.CheckAndResetIfDirty())
		{
			for (uint32_t i = 0; i < outputCount; ++i)
			{
				// Copy frames and interpolate volume change

				const auto outputBuffer = processBlock.GetOutputBuffer(i);

				SendValue& sendValue = Sends[i];

				SampleBufferOperations::AddAndApplyGainRamp(outputBuffer.data.data,
															inputBuffer.data.data,
															outputBuffer.getNumChannels(),
															outputBuffer.getNumFrames(),
															sendValue.oldGain,
															sendValue.newGain);

				sendValue.oldGain = sendValue.newGain;

			}
		}
#if 0 // not necessary
		else
		{
			const uint32_t numFrames = inputBuffer.getNumFrames() * inputBuffer.getNumChannels();
			for (uint32_t i = 0; i < outputCount; ++i)
			{
				const auto outputBuffer = processBlock.GetOutputBuffer(i);
				const SendValue& sendValue = Sends[i];
				ma_copy_and_apply_volume_factor_f32(outputBuffer.data.data,
													inputBuffer.data.data,
													numFrames,
													sendValue.newGain);
			}
		}
#endif
	}

	bool MultiSend::Initialize(uint32_t numChannels)
	{
		Uninitialize();

		const JPL::NodeLayout layout = JPL::NodeLayout().WithInputs(numChannels).WithOutputs(numChannels);
		if (!m_BusIn.Init(layout))
			return false;

		m_CurrentNode = &m_SwapNodes[m_CurrentNodeIdx];

		if (m_CurrentNode->Init(layout, false))
		{
			return m_BusIn.OutputBus(0).AttachTo(m_CurrentNode->InputBus(0));
		}
		else
		{
			Uninitialize();
			return false;
		}
	}

	bool MultiSend::Initialize(uint32_t numChannels, const std::vector<AuxSendValue>& auxSends, const std::function<JPL::InputBus(UUID)>& getAuxBusInputCb)
	{
		if (Initialize(numChannels))
		{
			return SetSends({ auxSends.begin(), auxSends.end() }, getAuxBusInputCb);
		}
		else
		{
			return false;
		}
	}

	void MultiSend::Uninitialize()
	{
		m_SwapNodes[0].reset();
		m_SwapNodes[1].reset();
		m_CurrentNode = nullptr;

		m_BusIn.reset();
	}

	bool MultiSend::SetSends(const std::span<const AuxSendValue>& auxSends, const std::function<JPL::InputBus(UUID)>& getAuxBusInputCb)
	{
		if (!m_CurrentNode) [[unlikely]]
			return false;

		// Construct node layout
		const uint32_t numChannels = m_CurrentNode->GetNumInputChannels(0);
		JPL::NodeLayout layout = JPL::NodeLayout().WithInputs(numChannels);
		for (const AuxSendValue& send : auxSends)
		{
			layout.BusConfig.Outputs.push_back(numChannels);
		}

		auto* currentNode = m_CurrentNode;
		auto* newNode = &m_SwapNodes[(m_CurrentNodeIdx ^ 1)];
		newNode->reset();
		if (!newNode->Init(layout, false))
		{
			return false;
		}

		const auto& currentSends = (*currentNode)->Sends;
		auto& newSends = (*newNode)->Sends;

		// Erase old sends, not requested this time
		for (const AuxSendValue& auxSendValue : auxSends)
		{
			auto found = std::ranges::find_if(currentSends, [&](const SendValue& sendValue) { return sendValue.AuxBusID == auxSendValue.AuxBusID; });

			if (found != std::ranges::end(currentSends))
			{
				// Update values of the existing sends
				newSends.push_back(SendValue{
										.AuxBusID = auxSendValue.AuxBusID,
										.oldGain = found->newGain,
										.newGain = auxSendValue.SendValue
									});
			}
			else
			{
				// Add new sends
				newSends.push_back(SendValue{
										.AuxBusID = auxSendValue.AuxBusID,
										.oldGain = auxSendValue.SendValue,
										.newGain = auxSendValue.SendValue
									});
			}
		}

		bool allSendsAttached = true;

		// 1st attach new node to the outputs
		for (uint32_t i = 0; i < auxSends.size(); ++i)
		{
			const AuxSendValue& send = auxSends[i];
			allSendsAttached &= newNode->OutputBus(i).AttachTo(getAuxBusInputCb(send.AuxBusID));
		}

		if (!allSendsAttached)
		{
			return false;
		}

		//? not necessary
		//(*newNode)->SendsDirty.SetDirty();

		// Processing should start when we attach the input
		if (newNode->StartNode())
		{
			// 2nd reattach input of the original node to the input of the new node
			//! This is our atomic bulk update of the sends
			if (m_BusIn.OutputBus(0).AttachTo(newNode->InputBus(0)))
			{
				currentNode->reset();
				m_CurrentNode = newNode;
				m_CurrentNodeIdx ^= 1;
				return true;
			}

		}
	
		return false;
	}


} // namespace Hazel::Audio
