#pragma once

#include "Audio.h"
#include "SampleBufferOperations.h"

#include "miniaudio/miniaudio.h"
#include "MiniaudioCpp/MiniaudioWrappers.h"

#include "choc/audio/choc_SampleBuffers.h"
#include "choc/audio/choc_SampleBufferUtilities.h"

namespace Hazel::Audio
{
	/* TODO: JP.
				Most of this can be replaced by new JPL::TBaseNode<my_processing_node> wrapper.
	*/

	class AudioCallback
	{
	public:
		AudioCallback() = default;
		virtual ~AudioCallback() = default;
		AudioCallback(AudioCallback&&) = default;
		AudioCallback& operator=(AudioCallback&&) = default;

		AudioCallback(const AudioCallback&) = delete;
		AudioCallback& operator=(const AudioCallback&) = delete;

		JPL::OutputBus GetAudioCallbackOutput(uint32_t busIndex) { return m_Node.OutputBus(busIndex); }
		bool IsAudioCallbackStarted() const { return m_Node.IsNodeStarted(); }

		bool Initialize(const JPL::BusConfig& busConfig);
		void Uninitialize();
		bool StartNode();

		virtual void SuspendProcessing(bool shouldBeSuspended) = 0;
		virtual bool IsSuspended() = 0;

	protected:
		virtual bool InitBase(uint32_t sampleRate, uint32_t maxBlockSize, const JPL::BusConfig& busConfig) = 0;
		virtual void ProcessBlockBase(JPL::ProcessCallbackData& processBlock) = 0;
		virtual void ReleaseResources() = 0;

		JPL::BusConfig m_BusConfig;

	private:
		bool bInitialized = false;

		struct processing_node
		{
			ma_node_base base;
			AudioCallback* callback;

			void Process(JPL::ProcessCallbackData& processBlock);

			static constexpr int FLAGS = MA_NODE_FLAG_CONTINUOUS_PROCESSING | MA_NODE_FLAG_ALLOW_NULL_INPUT;
		};
		JPL::TBaseNode<processing_node> m_Node;
	};

	template<typename T>
	class AudioCallbackInterleaved : public AudioCallback
	{
	public:
		virtual ~AudioCallbackInterleaved() = default;

	protected:
		bool InitBase(uint32_t sampleRate, uint32_t maxBlockSize, const JPL::BusConfig& busConfig) final { return Underlying().Init(sampleRate, maxBlockSize, busConfig); }

	private:
		// CRTP interface
		AudioCallbackInterleaved() = default;
		friend T;
		T& Underlying() { return static_cast<T&>(*this); }
		const T& Underlying() const { return static_cast<T const&>(*this); }

		void ProcessBlockBase(JPL::ProcessCallbackData& processBlock) final
		{
			Underlying().ProcessBlock(processBlock);
		}
	};


	template<typename T>
	class AudioCallbackDeinterleaved : public AudioCallback
	{
	public:
		virtual ~AudioCallbackDeinterleaved() = default;

	protected:
		bool InitBase(uint32_t sampleRate, uint32_t maxBlockSize, const JPL::BusConfig& busConfig) final
		{
			m_InDeinterleavedBuses.resize(busConfig.Inputs.size());
			for (int i = 0; i < m_InDeinterleavedBuses.size(); ++i)
			{
				m_InDeinterleavedBuses[i].resize({ busConfig.Inputs[i], maxBlockSize });
				m_InDeinterleavedBuses[i].clear();
			}

			m_OutDeinterleavedBuses.resize(busConfig.Outputs.size());
			for (int i = 0; i < m_OutDeinterleavedBuses.size(); ++i)
			{
				m_OutDeinterleavedBuses[i].resize({ busConfig.Outputs[i], maxBlockSize });
				m_OutDeinterleavedBuses[i].clear();
			}


			return Underlying().Init(sampleRate, maxBlockSize, busConfig);
		}

		void ClearBuffer()
		{
			m_InDeinterleavedBuses.clear();
			m_OutDeinterleavedBuses.clear();
		}

	private:
		// CRTP interface
		AudioCallbackDeinterleaved() = default;
		friend T;
		T& Underlying() { return static_cast<T&>(*this); }
		const T& Underlying() const { return static_cast<T const&>(*this); }

		void ProcessBlockBase(JPL::ProcessCallbackData& processBlock) final
		{
			if (!processBlock.IsNullInput())
			{
				for (int i = 0; i < m_BusConfig.Inputs.size(); ++i)
				{
					const auto inputBuffer = processBlock.GetInputBuffer(i);
					SampleBufferOperations::Deinterleave(m_InDeinterleavedBuses[i], inputBuffer.data.data);
				}
			}
			else
			{
				for (int i = 0; i < m_BusConfig.Inputs.size(); ++i)
					m_InDeinterleavedBuses[i].clear();
			}

			Underlying().ProcessBlock(m_InDeinterleavedBuses, m_OutDeinterleavedBuses, processBlock.GetInputFrameCount());

			for (int i = 0; i < m_BusConfig.Outputs.size(); ++i)
			{
				const auto outputBuffer = processBlock.GetOutputBuffer(i);
				SampleBufferOperations::Interleave(outputBuffer.data.data, m_OutDeinterleavedBuses[i]);
			}
		}

	private:
		std::vector<choc::buffer::ChannelArrayBuffer<float>> m_InDeinterleavedBuses;
		std::vector<choc::buffer::ChannelArrayBuffer<float>> m_OutDeinterleavedBuses;
	};


	class CallbackBindedDeinterleaved : public AudioCallbackDeinterleaved<CallbackBindedDeinterleaved>
	{
	public:
		CallbackBindedDeinterleaved() = default;
		virtual ~CallbackBindedDeinterleaved() = default;

		void SuspendProcessing(bool shouldBeSuspended) final { m_Suspended.store(shouldBeSuspended); }
		bool IsSuspended() final { return m_Suspended.load(); }

		std::function<void(const std::vector <choc::buffer::ChannelArrayBuffer<float>>& inBuffer,
								std::vector<choc::buffer::ChannelArrayBuffer<float>>& outBuffer)> onAudioCallback;
	private:
		friend AudioCallbackDeinterleaved<CallbackBindedDeinterleaved>;

		virtual void ReleaseResources() override {}
		bool Init(uint32_t sampleRate, uint32_t maxBlockSize, const JPL::BusConfig& config) { return true; }
		void ProcessBlock(const std::vector<choc::buffer::ChannelArrayBuffer<float>>& inBuffer, std::vector<choc::buffer::ChannelArrayBuffer<float>>& outBuffer, uint32_t numFramesRequested)
		{
			if (onAudioCallback && !m_Suspended.load())
				onAudioCallback(inBuffer, outBuffer);
		}

	private:
		std::atomic<bool> m_Suspended = false;
	};

	class CallbackBindedInterleaved : public AudioCallbackInterleaved<CallbackBindedInterleaved>
	{
	public:
		CallbackBindedInterleaved() = default;
		virtual ~CallbackBindedInterleaved() = default;

		void SuspendProcessing(bool shouldBeSuspended) final { m_Suspended.store(shouldBeSuspended); }
		bool IsSuspended() final { return m_Suspended.load(); }

		std::function<void(JPL::ProcessCallbackData& processBlock)> onAudioCallback;
	private:
		friend AudioCallbackInterleaved<CallbackBindedInterleaved>;

		virtual void ReleaseResources() override {}
		bool Init(uint32_t sampleRate, uint32_t maxBlockSize, const JPL::BusConfig& config) { return true; }
		void ProcessBlock(JPL::ProcessCallbackData& processBlock)
		{
			if (onAudioCallback && !m_Suspended.load())
				onAudioCallback(processBlock);
		}

	private:
		std::atomic<bool> m_Suspended = false;
	};

	class CallbackTest_Passthrough : public AudioCallbackInterleaved<CallbackTest_Passthrough>
	{
	public:
		CallbackTest_Passthrough() = default;

		void SuspendProcessing(bool shouldBeSuspended) override { m_Suspended.store(shouldBeSuspended); }
		bool IsSuspended() override { return m_Suspended.load(); }


	private:
		friend AudioCallbackInterleaved<CallbackTest_Passthrough>;

		void ReleaseResources() override {}
		bool Init(uint32_t sampleRate, uint32_t maxBlockSize, const JPL::BusConfig& config) /*override*/ { return true; }
		void ProcessBlock(JPL::ProcessCallbackData& processBlock) /*override*/
		{
			if (!m_Suspended.load())
				processBlock.CopyInputsToOutputs();
		}

	private:
		std::atomic<bool> m_Suspended = false;
	};

	class CallbackTest_PassthroughD : public AudioCallbackDeinterleaved<CallbackTest_PassthroughD>
	{
	public:
		CallbackTest_PassthroughD() = default;

		void SuspendProcessing(bool shouldBeSuspended) override { m_Suspended.store(shouldBeSuspended); }
		bool IsSuspended() override { return m_Suspended.load(); }


	private:
		friend AudioCallbackDeinterleaved<CallbackTest_PassthroughD>;

		void ReleaseResources() override {}
		bool Init(uint32_t sampleRate, uint32_t maxBlockSize, const JPL::BusConfig& config) /*override*/ { return true; }
		void ProcessBlock(const std::vector <choc::buffer::ChannelArrayBuffer<float>>& inBuffer, std::vector<choc::buffer::ChannelArrayBuffer<float>>& outBuffer, uint32_t numFramesRequested) /*override*/
		{
			if (!m_Suspended.load())
			{
				const uint32_t numBusses = static_cast<uint32_t>(std::min(inBuffer.size(), outBuffer.size()));
				for (uint32_t i = 0; i < numBusses; ++i)
					choc::buffer::copy(outBuffer[0], inBuffer[0]);
			}
		}

	private:
		std::atomic<bool> m_Suspended = false;
	};

} // namespace Hazel::Audio
