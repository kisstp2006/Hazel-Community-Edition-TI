#pragma once

#include "MiniaudioCpp/MiniaudioWrappers.h"

namespace Hazel::Audio::DSP
{
    struct HighPassFilter
    {
    public:
        HighPassFilter();
        ~HighPassFilter();

        enum EHPFParameters : uint8_t
        {
            CutOffFrequency
        };

		bool Initialize(JPL::NodeIO& insertionPoint);
        void Uninitialize();
        void SetCutoffFrequency(double frequency);
        void SetCutoffValue(double cutoffMultiplier);

        //ma_node_base* GetNode() { return &m_Node.base; }

        void SetParameter(uint8_t parameterIdx, float value);
        float GetParameter(uint8_t parameterIdx) const;
        const char* GetParameterLabel(uint8_t parameterIdx) const;
        std::string GetParameterDisplay(uint8_t parameterIdx) const;
        const char* GetParameterName(uint8_t parameterIdx) const;
        uint8_t GetNumberOfParameters() const;

    private:
		JPL::HPFNode m_Node;
		uint32_t m_SampleRate = 0;

		std::atomic<double> m_CutoffFrequency = 0.0f;
    };

} // namespace Hazel::Audio::DSP
