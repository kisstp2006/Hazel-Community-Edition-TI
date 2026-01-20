#pragma once

#include "MiniaudioCpp/MiniaudioWrappers.h"

#include "Hazel/Core/Timer.h"
#include "Hazel/Scene/Scene.h"
#include "Hazel/Scene/Entity.h"

#include "Audio.h"
#include "AudioListener.h"
#include "VFS.h"
#include "Sound.h"
#include "AudioObject.h"
#include "EntityIDMaps.h"
#include "AudioEvents/AudioCommands.h"
#include "AudioEvents/CommandID.h"
#include "AudioComponent.h"
#if HZ_HAS_SPATIAL_AUDIO
#include "SpatialAudio/AcousticMaterial.h"
#endif

#include "Hazel/Scene/Components.h"
#include "Hazel/Utilities/ContainerUtils.h"

#include "AudioPlayback.h"

#include <optional>
#include <queue>
#include <shared_mutex>
#include <thread>

#include <glm/glm.hpp>

namespace YAML
{
    class Emitter;
    class Node;
}

namespace Hazel
{
    class SourceManager;
    class Sound;
    struct AudioComponent;
    struct AudioObjectData;

	namespace Audio
	{
		class ResourceManager;
		class AudioEventsManager;
		class SpatialAudioManager;

		struct SendValuesUpdate;

		struct VolumePositionData;
	}

    namespace Audio::DSP 
    {
        struct Reverb;
    }

	namespace Audio
	{
		inline static std::atomic<uint64_t> sMemoryUsedByEngine{ 0 };
		inline static std::atomic<uint64_t> sMemoryUsedByResourceManager{ 0 };
	}

    namespace Audio
    {
        struct Stats
        {
            uint32_t AudioObjects = 0;
            uint32_t ActiveEvents = 0;
            uint32_t NumActiveSounds = 0;
            uint32_t TotalSources = 0;
            uint64_t MemEngine = 0;
            uint64_t MemResManager = 0;
            uint64_t MemSpatialization = 0;
            float FrameTime = 0.0f;
        };
    

		// Memory usage counter
		using AllocationCallbackData = std::atomic<uint64_t>;

    } // namespace Audio

    /* ========================================
	   Generic Audio operations

	   Hardware Initialization, main Update hub
	   ----------------------------------------
    */
    class MiniAudioEngine
    {
    public:
        MiniAudioEngine();
        ~MiniAudioEngine();

        /* Initialize Instance */
        static void Init();

        /* Shutdown AudioEngine and tear down hardware initialization */
        static void Shutdown();

        static inline MiniAudioEngine& Get() { return *s_Instance; }
        static JPL::Engine& GetMiniaudioEngine() { return s_Instance->m_Engine; }
		double GetSampleRate() const { return m_Engine ? m_Engine.GetSampleRate() : 0.0; }

        static void SetSceneContext(const Ref<Scene>& scene);
        static Ref<Scene>& GetCurrentSceneContext();
        static void OnRuntimeStarting(UUID sceneID);
        static void OnSceneDestruct(UUID sceneID);

        void SerializeSceneAudio(YAML::Emitter& out, const Ref<Scene>& scene);
        void DeserializeSceneAudio(YAML::Node& data);

#if HZ_HAS_SPATIAL_AUDIO
		static const std::map<uint32_t, Audio::AcousticMaterial>& GetAcousticMaterials() { return Audio::AcousticMaterial::List; }
#endif // HZ_HAS_SPATIAL_AUDIO


		//==================================================================================
		/** Play audio file for the preview. Used in editor only.
		
		    @param sourceFile - source audio file asset
		*/
		void PreviewAudioFile(AssetHandle sourceFile);
		/** Stop any playing preview sounds. Used in editor only. */
		void StopActiveAudioFilePreview();

		//==================================================================================
		/// Packaging
		static bool BuildSoundBank(const std::filesystem::path& path);
		static bool UnloadCurrentSoundBank();

		//==================================================================================
        static Audio::Stats GetStats();

		/* Initializes AudioEngine and hardware. This is called from AudioEngine instance construct. 
            Executed on Audio Thread.

		   @returns true - if initialization succeeded, or if AudioEngine already initialized
		*/
        bool Initialize();

        /* Tear down hardware initialization. This is called from Shutdown(). Or AudioEngine deconstruct
            
		   @returns true - if initialization succeeded, or if AudioEngine already initialized
		*/
        bool Uninitialize();

		/** Should be called when a new project is loaded. */
		void OnProjectLoaded();

        //==================================================================================

		void StopAll(bool stopNow = false);
		void PauseAll();
		void ResumeAll();

		/* Stop all Active Sounds
		   @param stopNow - stop immediately if set 'true', otherwise apply "stop-fade" 
		*/
        static void StopAllSounds(bool stopNow = false) { s_Instance->StopAll(stopNow); }

        /* Pause Audio Engine. E.g. when game minimized. */
        static void Pause() { s_Instance->PauseAll(); } // TODO: just pause audio rendering callback, as well as Updates
        /* Resume paused Audio Engine. E.g. when game window restored from minimized state. */
        static void Resume() { s_Instance->ResumeAll(); }

        // Playback stated used to pause, or resume all of the audio globaly when game minimized.
        enum class EPlaybackState
        {
            Playing,
            Paused
        } m_PlaybackState{ EPlaybackState::Playing }; // Could add in "Initialized" state as well in the future.

        SourceManager* GetSourceManager() { return m_SourceManager.get(); }
        const SourceManager* GetSourceManager() const { return m_SourceManager.get(); }

		Audio::ResourceManager* GetResourceManager() { return m_ResourceManager.get(); }
		const Audio::ResourceManager* GetResourceManager() const { return m_ResourceManager.get(); }

#if HZ_HAS_SPATIAL_AUDIO
		Audio::SpatialAudioManager* GetSpatialAudioManager() { return m_SpatialAudioManager.get(); }
		const Audio::SpatialAudioManager* GetSpatialAudioManager() const { return m_SpatialAudioManager.get(); }
#endif // HZ_HAS_SPATIAL_AUDIO


        Audio::DSP::Reverb* GetMasterReverb() { return m_MasterReverb.get(); }

		struct UserConfig
		{
			double FileStreamingDurationThreshold = 30.0;
#if HZ_HAS_SPATIAL_AUDIO
			std::vector<Audio::AcousticMaterial> AcousticMaterials;
#endif // HZ_HAS_SPATIAL_AUDIO

		};
		UserConfig GetUserConfiguration() const { std::scoped_lock sl(m_UserConfigLock); return m_UserConfig; }
		void SetUserConfiguration(const UserConfig& newConfig) { std::scoped_lock sl(m_UserConfigLock); m_UserConfig = newConfig; }

        //==================================================================================

        /* Main Audio Thread tick update function */
        void Update(Timestep ts);

        /* Submit data to update Sound Sources from Game Thread.
		   @param updateData - updated data submitted on scene update
		*/
		void SubmitSourcePositionalData(std::vector<SoundSourcePositionUpdate>&& positionUpdate);
        void SubmitSourceParametersData(std::vector<SoundSourceParametersUpdate>&& parametersUpdate);

#if HZ_HAS_SPATIAL_AUDIO
		void SubmitReflectionSources(std::unordered_map<UUID, Audio::Transform>&& reflectionSources);
		
		void SubmitReverbVolumePositions(std::unordered_map<UUID, Audio::VolumePositionData>&& reverbPositions);
#endif

		/**	Must be called by Game Thread to delete any Entities that were created
			for one-shot Audio Events.
		*/
		////std::unordered_set<UUID> GetInactiveEntities();

        /* Update Audio Listener position from game Entity owning active AudioListenerComponent.
            Called from Game Thread.

		   @param newTranslation - new position to check Audio Listener against and to update from if changed
		   @param newDirection - new facing direction to check Audio Listener against and to update from if changed
		*/
        void UpdateListenerPosition(const Audio::Transform& newTransform);

        /* Update Audio Listener velocity from game Entity owning active AudioListenerComponent.
            Called from Game Thread.

		   @param newVelocity - new velocity to update Audio Listener from. This doesn't check if changed.
		*/
        void UpdateListenerVelocity(const Audio::Vec3& newVelocity);

        void UpdateListenerConeAttenuation(float innerAngle, float outerAngle, float outerGain);

        // TODO
        void RegisterNewListener(AudioListenerComponent& listenerComponent);

        
        //==================================================================================
        Audio::EventID PostTrigger(Audio::CommandID triggerCommandID, UUID objectID);

        // TODO
        void SetSwitch(Audio::SwitchCommand switchCommand, Audio::CommandID valueID);
        void SetState(Audio::StateCommand switchCommand, Audio::CommandID valueID);
        void SetParameter(Audio::ParameterCommand parameter, double value);
        
        SoundObject* InitiateNewVoice(UUID objectID, Audio::EventID playbackID, const Ref<SoundConfig>& sourceConfig);

    private:
        //==================================================================================
        // Internal utilities
        template<typename Function>
		void InvokeOnActiveSounds(uint64_t objectID, Function functionToInvoke);

		template<typename Function>
		void InvokeOnActiveSources(Audio::EventID playingEvent, Function functionToInvoke);

    public:
        //==================================================================================
        /// Sound Object Parameter Interface
        void SetParameterFloat(Audio::CommandID parameterID, uint64_t objectID, float value);
        void SetParameterInt(Audio::CommandID parameterID, uint64_t objectID, int value);
        void SetParameterBool(Audio::CommandID parameterID, uint64_t objectID, bool value);

		// TODO: move parameter storage/assignment to GameObject/AudioComponent?
        void SetParameterFloat(Audio::CommandID parameterID, Audio::EventID playingEvent, float value);
        void SetParameterInt(Audio::CommandID parameterID, Audio::EventID playingEvent, int value);
        void SetParameterBool(Audio::CommandID parameterID, Audio::EventID playingEvent, bool value);

		void SetLowPassFilterValueObj(uint64_t objectID, float value);
		void SetHighPassFilterValueObj(uint64_t objectID, float value);

		void SetLowPassFilterValue(Audio::EventID playbackID, float value);
		void SetHighPassFilterValue(Audio::EventID playbackID, float value);

        //==================================================================================

        // TODO: add blocking vs async versions
        /* Execute arbitrary function on Audio Thread. Used to synchronize updates between Game Thread and Audio Thread */
        static void ExecuteOnAudioThread(Audio::AudioThreadCallbackFunction&& func, const char* jobID = Audio::JOB_ID_UKNOWN);

		enum EIfThisIsAudioThread
		{
			ExecuteNow,
			ExecuteAsync // Add to the audio thread job queue
		};
        static void ExecuteOnAudioThread(EIfThisIsAudioThread policy, Audio::AudioThreadCallbackFunction&& func, const char* jobID = Audio::JOB_ID_UKNOWN);

		//==================================================================================
        /** 	Callback from Game Thread when an AudioComponent has been created
			(marking Entity as "audible" for our semantics)
		*/
        void OnAudibleEntityCreated(Entity entity);

        /** Callback from Game Thread when an Entity with AudioComponent
			is being destroyed.
		*/
        void OnAudibleEntityDestroy(Entity entity);

    private:
        /* Pre-initialize pool of Sound Sources */
        void CreateSources();

		//==========================================================================
		/// Used to flag update of stats at the end of the Update function, to not
		/// have to lock the Stats object inside of potentially hot loops.
		struct UpdateState
		{
			enum EFlags : int
			{
				Stats_ActiveSounds = BIT(0),
				Stats_AudioObjects = BIT(1),
				Stats_AudioComponents = BIT(2),
				Stats_ActiveEvents = BIT(3),
			};

			void Set(int flag) { m_Flags |= flag; }
			bool Has(EFlags flag) const { return (m_Flags & flag); }
			bool HasAny() const { return (bool)m_Flags; }
			int GetFlags() const { return m_Flags; }
			void Clear() { m_Flags = 0; }

		private:
			int m_Flags = 0;
		} m_UpdateState;

		void ProcessUpdateState();

		//==========================================================================
        /* Release sources that finished their playback back into pool */
        void ReleaseFinishedSources();

        /* Update back-end audio listener from AudioListener state object */
        void UpdateListener();

        /* Internal function call to update sound sources to new values recieved from Game Thread */
        void UpdateSourcePositions();
        void UpdateSourceParameters();

        /* This is called when there is no free source available in pool for new playback start request. */
        SoundObject* FreeLowestPrioritySource();


        //==================================================================================
        /// Playback interface. In most cases these functions are called from Game Thread.

		/*  Internal version of "Play" command. Posts Audio Event assigned to AudioComponent.

		    @param audioComponentID - AudioComponent to associate new sound with
		    @returns false - if failed to find audioComponentID in AudioComponentRegistry
		*/
        bool SubmitStartPlayback(uint64_t audioComponentID);

		/*  Internal version of "Stop" command. Attempts to stop Active Sources
		    initiated by playing events on AudioComponent.

		    @returns false - if failed to post event, or if audioComponentID is invalid
		*/
        bool StopActiveSoundSource(uint64_t audioComponentID);

        /*  Internal version of "Pause" command. Attempts to pause Active Sources
		    initiated by playing events on AudioComponent.

		    @returns false - if failed to find audioComponentID in AudioComponentRegistry
		*/
        bool PauseActiveSoundSource(uint64_t audioComponentID);

        /*  Internal version of "Resume" command. Attempts to resume Active Sources
             initiated by playing events on AudioComponent.

             @returns false - if failed to find audioComponentID in AudioComponentRegistry
         */
        bool ResumeActiveSoundSource(uint64_t audioComponentID);
        
        bool StopEventID(Audio::EventID playingEvent);
        bool PauseEventID(Audio::EventID playingEvent);
        bool ResumeEventID(Audio::EventID playingEvent);

        /*  Check if AudioComponent has any Active Events associated to it

		    @returns false - if there are not Active Events associated to the entityID
		*/
        bool HasActiveEvents(uint64_t entityID);
		
		//==================================================================================
		/// Action Handler interface (these functions must be called from Audio Thread only)
		// TODO: JP. move or wrap it in a nicer way
		int Action_StartPlayback(UUID objectID, Audio::EventID playingEvent, Ref<SoundConfig> target);

		bool Action_PauseVoicesOnAnObject(UUID objectID, Ref<SoundConfig> target);
		void Action_PauseVoices(Ref<SoundConfig> target);

		bool Action_ResumeVoicesOnAnObject(UUID objectID, Ref<SoundConfig> target);
		bool Action_ResumeVoices(Ref<SoundConfig> target);

		bool Action_StopVoicesOnAnObject(UUID objectID, Ref<SoundConfig> target);
		void Action_StopVoices(Ref<SoundConfig> target);

		void Action_StopAllOnObject(UUID objectID);
		void Action_StopAll();

		void Action_PauseAllOnObject(UUID objectID);
		void Action_PauseAll();

		bool Action_ResumeAllOnObject(UUID objectID);
		bool Action_ResumeAll();

		void Action_ExecuteOnSources(Audio::EActionTypeOnPlayingEvent action, const std::vector<Audio::SourceID>& sources);

		//==================================================================================
#if HZ_HAS_SPATIAL_AUDIO
		void SetReverbSends(Audio::SourceID source, const Audio::SendValuesUpdate& newSendValues);
		void UpdateReverbSendsForSources(UUID entityID, const Audio::SendValuesUpdate& newSendValues);
#endif

    private:
        friend class SourceManager;
        friend class Audio::ResourceManager;
        friend class Sound;
        friend class AudioPlayback;

        JPL::Engine m_Engine;
        ma_log m_maLog;
        bool bInitialized = false;
        JPL::Sound m_PreviewSound;

		mutable std::mutex m_UserConfigLock;
		UserConfig m_UserConfig;
        Scope<Audio::DSP::Reverb> m_MasterReverb;

		Scope<Audio::ResourceManager> m_ResourceManager;
		Scope<Audio::VFS> m_ResourceManagerVFS;
		Scope<SourceManager> m_SourceManager;
		Scope<Audio::AudioEventsManager> m_EventsManager;
#if HZ_HAS_SPATIAL_AUDIO
		Scope<Audio::SpatialAudioManager> m_SpatialAudioManager;
#endif

        AudioListener m_AudioListener;
        Ref<Scene> m_SceneContext;
        UUID m_CurrentSceneID;

		/* Maximum number of sources availble due to platform limitation, or user settings.
			(for now this is just an arbitrary number)
		*/
        int m_NumSources = 0;
        std::vector<SoundObject*> m_SoundSources;
        std::vector<SoundObject*> m_ActiveSounds;
        std::vector<SoundObject*> m_SoundsToStart;

		//==============================================
        std::mutex m_UpdateSourcePositionsLock;
        std::mutex m_UpdateSourceParametersLock;
		AtomicFlag flag_SourcePositionsUpdated;
		AtomicFlag flag_SourceParametersUpdated;
        std::vector<SoundSourcePositionUpdate> m_SourcePositionUpdateData;
        std::vector<SoundSourceParametersUpdate> m_SourceParametersUpdateData;
        
        std::mutex m_UpdateSourceReflectionsLock;
		std::unordered_map<UUID, Audio::Transform> m_ReflectionSourceUpdate;
		AtomicFlag flag_ReflectionSourcesUpdated;

		//==============================================

		struct VoiceData
		{
			float Pitch = 1.0f;
			float Volume = 1.0f;
		};

		struct /*alignas(HZ_CACHE_LINE)*/ VoiceHandle //! never changes
		{
			Audio::SourceID ID;							// ID to access by

			UUID OwningEntity;
			Audio::EventID InvokerEvent;
		};

		struct EventHandle
		{
			Audio::EventID ID;							// ID to access by

		private:
			friend bool operator==(const EventHandle& lhs, const EventHandle& rhs)
			{
				return lhs.ID == rhs.ID;
			}
		};

		std::vector<VoiceData> m_VoiceData;	// Initialized with the pool of Sources (for now)
		std::vector<VoiceHandle> m_VoiceHandles;
		std::unordered_map<UUID, std::vector<EventHandle>> m_EventHandles;

		std::unordered_map<UUID, AudioObjectData> m_ObjectData;	//! Audio Entity positions

		std::mutex m_InvalidEntitiesLock;
		std::unordered_set<UUID> m_InactiveEntities;

		struct VoiceInterface
		{
			static void SetPropertyOnVoices(UUID entityID, float VoiceData::* prop, float value)
			{
				auto& engine = MiniAudioEngine::Get();

				for (const auto& voice : engine.m_VoiceHandles)
				{
					if (voice.OwningEntity == entityID)
					{
						engine.m_VoiceData[voice.ID].*prop = value;
					}
				}
			}

			static void ReleaseVoiceHandle(Audio::SourceID id)
			{
				auto& engine = MiniAudioEngine::Get();
				Utils::RemoveIf(engine.m_VoiceHandles, [id](const VoiceHandle& handle) { return handle.ID == id; });
			}
		};
		friend struct VoiceInterface;

        //==============================================
        static MiniAudioEngine* s_Instance;
		
		Delegate<void(Audio::EventID, Audio::SourceID)> m_OnSourceFinished;
    };
} // namespace Hazel
