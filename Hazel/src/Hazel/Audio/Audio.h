#pragma once

#ifndef HZ_HEADLESS

#include "Hazel/Core/Timer.h"
#include "Hazel/Core/TimeStep.h"
#include "Hazel/Core/Delegate.h"

#include "Hazel/Audio/Types.h"

#include <JPLSpatial/Math/Position.h>


#include "choc/audio/choc_SampleBuffers.h"
#include "choc/audio/choc_SampleBufferUtilities.h"

#include "concurrentqueue/concurrentqueue.h"

#include <thread>
#include <atomic>
#include <queue>

#define HZ_AUDIO_USE_LOCK_FREE_QUEUE 1

/*  --------------------------
	Audio specific definitions
	Core concepts
--------------------------
*/

namespace Hazel {
	class MiniAudioEngine;

	namespace Audio {
		class AudioThreadFence;
	}
}

namespace Hazel::Audio {
	//static constexpr auto PCM_FRAME_CHUNK_SIZE = 1024;                                            //? for now unable to set engine block size
	static constexpr auto PCM_FRAME_CHUNK_SIZE = 480;                                               //  default block size with WASAPI backend
	static constexpr auto PCM_FRAME_CHUNK_MS = uint32_t(PCM_FRAME_CHUNK_SIZE / 48000.0f * 1000);    //  arbitrary value for sample rate, only need aproximate value ms
	static constexpr auto STOPPING_FADE_MS = 28;
	static constexpr float SPEED_OF_SOUND = 343.3f;
	static constexpr float SPEED_OF_SOUND_INV = 1.0f / 343.3f;
	static constexpr float MINUS_INF_DB = -96.0f;
	static constexpr uint32_t DEFAULT_MAX_CHANNELS = 32;

	//==============================================================================
	static constexpr const char* JOB_ID_UKNOWN = "UKNOWN";
	using AudioThreadCallbackFunction = std::function<void()>;
	class AudioFunctionCallback;
	struct TaskQueue;

	//==============================================================================
	///	Audio Update Thread
	class AudioThread // TODO: inherit from Hazel::Thread
	{
		AudioThread() = delete;
	public:
		static bool Start();
		static bool Stop();
		static bool IsRunning();
		static bool IsAudioThread();
		static std::thread::id GetThreadID();

	private:
		friend class Hazel::MiniAudioEngine;
		friend class AudioThreadFence;

#if HZ_AUDIO_USE_LOCK_FREE_QUEUE
		static void AddTask(AudioThreadCallbackFunction&& funcCb, const char* jobID);
#else
		static void AddTask(AudioThreadCallbackFunction&& funcCb, const char* jobID = "");
#endif
		static void OnUpdate();
		static float GetFrameTime() { return s_LastFrameTime.load(); }

		template<auto TFunction, class TClass>
		static void BindUpdateFunction(TClass* object)
		{
			using TUpdateFunc = void(TClass::*)(Timestep);
			static_assert(std::is_same_v<decltype(TFunction), TUpdateFunc>, "Invalid Update function signature.");

			onUpdateCallback.Bind<TFunction>(object);
		}

	private:
		static inline std::jthread* s_AudioThread{ nullptr };
		static inline std::atomic<bool > s_ThreadActive{ false };
		static inline std::atomic<std::thread::id> s_AudioThreadID{ std::thread::id() };

		//? std::queue may not be the best option here 
		static inline std::queue<AudioThreadCallbackFunction> s_AudioThreadJobs;
		static inline std::mutex s_AudioThreadJobsLock;

		static inline Delegate<void(Timestep)> onUpdateCallback;
		static inline Timer s_Timer;
		static inline Timestep s_TimeStep{ 0.0f };
		static inline std::atomic<float> s_LastFrameTime{ 0.0f };

		static inline TaskQueue* s_TaskQueue = nullptr;
	};


	static inline bool IsAudioThread()
	{
		/*if (sizeof(std::thread::id) == sizeof(uint64_t))
		{
			unsigned int audioThreadID = s_AudioThreadID.load();
			auto id = std::this_thread::get_id();
			uint64_t* ptr = (uint64_t*) &id;
			uint64_t thisThreadID = *ptr;

			return thisThreadID == audioThreadID;

		}
		else if (sizeof(std::thread::id) == sizeof(unsigned int))
		{
			unsigned int audioThreadID = s_AudioThreadID.load();
			auto id = std::this_thread::get_id();
			uint64_t* ptr = (uint64_t*) &id;
			unsigned int thisThreadID = *ptr;

			return thisThreadID == audioThreadID;
		}*/

		return std::this_thread::get_id() == AudioThread::GetThreadID();
	}

	//==============================================================================
	/// Used to wait for all pending audio thread tasks to complete
	class AudioThreadFence
	{
	public:
		AudioThreadFence();
		~AudioThreadFence();

		void Begin();
		void BeginAndWait();
		inline bool IsReady() const { return !m_Counter->GetRefCount(); }
		void Wait() const;

	private:
		struct Counter : RefCounted {};
		Counter* m_Counter = new Counter();
	};

	using Transform = JPL::Position<Vec3>;// JPH::Mat44;

	//==============================================================================

	static inline float Lerp(float a, float b, float t)
	{
		return a + t * (b - a);
	}

	static inline float NormalizedToFrequency(float value, double sampleRate)
	{
		const double nyquist = sampleRate * 0.5;
		static constexpr double minFrequency = 20.0;
		const double minFreqInv = 1.0 / minFrequency;
		const double octaveRange = glm::log2(nyquist * minFreqInv);
		const double frequency = glm::exp2(static_cast<double>(value) * octaveRange) * minFrequency;
		return static_cast<float>(glm::min(frequency, nyquist));
	}

	template<std::floating_point T>
	HZ_FORCE_INLINE static T GainToDecibels(T gain)
	{
		if (gain > T(0.0))
			return std::max(MINUS_INF_DB, static_cast<T>(std::log10(gain)) * T(20.0));
		else
			return MINUS_INF_DB;
	}

	template<std::floating_point T>
	static HZ_FORCE_INLINE T DecibelsToGain(T decibels)
	{
		if (decibels > MINUS_INF_DB)
			return std::pow(T(10.0), decibels * T(0.05));
		else
			return T(0);
	}

} // namespace Hazel::Audio

#endif
