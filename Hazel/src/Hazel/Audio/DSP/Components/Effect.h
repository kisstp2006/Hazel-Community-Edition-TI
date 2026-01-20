#pragma once

#include "Hazel/Core/UUID.h"

#include "miniaudio/include/miniaudio_incl.h"

namespace Hazel::Audio::DSP
{
	// Forward declaration
	struct Effect;

	using ProcessCbFunc = std::function<void(JPL::ProcessCallbackData&)>;

	namespace Internal
	{
		struct process_effect
		{
			ma_node_base base;
			ProcessCbFunc ProcessCb;
			void Process(JPL::ProcessCallbackData& processBlock) { ProcessCb(processBlock); }

			static constexpr int FLAGS = MA_NODE_FLAG_CONTINUOUS_PROCESSING;
		};
	}

	//==========================================================================
	/// Effect is wrapper around a function processing input audio frames
	struct Effect
	{
		Effect(uint32_t numChannels, ProcessCbFunc processCallback);
		virtual ~Effect();

		JPL::InputBus GetInput() { return m_Node.InputBus(0); }
		JPL::OutputBus GetOutput() { return m_Node.OutputBus(0); }
		JPL::NodeIO GetIO() { return { GetInput(), GetOutput() }; }

	private:
		JPL::TBaseNode<Internal::process_effect> m_Node;
	};

	//==========================================================================
	///	Effect Send is a simple semantic wrapper around Splitter Node
	//	It splits input into two outputs.
	struct EffectSend final
	{
		EffectSend() = default;
		~EffectSend();

		bool Initialize(uint32_t numChannels);
		bool Initialize(const JPL::InputBus& destination);
		void Uninitialize();

		void SetSendLevel(float newSendLevel);
		float GetSendLevel() const { return m_Splitter.OutputBus(0).GetVolume(); }
		
		JPL::OutputBus GetPassThrough() { return m_Splitter.OutputBus(0); }
		JPL::InputBus GetSendInput() { return m_Splitter.InputBus(0); }
		JPL::OutputBus GetSendOutput() { return m_Splitter.OutputBus(1); }

		bool IsInitialized() const { return m_Splitter; }

	public:
		UUID ID;

	private:
		JPL::SplitterNode m_Splitter;
	};

	//==========================================================================
	/// Effect Bus is a chain of Effects, sequentially processing input
	struct EffectBus final
	{
		EffectBus() = default;
		explicit EffectBus(uint32_t numChannels);
		virtual ~EffectBus();

		bool Initialize(uint32_t numChannels);
		void Uninitialize();

		static constexpr auto LastIndex = uint32_t(-1);

		bool Insert(Effect* processor, uint32_t index = LastIndex, bool replace = false);
		bool Insert(ProcessCbFunc&& processor, uint32_t index = LastIndex, bool replace = false);

		Effect* GetEffect(uint32_t index);

		JPL::InputBus GetInput() { return m_BusIn.InputBus(0); }
		JPL::OutputBus GetOutput() { return m_BusOut.OutputBus(0); }
		
		// Add send tap, connecting it to the destinaation is up to the caller
		EffectSend* AddSend(uint32_t numChannels, float initialSendLevel = 1.0f);
		// Add send connected to destination input bus
		EffectSend* AddSend(const JPL::InputBus& destination, float initialSendLevel = 1.0f);

		// Set existing send level, or add new send and set send level
		EffectSend* SetSend(const JPL::InputBus& destination, float sendLevel, UUID ID);

		bool IsInitialized() const { return m_BusIn && m_BusOut; }

	private:
		uint32_t m_NumChannels;

		// Simple passthrough
		struct process_bus
		{
			ma_node_base base;
			void Process(JPL::ProcessCallbackData&);

			static constexpr int FLAGS = MA_NODE_FLAG_PASSTHROUGH | MA_NODE_FLAG_CONTINUOUS_PROCESSING;
		};
		JPL::TBaseNode<process_bus> m_BusIn;
		JPL::TBaseNode<process_bus> m_BusOut;

		std::vector<Effect*> m_EffectChain;

		// Using as the last node in the chain and to send audio to other busses
		std::vector<EffectSend*> m_Sends;
	};

} // Hazel::Audio::DSP
