#include "hzpch.h"
#include "Audio.h"

#include "Hazel/Core/Buffer.h"
#include "Hazel/Debug/Profiler.h"

#include <span>
#include <chrono>
using namespace std::chrono_literals;

namespace Hazel::Audio
{
	static constexpr size_t EXECUTION_QUEUE_CAPACITY = 1 << 14;
	static constexpr size_t EXECUTION_QUEUE_MAX_EXPLICIT_PRODUCERS = 2;
	static constexpr size_t EXECUTION_QUEUE_MAX_IMPLICIT_PRODUCERS = 4; // Potential Worker threads

	class AudioFunctionCallback
	{
	public:
		AudioFunctionCallback() = default;
		AudioFunctionCallback(AudioFunctionCallback&&) = default;
		AudioFunctionCallback& operator=(AudioFunctionCallback&&) = default;

		AudioFunctionCallback(const AudioFunctionCallback&) = delete;
		AudioFunctionCallback& operator=(const AudioFunctionCallback&) = delete;

		AudioFunctionCallback(AudioThreadCallbackFunction&& f, const char* jobID = JOB_ID_UKNOWN)
			: m_Func(std::forward<AudioThreadCallbackFunction>(f)), m_JobID(jobID)
		{
		}

		HZ_FORCE_INLINE void Execute()
		{
			m_Func();
		}

		const char* GetID() { return m_JobID; }

#if 0
		HZ_FORCE_INLINE void* operator new(size_t size)
		{
			if (s_Index >= EXECUTION_QUEUE_CAPACITY)
				throw std::bad_alloc{};

			return ::new (s_Ptr + s_Index++) AudioFunctionCallback({});
		}

		HZ_FORCE_INLINE void operator delete(void* ptr) noexcept
		{
			static_cast<AudioFunctionCallback*>(ptr)->~AudioFunctionCallback();
			s_Index;
		}
#endif

	private:
		friend class AudioThread;
		void ReleaseResoruces()
		{
			m_Func = {};
			m_JobID = JOB_ID_UKNOWN;
		}

	private:
		AudioThreadCallbackFunction m_Func = nullptr;
		const char* m_JobID = JOB_ID_UKNOWN;
	};

	struct TaskQueue
	{
		// TODO: override default traits and shadow 'malloc' and 'free
		// to use frame allocator if allocation is ever a bottleneck in performance
		moodycamel::ConcurrentQueue<AudioFunctionCallback> Queue
		{
			EXECUTION_QUEUE_CAPACITY,
			EXECUTION_QUEUE_MAX_EXPLICIT_PRODUCERS,
			EXECUTION_QUEUE_MAX_IMPLICIT_PRODUCERS
		};

		moodycamel::ProducerToken AudioThreadProducerToken{ Queue };
		// TODO: Game Thread token, map of tokens per thread
	};

#if HZ_AUDIO_USE_LOCK_FREE_QUEUE

	//TaskQueue AudioThread::s_TaskQueue = {};

	/*std::aligned_storage<sizeof(AudioFunctionCallback), alignof(AudioFunctionCallback)> g_AudioThreadTasksDequeueBuffer[EXECUTION_QUEUE_CAPACITY];
	
	std::span<AudioFunctionCallback> s_AudioThreadTasksDequeue{
			std::launder(reinterpret_cast<AudioFunctionCallback*>(&g_AudioThreadTasksDequeueBuffer)),
			std::launder(reinterpret_cast<AudioFunctionCallback*>(&g_AudioThreadTasksDequeueBuffer[EXECUTION_QUEUE_CAPACITY])) };*/
	std::array<AudioFunctionCallback, EXECUTION_QUEUE_CAPACITY> s_AudioThreadTasksDequeue;

#else
    static std::queue<AudioThreadCallbackFunction> s_AudioThreadJobsLocal;
#endif

	//==============================================================================
    bool AudioThread::Start()
    {
        if (s_ThreadActive)
            return false;

		s_TaskQueue = hnew TaskQueue();

        s_ThreadActive = true;
        s_AudioThread = hnew std::jthread([]
            {
                HZ_PROFILE_THREAD("AudioThread");
#if defined(HZ_PLATFORM_WINDOWS)

                HRESULT r;
                r = SetThreadDescription(
                    GetCurrentThread(),
                    L"Hazel Audio Thread"
                );
#endif
                HZ_CORE_INFO_TAG("Audio", "Spinning up Audio Thread.");
                while (s_ThreadActive)
                {
                    OnUpdate();
                }
                HZ_CORE_INFO_TAG("Audio", "Audio Thread stopped.");
            });
	
        s_AudioThreadID = s_AudioThread->get_id();

        return true;
    }

    bool AudioThread::Stop()
    {
        if (!s_ThreadActive)
            return false;

        s_ThreadActive = false;
		hdelete s_AudioThread;
		hdelete s_TaskQueue;

		s_AudioThread = nullptr;
		s_TaskQueue = nullptr;

        return true;
    }

    bool AudioThread::IsRunning()
    {
        return s_ThreadActive;
    }

    bool AudioThread::IsAudioThread()
    {
        return std::this_thread::get_id() == s_AudioThreadID;
    }

    std::thread::id AudioThread::GetThreadID()
    {
        return s_AudioThreadID;
    }

#if HZ_AUDIO_USE_LOCK_FREE_QUEUE
	void AudioThread::AddTask(AudioThreadCallbackFunction&& funcCb, const char* jobID)
	{
		HZ_PROFILE_FUNC();

		HZ_CORE_ASSERT(IsRunning());

		bool enqueued = false;

		if (IsAudioThread())
			enqueued = s_TaskQueue->Queue.try_enqueue(s_TaskQueue->AudioThreadProducerToken, AudioFunctionCallback{ std::forward<AudioThreadCallbackFunction>(funcCb), jobID });
		else
			enqueued = s_TaskQueue->Queue.try_enqueue(AudioFunctionCallback{ std::forward<AudioThreadCallbackFunction>(funcCb), jobID });

		if (!enqueued)
		{
			HZ_CORE_ERROR_TAG("AudioThread",
				"Failed to submit job '{}' to Audio Thread, Task Queue is full. "
				"Consider increasing capacity of the Task Queue. Current capacity: {}", jobID, EXECUTION_QUEUE_CAPACITY);
		}
	}
#else

    void AudioThread::AddTask(AudioThreadCallbackFunction&& funcCb, const char* /*jobID*/)
    {
		HZ_PROFILE_FUNC();

		std::scoped_lock lock(s_AudioThreadJobsLock);
		s_AudioThreadJobs.emplace(std::move(funcCb));
	}
#endif

	void AudioThread::OnUpdate()
	{
		HZ_PROFILE_FUNC();

		s_Timer.Reset();

		//---------------------------
		//--- Handle AudioThread Jobs

		{
			HZ_PROFILE_SCOPE_DYNAMIC("AudioThread::OnUpdate - Execution");


#if HZ_AUDIO_USE_LOCK_FREE_QUEUE
			auto dequeue = s_AudioThreadTasksDequeue.begin();

			// For now we dequeue as much as we can, assuming the capacity of the dequeue is at least the same as of the Task Queue
			size_t numDequeued = s_TaskQueue->Queue.try_dequeue_bulk(dequeue, s_AudioThreadTasksDequeue.size());
			while (numDequeued--)
			{
				auto& task = *dequeue++;
				task.Execute();
				task.ReleaseResoruces();
			}

#else
            auto& jobs = s_AudioThreadJobsLocal;
            {
                std::scoped_lock lock(s_AudioThreadJobsLock);
                s_AudioThreadJobsLocal = s_AudioThreadJobs;
                s_AudioThreadJobs = std::queue<AudioThreadCallbackFunction>();
            }
			if (!jobs.empty())
			{
                for (int i = (int)jobs.size() - 1; i >= 0; i--)
				{
					auto job = jobs.front();
					//HZ_CONSOLE_LOG_INFO("AudioThread. Executing: {}", job->GetID());
					job();

					// TODO: check if job ran successfully, if not, notify and/or add back to the queue
					jobs.pop();
					//delete job; // TODO: better allocation strategy
				}
			}
                // Should not run while jobs are not complete, instead re-add them to run on the next update loop
#endif
        }

        HZ_CORE_ASSERT(onUpdateCallback.IsBound(), "Update Function is not bound!");
        onUpdateCallback.Invoke(s_TimeStep);

        // Sleeping to let at least a single audio block to render before next OnUpdate
        // This should ensure that we don't pass too many updates to render thread
        // before it can handle previous ones.
		const auto sleepDurationMS = static_cast<uint32_t>(glm::max(static_cast<float>(PCM_FRAME_CHUNK_MS) - s_Timer.ElapsedMillis(), 0.0f));

		//! In reality Audio Thread is awoken after next Game Thread update
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepDurationMS));

        s_TimeStep = s_Timer.Elapsed();
        s_LastFrameTime = s_TimeStep.GetMilliseconds();
    }

	//==============================================================================
	AudioThreadFence::AudioThreadFence()
	{
		HZ_CORE_ASSERT(!IsAudioThread());
	}

	AudioThreadFence::~AudioThreadFence()
	{
		HZ_CORE_ASSERT(!IsAudioThread());

		Wait();
		delete m_Counter;
	}

	void AudioThreadFence::Begin()
	{
		HZ_CORE_ASSERT(!IsAudioThread());

		if (!AudioThread::IsRunning())
			return;

		Wait();

		m_Counter->IncRefCount();
#if HZ_AUDIO_USE_LOCK_FREE_QUEUE
		AudioThread::AddTask(
			[counter = m_Counter]
			{
				counter->DecRefCount();
			}
		, "AudioThreadFence");
#else
		AudioThread::AddTask(
			[counter = m_Counter]
			{
				counter->DecRefCount();
			}
		, "AudioThreadFence");
#endif
	}

	void AudioThreadFence::BeginAndWait()
	{
		Begin();
		Wait();
	}

	void AudioThreadFence::Wait() const
	{
		HZ_CORE_ASSERT(!IsAudioThread());

		while (!IsReady()) 
		{
		}
	}
} // namespace Hazel::Audio
