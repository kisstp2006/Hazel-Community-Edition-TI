#include <hzpch.h>
#include "Effect.h"

namespace Hazel::Audio::DSP
{
	void EffectBus::process_bus::Process(JPL::ProcessCallbackData& processBlock)
	{
		// Simple pass through
		const auto inputBuffer = processBlock.GetInputBuffer(0);
		const auto outputBuffer = processBlock.GetOutputBuffer(0);
		ma_copy_pcm_frames(outputBuffer.data.data, inputBuffer.data.data, inputBuffer.getNumFrames(), ma_format_f32, inputBuffer.getNumChannels());
	}

	//==========================================================================
	Effect::Effect(uint32_t numChannels, ProcessCbFunc processCallback)
	{
		const bool success = m_Node.Init(JPL::NodeLayout()
											.WithInputs(numChannels)
											.WithOutputs(numChannels),
											true);

		if (HZ_CORE_ENSURE(success, "Failed to initialize Effect."))
		{
			m_Node->ProcessCb = processCallback;
			const bool nodeStarted = m_Node.StartNode();
			HZ_CORE_ASSERT(nodeStarted);
		}
	}

	Effect::~Effect()
	{
	}

	//==========================================================================
	EffectBus::EffectBus(uint32_t numChannels)
		: m_NumChannels(numChannels)
	{
		Initialize(numChannels);
	}

	EffectBus::~EffectBus()
	{
		Uninitialize();
	}

	bool EffectBus::Initialize(uint32_t numChannels)
	{
		Uninitialize();

		const bool success =	m_BusIn.Init(JPL::NodeLayout()
											.WithInputs(numChannels)
											.WithOutputs(numChannels), false)
							&&
								m_BusOut.Init(JPL::NodeLayout()					// TODO: might want channel convertsion withint this BusOut node
											.WithInputs(numChannels)
											.WithOutputs(numChannels), false);

		if (!HZ_CORE_ENSURE(success, "Failed to initialize Effect Bus."))
			return false;

		// Initially we attach to the endpoint


		if (m_BusIn.OutputBus(0).AttachTo(m_BusOut.InputBus(0))
			&& m_BusOut.OutputBus(0).AttachTo(JPL::GetMiniaudioEngine(nullptr).GetEndpointBus()))
		{

			const bool nodeStarted = m_BusIn.StartNode() && m_BusOut.StartNode();
			HZ_CORE_ASSERT(nodeStarted);
			//m_OutputBus.SetVolume(1.0f);
			return nodeStarted;
		}
		else
		{
			HZ_CORE_ASSERT(false, "Failed to initialie Effect Bus.");
			return false;
		}
	}

	void EffectBus::Uninitialize()
	{
		for (auto* effect : m_EffectChain)
			delete effect;

		m_EffectChain.clear();

		for (auto* send : m_Sends)
			delete send;

		m_Sends.clear();

		m_BusIn.reset();
		m_BusOut.reset();
	}

	bool EffectBus::Insert(Effect* processor, uint32_t index, bool replace)
	{
		if (!HZ_CORE_ENSURE(processor, "Trying to insert invalid Effect into Effect Bus."))
			return false;

		if (!HZ_CORE_ENSURE(IsInitialized(), "Trying to insert Effect into uninitialized Effect Bus."))
			return false;

		if (!HZ_CORE_ENSURE(processor->GetOutput().GetNumChannels() == m_BusIn.OutputBus(0).GetNumChannels(),
							"Effect inserted into Effect Bus must have the same channel configuration."))
		{
			return false;
		}

		JPL::OutputBus head;							// Input into the Effect
		JPL::NodeIO effect;							// The Effect
		JPL::InputBus tail = m_BusOut.InputBus(0);	// Effect destination to outpout to

		// TODO: for now we attach effects after the BusIn so that the bus determines channel layout
		//		in the future we probably wan to control output of the whole chain
		
		if (index == LastIndex || index >= m_EffectChain.size())
		{
			// Inserting at the end of the chain

			if (!m_EffectChain.empty())
			{
				head = m_EffectChain.back()->GetOutput();
			}
			else
			{
				head = m_BusIn.OutputBus(0);
			}

			m_EffectChain.push_back(processor);

			effect = m_EffectChain.back()->GetIO();

			if (!m_Sends.empty())
				tail = m_Sends.front()->GetSendInput();
		}
		else
		{
			// Inserting somewhere in the middle

			if (index > 0)
			{
				head = m_EffectChain[index - 1]->GetOutput();
			}
			else /*if (index == 0)*/
			{
				head = m_BusIn.OutputBus(0);
			}

			if (replace)
			{
				delete m_EffectChain[index];
				m_EffectChain[index] = processor;
			}
			else
			{
				auto headIt = m_EffectChain.begin() + index;
				m_EffectChain.insert(headIt, processor);
			}

			effect = m_EffectChain[index]->GetIO();
			tail = m_EffectChain[index + 1]->GetInput();
		}

		if (!HZ_CORE_ENSURE(head && effect, "Failed to insert Effect into Effect Bus."))
			return false;

		bool result = true;

		result = head.AttachTo(effect);
		if (!HZ_CORE_ENSURE(result, "Failed to insert Effect into Effect Bus."))
			return false;

		result = effect.AttachTo(tail);
		HZ_CORE_ASSERT(result, "Failed to insert Effect into Effect Bus.");

		return result;
	}

	bool EffectBus::Insert(ProcessCbFunc&& processor, uint32_t index, bool replace)
	{
		return Insert(new Effect(m_BusIn.OutputBus(0).GetNumChannels(), std::forward<ProcessCbFunc>(processor)), index, replace);
	}

	Effect* EffectBus::GetEffect(uint32_t index)
	{
		if (index < m_EffectChain.size()) [[likely]]
			return m_EffectChain[index];
		
		return nullptr;
	}

	EffectSend* EffectBus::AddSend(uint32_t numChannels, float initialSendLevel /*= 1.0f*/)
	{
		// TODO: handle channel conversion
		if (!HZ_CORE_ENSURE(numChannels == m_BusIn.OutputBus(0).GetNumChannels(),
			"Effect Bus channel configuration doesn't match Send destination."))
		{
			return nullptr;
		}

		EffectSend* newSend = new EffectSend();
		if (newSend->Initialize(numChannels))
		{
			// Attach an input to the new send
			if (m_Sends.empty())
			{
				// Attach effect chain to the input of the new send
				if (m_EffectChain.empty())
					m_BusIn.OutputBus(0).AttachTo(newSend->GetSendInput());
				else
					m_EffectChain.back()->GetOutput().AttachTo(newSend->GetSendInput());
			}
			else
			{
				// We insert the new send at the back of the sends list
				m_Sends.back()->GetPassThrough().AttachTo(newSend->GetSendInput());
			}

			// Attach passthrough of the new send to the output of this effect bus
			newSend->GetPassThrough().AttachTo(m_BusOut.InputBus(0));
			newSend->SetSendLevel(initialSendLevel);

			m_Sends.push_back(newSend);

			return newSend;
		}
		else
		{
			HZ_CORE_ASSERT(false, "Failed to initialize Send of an Effect Bus.");
			return nullptr;
		}
	}

	EffectSend* EffectBus::AddSend(const JPL::InputBus& destination, float initialSendLevel /*= 1.0f*/)
	{
		if (EffectSend* newSend = AddSend(destination.GetNumChannels(), initialSendLevel))
		{
			newSend->GetSendOutput().AttachTo(destination);
			return newSend;
		}
		else
		{
			return nullptr;
		}
	}

	EffectSend* EffectBus::SetSend(const JPL::InputBus& destination, float sendLevel, UUID ID)
	{
		auto existingSend = std::ranges::find_if(m_Sends, [ID](const EffectSend* send) { return send->ID == ID; });
		
		if (existingSend != m_Sends.end())
		{
			(*existingSend)->SetSendLevel(sendLevel);
			return *existingSend;
		}
		else
		{
			EffectSend* newSend = AddSend(destination, sendLevel);
			newSend->ID = ID;
			return newSend;
		}
	}

	//==========================================================================
	EffectSend::~EffectSend() = default;

	bool EffectSend::Initialize(uint32_t numChannels)
	{
		Uninitialize();

		const bool initialized = m_Splitter.Init(numChannels);
		HZ_CORE_ASSERT(initialized, "Failed to initialize Effect Send.");
		
		return initialized;
	}

	bool EffectSend::Initialize(const JPL::InputBus& destination)
	{
		if (Initialize(destination.GetNumChannels()))
		{
			return GetSendOutput().AttachTo(destination);
		}
		else
		{
			return false;
		}
	}

	void EffectSend::Uninitialize()
	{
		if (IsInitialized())
			m_Splitter.reset();
	}

	void EffectSend::SetSendLevel(float newSendLevel)
	{
		GetSendOutput().SetVolume(newSendLevel);
	}

} // namespace Hazel::Audio::DSP
