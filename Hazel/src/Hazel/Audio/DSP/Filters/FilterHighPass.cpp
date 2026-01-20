#include <hzpch.h>
#include "FilterHighPass.h"

namespace Hazel::Audio::DSP
{
    //===========================================================================
    static ma_allocation_callbacks allocation_callbacks;

    HighPassFilter::HighPassFilter()
    {
    }

    HighPassFilter::~HighPassFilter()
    {
        Uninitialize();
    }

	void HighPassFilter::Uninitialize()
	{
		m_Node.reset();
	}

	bool HighPassFilter::Initialize(JPL::NodeIO& insertionPoint)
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


	void HighPassFilter::SetCutoffFrequency(double frequency)
	{
		if (m_CutoffFrequency == frequency)
			return;

		m_CutoffFrequency = frequency;

		ma_hpf2_config config = ma_hpf2_config_init(m_Node->hpf.format, m_Node->hpf.channels, m_SampleRate, frequency, 0.707);

		// TODO: make sure this thread safe, e.i. using atomic operation to update the values
		ma_hpf2_reinit(&config, m_Node->hpf.pHPF2);
	}

    // TODO: check for the "zipper" noise artefacts
    void HighPassFilter::SetCutoffValue(double cutoffMultiplier)
    {
        double cutoffFrequency = cutoffMultiplier * 20000.0;
		if (m_CutoffFrequency == cutoffFrequency)
			return;

		m_CutoffFrequency = cutoffFrequency;


		ma_hpf2_config config = ma_hpf2_config_init(m_Node->hpf.format, m_Node->hpf.channels, m_SampleRate, cutoffFrequency, 0.707);

		// TODO: make sure this thread safe, e.i. using atomic operation to update the values
		ma_hpf2_reinit(&config, m_Node->hpf.pHPF2);
    }

    void HighPassFilter::SetParameter(uint8_t parameterIdx, float value)
    {
        if (parameterIdx == EHPFParameters::CutOffFrequency)
        {
            m_CutoffFrequency = (double)value;
            SetCutoffValue(m_CutoffFrequency.load()); // TODO: call this from update loop
        }
    }

    float HighPassFilter::GetParameter(uint8_t parameterIdx) const
    {
        if (parameterIdx == EHPFParameters::CutOffFrequency)
            return (float)m_CutoffFrequency.load();
        else
            return -1.0f;
    }

    const char* HighPassFilter::GetParameterLabel(uint8_t parameterIdx) const
    {
        if (parameterIdx == EHPFParameters::CutOffFrequency)
            return "Hz";
        else
            return "Unkonw parameter index";
    }

    std::string HighPassFilter::GetParameterDisplay(uint8_t parameterIdx) const
    {
        if (parameterIdx == EHPFParameters::CutOffFrequency)
            return std::to_string(m_CutoffFrequency.load());
        else
            return "Unkonw parameter index";
    }

    const char* HighPassFilter::GetParameterName(uint8_t parameterIdx) const
    {
        if (parameterIdx == EHPFParameters::CutOffFrequency)
            return "Cut-Off Frequency";
        else
            return "Unkonw parameter index";
    }

    uint8_t HighPassFilter::GetNumberOfParameters() const
    {
        return 1;
    }

} // namespace Hazel::Audio::DSP
