#include <hzpch.h>

#include "Reverb.h"

#include "Hazel/Audio/DSP/Components/revmodel.hpp"
#include "Hazel/Audio/DSP/Components/DelayLine.h"

namespace Hazel::Audio::DSP
{

void Reverb::process_reverb::Process(JPL::ProcessCallbackData& processBlock)
{
#if 0 // We actually need to continue processing to output the tail
	// If we don't have any input connected we need too clear the output buffer from garbage and to no do any processing
	if (processBlock.IsNullInput())
	{
		processBlock.FillOutputWithSilence();
		return;
	}
#endif

	const auto inputBuffer = processBlock.GetInputBuffer(0);
	const auto outputBuffer = processBlock.GetOutputBuffer(0);

	const float* pFramesIn = inputBuffer.data.data;   // Input bus @ index 0.
	float* pFramesOut = outputBuffer.data.data;       // Output bus @ index 0.

	auto inLeftChannel = inputBuffer.getIterator(0);
	auto inRightChannel = inputBuffer.getIterator(1);
	auto outLeftChannel = outputBuffer.getIterator(0);
	auto outRightChannel = outputBuffer.getIterator(1);

	const uint32_t channels = inputBuffer.getNumChannels();
	
	//? NOTE: This assumes the same number of channels for all inputs and outputs.
	HZ_CORE_ASSERT(channels == 2);

	// 1. Feed Pre-Delay
	auto* delay = delayLine;

	//const float* channelDataL = &pFramesIn[0];
	//const float* channelDataR = &pFramesIn[1];
	//float* outputL = &pFramesOut[0];
	//float* outputR = &pFramesOut[1];

	const float wetMix = 1.0f;
	const float dryMix = 1.0f - wetMix;
	const float feedback = 0.0f; // TODO: could use this feedback for larget spaces

	const uint32_t numFrames = inputBuffer.getNumFrames();
	int frames = numFrames;

	float tapOut[Audio::DEFAULT_MAX_CHANNELS]{ 0.0f };
	float tapIn[Audio::DEFAULT_MAX_CHANNELS]{ 0.0f };

	while (frames-- > 0)
	{
		delay->Tap(predelayTap, tapOut);

		float delayedSampleL = tapOut[0];//delay->PopSample(0);
		float delayedSampleR = tapOut[1];//delay->PopSample(1);
		HZ_CORE_ASSERT(!std::isnan(delayedSampleL));
		HZ_CORE_ASSERT(!std::isnan(delayedSampleR));

		float outputSampleL = (*inLeftChannel * dryMix + (wetMix * delayedSampleL));
		float outputSampleR = (*inRightChannel * dryMix + (wetMix * delayedSampleR));
		tapIn[0] = *inLeftChannel + (delayedSampleL * feedback);
		tapIn[1] = *inRightChannel + (delayedSampleR * feedback);

		//delay->PushSample(0, *inLeftChannel + (delayedSampleL * feedback));
		//delay->PushSample(1, *inRightChannel + (delayedSampleR * feedback));
		delay->PushFrame(tapIn);

		// Assign output sample computed above to the output buffer
		*outLeftChannel = outputSampleL;
		*outRightChannel = outputSampleR;
		inLeftChannel++;// = channels;
		inRightChannel++;// = channels;
		outLeftChannel++;// = channels;
		outRightChannel++;// = channels;
	}

	// 2. Process delayed signal with reverb
	reverb->processreplace(pFramesOut, &pFramesOut[1], pFramesOut, &pFramesOut[1], numFrames, channels);
}

//===========================================================================
Reverb::Reverb() {}

Reverb::~Reverb()
{
    Uninitialize();
}

void Reverb::Uninitialize()
{
	m_Node.reset();
	m_DelayLine.reset();
	m_RevModel.reset();
}

bool Reverb::Initialize(const JPL::InputBus& reverbDestination, bool startNode /*= true*/)
{
    HZ_CORE_ASSERT(m_Node.empty());
    
    const double sampleRate = MiniAudioEngine::Get().GetSampleRate();
    const uint8_t numChannels = reverbDestination.GetNumChannels();

    // Setting max pre-delay time to 1 second
    //m_DelayLine = std::make_unique<DelayLine>((int)sampleRate + 1);
    m_DelayLine = std::make_unique<TappedDelayLine>(numChannels, TappedDelayLine::DEFAULT_BUFFER_SIZE);
    m_RevModel = std::make_unique<revmodel>(sampleRate);

	const bool result = m_Node.Init(JPL::NodeLayout().WithInputs(numChannels).WithOutputs(numChannels), false);
    if (!result)
        return false;

    //m_DelayLine->SetConfig(m_Node.InputBus(0).GetNumChannels(), sampleRate);

    // Set default pre-delay time to 50ms
    //m_DelayLine->SetDelayMs(50);
	m_Node->predelayTap = static_cast<uint32_t>(JPL::GetMiniaudioEngine(nullptr).GetSampleRate() * 0.050f);

    m_Node->delayLine = m_DelayLine.get();
    m_Node->reverb = m_RevModel.get();

    if (!m_Node.OutputBus(0).AttachTo(reverbDestination))
	{
		HZ_CORE_ASSERT(false, "Node attach failed");
		return false;
	}

	if (startNode)
		return m_Node.StartNode();
	else
		return true;
}

bool Reverb::Initialize(const JPL::InputBus& reverbDestination, const ReverbParameters& parameters, bool startNode /*= true*/)
{
	if (!Initialize(reverbDestination, false))
		return false;

	SetParameter(EReverbParameters::PreDelay, parameters.PreDelay);
	SetParameter(EReverbParameters::RoomSize, parameters.RoomSize);
	SetParameter(EReverbParameters::Damp, parameters.Damp);
	SetParameter(EReverbParameters::Width, parameters.Width);
	SetParameter(EReverbParameters::Wet, parameters.Wet);
	SetParameter(EReverbParameters::Dry, parameters.Dry);

	if (startNode)
		return m_Node.StartNode();
	else
		return true;
}

void Reverb::Suspend()
{
    m_RevModel->mute();
}

void Reverb::Resume()
{
    m_RevModel->mute();
}


void Reverb::SetParameter(EReverbParameters parameter, float value)
{
    switch (parameter)
    {
    case PreDelay:
        HZ_CORE_ASSERT(value <= m_MaxPreDelay);
        //m_DelayLine->SetDelayMs((uint32_t)value);
		m_Node->predelayTap = static_cast<uint32_t>(JPL::GetMiniaudioEngine(nullptr).GetSampleRate() * (value * 0.001f));
        break;
    case Mode:
        m_RevModel->setmode(value);
        break;
    case RoomSize:
        m_RevModel->setroomsize(value); //the roomsize must be less than 1.0714, and so the GUI slider max should be 1 (f=0.98)
        break;
    case Damp:
        m_RevModel->setdamp(value);
        break;
    case Wet:
        m_RevModel->setwet(value);
        break;
    case Dry:
        m_RevModel->setdry(value);
        break;
    case Width:
        m_RevModel->setwidth(value); //! This could be incredibly useful for setting room portals and such
        break;
    }
}

float Reverb::GetParameter(EReverbParameters parameter) const
{
    float ret;

    switch (parameter)
    {
    case PreDelay:
        //ret = (float)m_DelayLine->GetDelayMs();
		ret = m_Node->predelayTap / JPL::GetMiniaudioEngine(nullptr).GetSampleRate() * 1000.0f;
        break;
    case Mode:
        ret = m_RevModel->getmode();
        break;
    case RoomSize:
        ret = m_RevModel->getroomsize();
        break;
    case Damp:
        ret = m_RevModel->getdamp();
        break;
    case Wet:
        ret = m_RevModel->getwet();
        break;
    case Dry:
        ret = m_RevModel->getdry();
        break;
    case Width:
        ret = m_RevModel->getwidth();
        break;
    }
    return ret;
}

const char* Reverb::GetParameterName(EReverbParameters parameter) const
{
    switch (parameter)
    {
    case PreDelay:
        return "Pre-delay";
        break;
    case Mode:
        return "Mode";
        break;
    case RoomSize:
        return "Room size";
        break;
    case Damp:
        return "Damping";
        break;
    case Wet:
        return "Wet level";
        break;
    case Dry:
        return "Dry level";
        break;
    case Width:
        return "Width";
        break;
    default:
        return "";
    }
}

std::string Reverb::GetParameterDisplay(EReverbParameters parameter) const
{
    switch (parameter)
    {
    case PreDelay:
        return std::to_string(m_Node->predelayTap / JPL::GetMiniaudioEngine(nullptr).GetSampleRate() * 1000.0f);
        break;
    case Mode:
        if (m_RevModel->getmode() >= freezemode)
            return "Freeze";
        else
            return "Normal";
        break;
    case RoomSize:
        return std::to_string(m_RevModel->getroomsize() * scaleroom + offsetroom);
        break;
    case Damp:
        return std::to_string((long)(m_RevModel->getdamp() * 100));
        break;
    case Wet:
        return std::to_string(m_RevModel->getwet() * scalewet);
        break;
    case Dry:
        return std::to_string(m_RevModel->getdry() * scaledry);
        break;
    case Width:
        return std::to_string((long)(m_RevModel->getwidth() * 100));
        break;
    default:
        return "";
    }
}

const char* Reverb::GetParameterLabel(EReverbParameters parameter) const
{
    switch (parameter)
    {
    case PreDelay:
        return "ms";
        break;
    case Mode:
        return "mode";
        break;
    case RoomSize:
        return "size";
        break;
    case Damp:
    case Width:
        return "%";
        break;
    case Wet:
    case Dry:
        return "dB";
        break;
    default:
        return "";
    }
}

} // namespace Hazel::Audio::DSP
