#pragma once

#include "MiniaudioCpp/MiniaudioWrappers.h"
#include "AuxBus.h"

#include "Hazel/Core/UUID.h"

#include "farbot/include/farbot/RealtimeObject.hpp"

#include <functional>
#include <vector>

namespace Hazel::Audio
{
	class MultiSend
	{
	public:
		struct SendValue
		{
			UUID AuxBusID;

			float oldGain;
			float newGain;
		};
		using SendArray = std::vector<SendValue>;

	public:
		MultiSend() = default;

		bool Initialize(uint32_t numChannels);
		bool Initialize(uint32_t numChannels, const std::vector<AuxSendValue>& auxSends, const std::function<JPL::InputBus(UUID)>& getAuxBusInputCb);
		void Uninitialize();

		bool SetSends(const std::span<const AuxSendValue>& auxSends, const std::function<JPL::InputBus(UUID)>& getAuxBusInputCb);

		JPL::InputBus GetInput() { return m_BusIn.InputBus(0); }

	private:
		// Simple passthrough
		struct input_passthrough
		{
			ma_node_base base;
			void Process(JPL::ProcessCallbackData&);

			static constexpr int FLAGS = MA_NODE_FLAG_PASSTHROUGH /*| MA_NODE_FLAG_CONTINUOUS_PROCESSING*/;
		};
		JPL::TBaseNode<input_passthrough> m_BusIn;

		struct process_multi_send
		{
			ma_node_base base;
			void Process(JPL::ProcessCallbackData&);
			static constexpr int FLAGS = MA_NODE_FLAG_CONTINUOUS_PROCESSING | MA_NODE_FLAG_ALLOW_NULL_INPUT;

			SendArray Sends;
			AtomicFlag SendsDirty; //? not used
		};

		JPL::TBaseNode<process_multi_send> m_SwapNodes[2];
		uint32_t m_CurrentNodeIdx = 0;
		JPL::TBaseNode<process_multi_send>* m_CurrentNode = nullptr;
	};
} // namespace Hazel::Audio
