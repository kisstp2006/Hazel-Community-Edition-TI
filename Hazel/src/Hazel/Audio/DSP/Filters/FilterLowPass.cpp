#include <hzpch.h>
#include "FilterLowPass.h"

namespace Hazel::Audio::DSP
{
    //===========================================================================
    LowPassFilter::LowPassFilter()
    {
    }

    LowPassFilter::~LowPassFilter()
    {
        Uninitialize();
    }

    void LowPassFilter::Uninitialize()
    {
		m_Node.reset();
    }

    bool LowPassFilter::Initialize(JPL::NodeIO& insertionPoint)
    {
		Uninitialize();
        
        auto abortIfFailed = [&](bool result, const char* errorMessage)
        {
            if (!result)
            {
				HZ_CONSOLE_LOG_ERROR(errorMessage);
                HZ_CORE_ASSERT(false);
                Uninitialize();
                return true;
            }

            return false;
        };

        m_SampleRate = JPL::GetMiniaudioEngine(nullptr).GetSampleRate();
        const uint8_t numChannels = insertionPoint.Output.GetNumChannels();
            
		const bool initialized = m_Node.Init(numChannels, m_CutoffFrequency.load(), m_SampleRate);

		if (abortIfFailed(initialized, "Node Init failed"))
			return false;

		// attach to the output of the node that this filter is connected to
		bool attached = m_Node.OutputBus(0).AttachTo(insertionPoint.Input);
		if (abortIfFailed(attached, "Node attach failed"))
			return false;

		// attach passed in node to the filter
		attached = insertionPoint.Output.AttachTo(m_Node.InputBus(0));
		if (abortIfFailed(attached, "Node attach failed"))
			return false;

		return true;
	}

	// TODO: check for the "zipper" noise artefacts
	void LowPassFilter::SetCutoffFrequency(double frequency)
	{
		if (m_CutoffFrequency == frequency)
			return;

		m_CutoffFrequency = frequency;

		if (!m_Node)
			return;

		//? not thread safe
		m_Node.SetCutoffFrequency(m_CutoffFrequency.load());
	}

	void LowPassFilter::SetCutoffValue(double cutofNormilized)
	{
		double cutoffFrequency = cutofNormilized * 24000.0;
		if (m_CutoffFrequency == cutoffFrequency)
			return;

		m_CutoffFrequency = cutoffFrequency;

		//? not thread safe
		m_Node.SetCutoffFrequency(m_CutoffFrequency.load());
	}

	void LowPassFilter::SetParameter(uint8_t parameterIdx, float value)
	{
		if (parameterIdx == ELPFParameters::CutOffFrequency)
		{
			m_CutoffFrequency = (double)value;
			SetCutoffValue(m_CutoffFrequency.load()); // TODO: call this from update loop
		}
	}

	float LowPassFilter::GetParameter(uint8_t parameterIdx) const
	{
		if (parameterIdx == ELPFParameters::CutOffFrequency)
			return (float)m_CutoffFrequency.load();
		else
			return -1.0f;
	}

	const char* LowPassFilter::GetParameterLabel(uint8_t parameterIdx) const
	{
		if (parameterIdx == ELPFParameters::CutOffFrequency)
			return "Hz";
		else
			return "Unkonw parameter index";
	}

	std::string LowPassFilter::GetParameterDisplay(uint8_t parameterIdx) const
	{
		if (parameterIdx == ELPFParameters::CutOffFrequency)
			return std::to_string(m_CutoffFrequency.load());
        else
            return "Unkonw parameter index";
    }

    const char* LowPassFilter::GetParameterName(uint8_t parameterIdx) const
    {
        if (parameterIdx == ELPFParameters::CutOffFrequency)
            return "Cut-Off Frequency";
        else
            return "Unkonw parameter index";
    }

    uint8_t LowPassFilter::GetNumberOfParameters() const
    {
        return 1;
    }


} // namespace Hazel::Audio::DSP
