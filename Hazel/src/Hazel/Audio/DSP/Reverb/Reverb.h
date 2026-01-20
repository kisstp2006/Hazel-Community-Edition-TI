#pragma once

#include "ReverbParameters.h"

#include "MiniaudioCpp/MiniaudioWrappers.h"

#include <memory>

class revmodel;

namespace Hazel::Audio::DSP
{
    class DelayLine;
    class TappedDelayLine;

    enum EReverbParameters
    {
        PreDelay, Mode, RoomSize, Damp, Width, Wet, Dry,
        NumParams
    };


    struct Reverb
    {
    public:
        Reverb();
        ~Reverb();

        bool Initialize(const JPL::InputBus& reverbDestination, bool startNode = true);
        bool Initialize(const JPL::InputBus& reverbDestination, const ReverbParameters& parameters, bool startNode = true);
        void Uninitialize();

		JPL::InputBus GetInput() { return m_Node.InputBus(0); }
		JPL::OutputBus GetOutput() { return m_Node.OutputBus(0); }

        // TODO: put this into an EffectInterface
        void SetParameter(EReverbParameters parameter, float value);
        float GetParameter(EReverbParameters parameter) const;
        const char* GetParameterLabel(EReverbParameters parameter) const;
        std::string GetParameterDisplay(EReverbParameters parameter) const;
        const char* GetParameterName(EReverbParameters parameter) const;

    private:
        // --- Internal members
		
		static constexpr float m_MaxPreDelay = 1000.0f;

        struct process_reverb
        {
            ma_node_base base; // <-- This must always the first member and named 'base'.
            //DelayLine* delayLine;
            TappedDelayLine* delayLine;
            revmodel* reverb;
			std::atomic<uint32_t> predelayTap;
			
			void Process(JPL::ProcessCallbackData& processBlock);

			static constexpr int FLAGS = MA_NODE_FLAG_CONTINUOUS_PROCESSING /*| MA_NODE_FLAG_ALLOW_NULL_INPUT*/;
        };
        JPL::TBaseNode<process_reverb> m_Node;
        // ~ End of internal members

        std::unique_ptr<revmodel> m_RevModel = nullptr;
        //std::unique_ptr<DelayLine> m_DelayLine = nullptr;
        std::unique_ptr<TappedDelayLine> m_DelayLine = nullptr;

        //=================================
        //? Currently not used.
        void Suspend();
        void Resume();
    };

} // namespace Hazel::Audio::DSP
