#pragma once

#include "VectorUtilities.h"

#include "choc/audio/choc_SampleBuffers.h"
#include "choc/audio/choc_SampleBufferUtilities.h"

namespace Hazel::Audio
{
	//==============================================================================
	class SampleBufferOperations
	{
	public:
		static inline void Add(float* destination, const float* source, uint32_t numSamples)
		{
			// TODO: add platform agnostic vectorized operations
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)

			VectorizedOperation::Add(destination, source, numSamples);
#else
			while (--numSamples > 0)
			{
				*destination += *source;
				++destination;
				++source;
			}
#endif
		}

		static inline void ApplyGainRamp(float* data, uint32_t numSamples, uint32_t numChannels, float gainStart, float gainEnd)
		{
			const float delta = (gainEnd - gainStart) / (float)numSamples;
			for (uint32_t i = 0; i < numSamples; ++i)
			{
				for (uint32_t ch = 0; ch < numChannels; ++ch)
					data[i * numChannels + ch] *= gainStart + delta * i;
			}
		}

		static inline void ApplyGainRampToSingleChannel(float* data, uint32_t numSamples, uint32_t numChannels, uint32_t channel, float gainStart, float gainEnd)
		{
			const float delta = (gainEnd - gainStart) / (float)numSamples;
			for (uint32_t i = 0; i < numSamples; ++i)
			{
				data[i * numChannels + channel] *= gainStart + delta * i;
			}
		}

		static inline void AddAndApplyGainRamp(float* dest, const float* source, uint32_t destChannel, uint32_t sourceChannel,
												uint32_t destNumChannels, uint32_t sourceNumChannels, uint32_t numSamples, float gainStart, float gainEnd)
		{
			if (gainEnd == gainStart)
			{
				for (uint32_t i = 0; i < numSamples; ++i)
					dest[i * destNumChannels + destChannel] += source[i * sourceNumChannels + sourceChannel] * gainStart;
			}
			else
			{
				const float delta = (gainEnd - gainStart) / (float)numSamples;
				for (uint32_t i = 0; i < numSamples; ++i)
				{
					dest[i * destNumChannels + destChannel] += source[i * sourceNumChannels + sourceChannel] * gainStart;
					gainStart += delta;
				}
			}
		}

		static inline void AddAndApplyGainRamp(float* dest, const float* source, uint32_t numChannels, uint32_t numSamples, float gainStart, float gainEnd)
		{
			if (gainEnd == gainStart)
			{
				for (uint32_t i = 0; i < numSamples; ++i)
				{
					for (uint32_t j = 0; j < numChannels; ++j)
						dest[i * numChannels + j] += source[i * numChannels + j] * gainStart;
				}
			}
			else
			{
				const float delta = (gainEnd - gainStart) / (float)numSamples;
				for (uint32_t i = 0; i < numSamples; ++i)
				{
					for (uint32_t j = 0; j < numChannels; ++j)
						dest[i * numChannels + j] += source[i * numChannels + j] * gainStart;

					gainStart += delta;
				}
			}
		}

		static inline void AddAndApplyGain(float* dest, const float* source, uint32_t destChannel, uint32_t sourceChannel,
											uint32_t destNumChannels, uint32_t sourceNumChannels, uint32_t numSamples, float gain)
		{
			for (uint32_t i = 0; i < numSamples; ++i)
				dest[i * destNumChannels + destChannel] += source[i * sourceNumChannels + sourceChannel] * gain;
		}

		static bool ContentMatches(const float* buffer1, const float* buffer2, uint32_t frameCount, uint32_t numChannels)
		{
			for (uint32_t frame = 0; frame < frameCount; ++frame)
			{
				for (uint32_t chan = 0; chan < numChannels; ++chan)
				{
					const auto pos = frame * numChannels + chan;
					if (buffer1[pos] != buffer2[pos])
						return false;
				}
			}

			return true;
		}

		static inline void AddInterleaved(float* dest, const float* source, uint32_t destChannel, uint32_t sourceChannel, uint32_t destNumChannels, uint32_t sourceNumChannels, uint32_t numFrames)
		{
			for (uint32_t i = 0; i < numFrames; ++i)
				dest[i * destNumChannels + destChannel] += source[i * sourceNumChannels + sourceChannel];
		}
		
		static inline void CopyInterleaved(float* dest, const float* source, uint32_t destChannel, uint32_t sourceChannel, uint32_t destNumChannels, uint32_t sourceNumChannels, uint32_t numFrames)
		{
			for (uint32_t i = 0; i < numFrames; ++i)
				dest[i * destNumChannels + destChannel] = source[i * sourceNumChannels + sourceChannel];
		}

		template<typename SampleType>
		static void Deinterleave(choc::buffer::ChannelArrayBuffer<SampleType>& dest, const float* source)
		{
			auto numChannels = dest.getNumChannels();
			auto destData = dest.getView().data.channels;

			for (uint32_t ch = 0; ch < dest.getNumChannels(); ++ch)
			{
				for (uint32_t s = 0; s < dest.getNumFrames(); ++s)
				{
					destData[ch][s] = source[s * numChannels + ch];
				}
			}
		}

		template <typename SampleType>
		static void Interleave(float* dest, const choc::buffer::ChannelArrayBuffer<SampleType>& source)
		{
			auto numChannels = source.getNumChannels();
			auto sourceData = source.getView().data.channels;

			for (uint32_t ch = 0; ch < source.getNumChannels(); ++ch)
			{
				for (uint32_t s = 0; s < source.getNumFrames(); ++s)
				{
					dest[s * numChannels + ch] = sourceData[ch][s];
				}
			}
		}

		static void Deinterleave(float* const* dest, const float* source, uint32_t numChannels, uint32_t numSamples)
		{
			for (uint32_t ch = 0; ch < numChannels; ++ch)
			{
				for (uint32_t s = 0; s < numSamples; ++s)
				{
					dest[ch][s] = source[s * numChannels + ch];
				}
			}
		}

		static void Interleave(float* dest, const float* const* source, uint32_t numChannels, uint32_t numSamples)
		{
			for (uint32_t ch = 0; ch < numChannels; ++ch)
			{
				for (uint32_t s = 0; s < numSamples; ++s)
				{
					dest[s * numChannels + ch] = source[ch][s];
				}
			}
		}

		template<typename T, template<typename> typename LayoutTypet>
		static T GetMagnitude(const choc::buffer::BufferView<T, LayoutTypet>& buffer, int startSample, int numSamples)
		{
			T mag(0);
			for (int i = 0; i < buffer.getNumChannels(); ++i)
			{
				for (int s = 0; s < numSamples; ++s)
					mag = std::max(std::abs(buffer.getChannel(i).data.data[s]), mag);

				// TODO: test which way is faster
				//choc::span channelData(buffer.getChannel(i).fromFrame(startSample).getIterator(i).sample, numSamples);
				//auto minMax = std::minmax_element(channelData.begin(), channelData.end());
				//mag = std::max(mag, std::max(std::abs(*minMax.first), *minMax.second));
			}

			return mag;
		}

		template<typename T>
		static T GetRMSLevel(const choc::buffer::ChannelArrayBuffer<T>& buffer, int channel, int startSample, int numSamples) noexcept
		{
			assert(channel >= 0 && channel < buffer.getNumChannels());
			assert(startSample >= 0 && numSamples >= 0 && startSample + numSamples <= buffer.getNumFrames());

			if (numSamples <= 0 || channel < 0 || channel >= buffer.getNumChannels() || buffer.getNumFrames() == 0)
				return T(0);

			T* data = &buffer.getSample(channel, startSample);
			double sum = 0.0;

			for (int i = 0; i < numSamples; ++i)
			{
				auto sample = (double)data[i];
				sum += sample * sample;
			}

			return static_cast<T> (std::sqrt(sum / numSamples));
		}

	};
} // namespace Hazel::Audio
