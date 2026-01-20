#pragma once

#include <vector>
#include <cassert>
#include <algorithm>
#include <cmath>

#include "Hazel/Audio/SourceManager.h"
#include "choc/audio/choc_SampleBuffers.h"

namespace Hazel::Audio::DSP
{

class DelayLine
{
public:
    explicit DelayLine(int maximumDelayInSamples = 0)
    {
        assert(maximumDelayInSamples >= 0);

        m_TotalSize = std::max(4, maximumDelayInSamples + 1);
        m_SampleRate = 44100.0;
    }

    void SetDelay(float newDelayInSamples)
    {
        auto upperLimit = (float)(m_TotalSize - 1);

        //? for now just setting delay to 1 sample, in the future might make sense to completely bypass it
        //? if delay time set to 0 by the user
        if (newDelayInSamples <= 0) newDelayInSamples = 1;
        assert(newDelayInSamples > 0 && newDelayInSamples <= upperLimit);
        
		// TODO: make sure this is not modified from other while Audio Thread is reading the Delay Line
        m_Delay = std::clamp(newDelayInSamples, (float)0, upperLimit);
        m_DelayInt = (int)std::floor(m_Delay);
    }
    void SetDelayMs(uint32_t milliseconds)
    { 
        SetDelay(float((double)milliseconds / 1000.0 * m_SampleRate));
    }

    float GetDelay() const { return m_Delay; }
    uint32_t GetDelayMs() const { return uint32_t(m_Delay / m_SampleRate * 1000.0); }

    double GetSampleRate() { return m_SampleRate; }

    void SetConfig(uint32_t numChannels, double sampleRate)
    {
        assert(numChannels > 0);

        m_BufferData.resize(numChannels);
        for (auto& ch : m_BufferData)
        {
            ch.resize(m_TotalSize);
            std::fill(ch.begin(), ch.end(), 0.0f);
        }

        m_WritePos.resize(numChannels);
        m_ReadPos.resize(numChannels);

        m_SampleRate = sampleRate;

        Reset();
    }

    void Reset()
    {
        for (auto vec : { &m_WritePos, &m_ReadPos })
            std::fill(vec->begin(), vec->end(), 0);

        for(auto& ch : m_BufferData)
            std::fill(ch.begin(), ch.end(), 0.0f);
    }

    void PushSample(int channel, float sample)
    {
        m_BufferData.at(channel).at(m_WritePos[(size_t)channel]) = sample;
        m_WritePos[(size_t)channel] = (m_WritePos[(size_t)channel] + m_TotalSize - 1) % m_TotalSize;
    }
    float PopSample(int channel, float delayInSamples = -1, bool updateReadPointer = true)
    {
        if (delayInSamples >= 0)
            SetDelay(delayInSamples);

        float result = [&, channel]() { auto index = (m_ReadPos[(size_t)channel] + m_DelayInt) % m_TotalSize;
                                        return m_BufferData.at(channel).at(index); }();

        if (updateReadPointer)
            m_ReadPos[(size_t)channel] = (m_ReadPos[(size_t)channel] + m_TotalSize - 1) % m_TotalSize;

        return result;
    }

private:
    double m_SampleRate;
    std::vector<std::vector<float, SourceManager::Allocator<float>>> m_BufferData;
    std::vector<int> m_WritePos, m_ReadPos;
    float m_Delay = 0.0;
    int m_DelayInt = 0, m_TotalSize = 4;
};

class TappedDelayLine
{
public:
	static constexpr uint32_t DEFAULT_BUFFER_SIZE = 1 << 16;				// 65536 frames, ~1.365s at 48kHz samplerate (1.486s at 44.1kHz)
	using SampleBuffer = typename choc::buffer::InterleavedBuffer<float>;

	TappedDelayLine(uint32_t numChannels, uint32_t numFrames)
		: m_WritePos(0)
		, m_MaxLength(numFrames /** numChannels*/)
	{
		auto isPowerOfTwo = [](uint32_t v) { return v != 0 && (v & (v - 1)) == 0; };
		HZ_CORE_ASSERT(isPowerOfTwo(m_MaxLength));

		m_SampleBuffer.resize({ .numChannels = numChannels , .numFrames = numFrames });
	}

	// TODO: overload to read multiple frame
	void Tap(uint32_t frame, float* outFrameData)
	{
		// TODO: maybe add a factory function to create valid Taps from this delay line
		//HZ_CORE_ASSERT(freame < m_MaxLength);

		// We don't do boudns checking here, just because.

		frame = GetBufferPosition(m_WritePos - frame);
		m_SampleBuffer.getSamplesInFrame(frame, outFrameData);
	}

	void PushFrame(const float* inputFrameData)
	{
		auto view = m_SampleBuffer.getView();
		const uint32_t bufferInputPosition = GetBufferPosition(m_WritePos);
		float* bufferData = &view.data.data[bufferInputPosition * m_SampleBuffer.getNumChannels()];
		memcpy(bufferData, inputFrameData, sizeof(float) * m_SampleBuffer.getNumChannels());
	
		// Increment write position
		m_WritePos = GetBufferPosition(m_WritePos + 1);
	}

	HZ_FORCE_INLINE uint32_t GetMaxTapLength() { return m_MaxLength; }

private:
	HZ_FORCE_INLINE uint32_t GetBufferPosition(int pos) const
	{
		// Wrap around max length
		return pos & (m_MaxLength - 1);
	}

private:
	uint32_t m_WritePos;
	uint32_t m_MaxLength;
	SampleBuffer m_SampleBuffer;
};

} // namespace Hazel::Audio::DSP
