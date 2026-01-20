#include "hzpch.h"
#include "SoundGraphSound.h"
#include "Hazel/Audio/AudioEngine.h"
#include "Hazel/Audio/SoundGraph/SoundGraphSource.h"
#include "Hazel/Audio/SoundGraph/SoundGraph.h"

#include "Hazel/Asset/AssetManager.h"
// TODO: bad. move asset file to engine.
#include "Hazel/Editor/NodeGraphEditor/SoundGraph/SoundGraphAsset.h"

#include "Hazel/Debug/Profiler.h"

namespace Hazel
{
    using namespace Audio;
    using EPlayState = ESoundPlayState;

#if 0 // Enable logging of playback state changes
    #define LOG_PLAYBACK(...) HZ_CORE_INFO(__VA_ARGS__)
#else
    #define LOG_PLAYBACK(...)
#endif

    //==============================================================================
    SoundGraphSound::SoundGraphSound()
    {
    }

    SoundGraphSound::~SoundGraphSound()
    {
        // Technically, we should never have to unitit source here, because they are persistant with pool
        // and uninitialized when the engine is shut down. At least at this moment.
    }

	bool Hazel::SoundGraphSound::InitializeAudioCallback()
	{
		bool result = true;

		m_Source = CreateScope<SoundGraphSource>();
		
		result = m_Source->Initialize(JPL::BusConfig().WithInputs(2).WithOutputs(2));

		if (!result)
			return false;

		// Need to make sure the Context / Player is running before posting any events or parameter changes
		result = m_Source->StartNode();

		return result;
	}

    bool SoundGraphSound::InitializeDataSource(const Ref<SoundConfig>& config, MiniAudioEngine* audioEngine, const Ref<SoundGraph::SoundGraph>& source)
    {
        HZ_CORE_ASSERT(!IsPlaying());
        HZ_CORE_ASSERT(!bIsReadyToPlay);
        HZ_CORE_ASSERT(source);

        // Reset Finished flag so that we don't accidentally release this voice again while it's starting for the new source
        bFinished = false;

        // TODO: handle passing in different flags for decoding (from data source asset)
        // TODO: and handle decoding somewhere else, in some other way

        if (!config->DataSourceAsset)
            return false;

		
        AssetType type = AssetManager::GetAssetType(config->DataSourceAsset);
        if (type != AssetType::SoundGraphSound)
        {
            HZ_CORE_ASSERT(false);
            return false;
        }

		if (Application::IsRuntime())
		{
			m_DebugName = std::to_string(config->DataSourceAsset);
		}
		else
		{
			auto filepath = Project::GetEditorAssetManager()->GetFileSystemPath(config->DataSourceAsset);
			m_DebugName = Utils::GetFilename(filepath.string());
		}

		const bool callbackInitialized = InitializeAudioCallback();

		if (!callbackInitialized)
		{
			HZ_CORE_ASSERT(false, "Failed to initialize Audio Callback for SoundGraphSound.");
			return false;
		}

        // 4. Prepare streaming wave sources
        m_Source->UninitializeDataSources();
        const auto& graph = AssetManager::GetAsset<SoundGraphAsset>(config->DataSourceAsset);
        m_Source->InitializeDataSources(graph->WaveSources);
		// 5. Update preview player with the new compiled patch player

         // TODO: swap m_Source
        m_Source->SuspendProcessing(true);
        m_Source->ReplacePlayer(source);
        m_Source->SuspendProcessing(false);

        // 6. Initialize player's default parameter values (graph "preset")
            
        if (source)
        {
            m_SoundGraphPreset = graph->GraphInputs;
            const bool parametersSet = m_Source->ApplyParameterPreset(m_SoundGraphPreset);
            HZ_CORE_ASSERT(parametersSet);
        }
		
		// Initialize Effect Busses
	    InitializeEffects(config);

        // Setting base Volume and Pitch
        m_Volume = (double)config->VolumeMultiplier;
        m_Pitch = (double)config->PitchMultiplier;

		JPL::EngineNode& engineNode = m_Source->GetEngineNode();
		JPL::OutputBus engineNodeOutput = engineNode.OutputBus(0);

		engineNodeOutput.SetVolume(config->VolumeMultiplier); // TODO: implement Voice Volume vs Bus volumes vs Send volumes
        
        m_Source->SuspendProcessing(true);
		engineNode.SetPitch(config->PitchMultiplier);
        m_Source->SuspendProcessing(false);
		
		// TODO: maybe we shouldn't start processing until Source Manager attaches us to the required bus?
        SetLooping(config->bLooping);
        m_Source->SuspendProcessing(false);

        bIsReadyToPlay = true;
        return bIsReadyToPlay;
    }

    void SoundGraphSound::InitializeEffects(const Ref<SoundConfig>& config)
    {
		JPL::OutputBus sourceNodeOutput = m_Source->GetEngineNode().OutputBus(0);
		const uint32_t numChannels = sourceNodeOutput.GetNumChannels();
		
		// 1. Initialize busses
		{
			// Splitter splitting signal processed with source effects
			// between spatialized and non-spatialized paths
			m_OutputSplitter.Init(numChannels);

			// Effect processing that doesn't go to environmental sends,
			// sends spatialized audio.
			m_SpatializedEffectsBus.Initialize(numChannels);

#if 0 // old sends
			// Effect processing that goes to environmental sends
			// sends non-spatialized audio.
			m_EnvironmentalEffectsBus.Initialize(numChannels);
#else
			m_EnvitonmentalSends.Initialize(numChannels);
#endif
		}

		// 2. Attach busses
		{
			// Attach source to the splitter
			sourceNodeOutput.AttachTo(m_OutputSplitter.InputBus(0));

			// Connect Spatialized output
			m_OutputSplitter.OutputBus(SPLITTER_SPATIALIZED_BUS).AttachTo(m_SpatializedEffectsBus.GetInput());

#if 0 // old sends
			// Connect Non-spatialized output
			m_OutputSplitter.OutputBus(SPLITTER_NON_SPATIALIZED_BUS).AttachTo(m_EnvironmentalEffectsBus.GetInput());
#else
			m_OutputSplitter.OutputBus(SPLITTER_NON_SPATIALIZED_BUS).AttachTo(m_EnvitonmentalSends.GetInput());
#endif
		}

#if 0 // old sends
		// Mute the "passthrough" of the non-spatialized output,
		// we only need sends to be active.
		m_EnvironmentalEffectsBus.GetOutput().SetVolume(0);
#endif

		// We need to make sure to apply filtering and other insert effects
		// before splitting between spatialized and non-spatialized paths


        // High-Pass, Low-Pass filters
		{
			JPL::NodeIO insertionPoint
			{
				.Input = m_OutputSplitter.InputBus(0),
				.Output = sourceNodeOutput
			};

			// Attach LPF between source and output splitter
			m_LowPass.Initialize(insertionPoint);

			// Attach HPF between LPF and output splitter (overriding output of LPF)
			insertionPoint.Output = m_LowPass.GetOutput();
			m_HighPass.Initialize(insertionPoint);

			const double sampleRate = JPL::GetMiniaudioEngine(nullptr).GetSampleRateDouble();
			m_LowPass.SetCutoffFrequency(Audio::NormalizedToFrequency(config->LPFilterValue, sampleRate));
			m_HighPass.SetCutoffFrequency(Audio::NormalizedToFrequency(config->HPFilterValue, sampleRate));
		}
    }

    void SoundGraphSound::ReleaseResources()
    {
        // Duck-tape because uninitializing uninitialized na_nodes causes issues
        if (bIsReadyToPlay)
        {
            m_Source->Uninitialize();
            m_Source->UninitializeDataSources();
            // TODO: maybe completely delete m_Source?

			m_ReverbSend = nullptr;
			m_ERSend = nullptr;
			m_OutputSplitter.reset();
			m_SpatializedEffectsBus.Uninitialize();
			//m_EnvironmentalEffectsBus.Uninitialize();
			m_EnvitonmentalSends.Uninitialize();

            m_LowPass.Uninitialize();
            m_HighPass.Uninitialize();

            bIsReadyToPlay = false;
        }
    }

	JPL::OutputBus SoundGraphSound::GetSourceOutput()
	{
		return m_Source->GetEngineNode().OutputBus(0);
	}

    bool SoundGraphSound::Play()
    {
        if (!IsReadyToPlay())
            return false;

        LOG_PLAYBACK("Play: " + StringFromState(m_PlayState) + " -> ");

        switch (m_PlayState)
        {
        case EPlayState::Stopped:
            m_NextPlayState = EPlayState::Starting;
            break;
        case EPlayState::Starting:
            HZ_CORE_ASSERT(false);
            break;
        case EPlayState::Playing:
            StopNow(ResetPlaybackPosition);
            m_NextPlayState = EPlayState::Starting;
            break;
        case EPlayState::Pausing:
            StopNow();
            m_NextPlayState = EPlayState::Starting;
            break;
        case EPlayState::Paused:
            // Prepare fade-in for un-pause
            //ma_sound_set_fade_in_milliseconds(&m_Sound, 0.0f, m_StoredFaderValue, STOPPING_FADE_MS / 2);
            m_NextPlayState = EPlayState::Starting;
            break;
        case EPlayState::Stopping:
            StopNow(NotifyPlaybackComplete | ResetPlaybackPosition);
            m_NextPlayState = EPlayState::Starting;
            break;
        case EPlayState::FadingOut:
            break;
        case EPlayState::FadingIn:
            break;
        default:
            break;
        }

        bFinished = false;
		HZ_CORE_ASSERT(!m_Source->IsFinished());

        LOG_PLAYBACK("-> ..next state: " + StringFromState(m_NextPlayState));

        return true;

        // TODO: consider marking this sound for stop-fade and switching to new one to prevent click on restart
        //       or some other, lower level solution to fade-out stopping while starting to read from the beginning

    }

    bool SoundGraphSound::Stop()
    {
        bool result = true;
        switch (m_PlayState)
        {
        case EPlayState::Stopped:
            bFinished = true;
            result = false;
            break;
        case EPlayState::Starting:
            StopNow(ResetPlaybackPosition); // consider stop-fading
            m_NextPlayState = EPlayState::Stopping;
            break;
        case EPlayState::Playing:
            result = StopFade(STOPPING_FADE_MS);
            m_NextPlayState = EPlayState::Stopping;
            break;
        case EPlayState::Pausing:
            StopNow(NotifyPlaybackComplete | ResetPlaybackPosition);
            m_NextPlayState = EPlayState::Stopping;
            break;
        case EPlayState::Paused:
            StopNow(NotifyPlaybackComplete | ResetPlaybackPosition);
            m_NextPlayState = EPlayState::Stopping;
            break;
        case EPlayState::Stopping:
            StopNow(NotifyPlaybackComplete | ResetPlaybackPosition);
            break;
        case EPlayState::FadingOut:
        case EPlayState::FadingIn:
            StopNow();
            break;
        default:
            break;
        }
        m_LastFadeOutDuration = (float)STOPPING_FADE_MS / 1000.0f;
        LOG_PLAYBACK(StringFromState(m_PlayState));
        return result;
    }

    bool SoundGraphSound::Pause()
    {
        bool result = true;

        switch (m_PlayState)
        {
        case EPlayState::Playing:
            result = StopFade(STOPPING_FADE_MS);
            m_NextPlayState = EPlayState::Pausing;
            break;
        case EPlayState::FadingOut:
            break;
        case EPlayState::FadingIn:
            break;
        default:
            // If was called to Pause while not playing
            m_NextPlayState = EPlayState::Paused;
            result = true;
            break;
        }
        LOG_PLAYBACK(StringFromState(m_PlayState) + " -> " + StringFromState(m_NextPlayState));

        return result;
    }

    bool SoundGraphSound::StopFade(uint64_t numSamples)
    {
        constexpr double stopFadeTime = (double)STOPPING_FADE_MS * 1.1 / 1000.0;
        m_StopFadeTime = stopFadeTime;

        // Negative volumeBeg starts the fade from the current volume
        //~ma_sound_set_fade_in_pcm_frames(&m_Sound, -1.0f, 0.0f, numSamples);

        // TODO

        return true;
    }

    bool SoundGraphSound::StopFade(int milliseconds)
    {
        HZ_CORE_ASSERT(milliseconds > 0);

        const uint64_t fadeInFrames = (milliseconds * m_Source->GetEngineNode()->fader.config.sampleRate) / 1000;

        return StopFade(fadeInFrames);
    }

    bool SoundGraphSound::FadeIn(const float duration, const float targetVolume)
    {
        /*if (IsPlaying() || bStopping)
            return false;

        ma_result result;
        result = ma_sound_set_fade_in_milliseconds(&m_Sound, 0.0f, targetVolume, uint64_t(duration * 1000));
        if (result != MA_SUCCESS)
            return false;

        bPaused = false;
        m_StoredFaderValue = targetVolume;*/
        // TODO
        return Play(); //~ma_sound_start(&m_Sound) == MA_SUCCESS;
    }

    bool SoundGraphSound::FadeOut(const float duration, const float targetVolume)
    {
        //if (!IsPlaying())
        //    return false;

        //// If fading out not completely, store the end value to reference later as "current" value
        //if(targetVolume != 0.0f)
        //    m_StoredFaderValue = targetVolume;

        //m_LastFadeOutDuration = duration;
        //bFadingOut = true;
        //StopFade(int(duration * 1000));

        return true;
    }

    bool SoundGraphSound::IsPlaying() const
    {
        return m_PlayState != EPlayState::Stopped && m_PlayState != EPlayState::Paused;
    }

    bool SoundGraphSound::IsFinished() const
    {
        return bFinished/* && !bPaused*/;
    }

    bool SoundGraphSound::IsStopping() const
    {
        return m_PlayState == EPlayState::Stopping;
    }

    void SoundGraphSound::SetVolume(float newVolume)
    {
        // TODO
        //~ma_sound_set_volume(&m_Sound, m_Volume * (double)newVolume);
    }

    void SoundGraphSound::SetPitch(float newPitch)
    {
		m_Source->GetEngineNode().SetPitch(newPitch);
    }

    void SoundGraphSound::SetLooping(bool looping)
    {
        bLooping = looping;
        // TODO
        //~ma_sound_set_looping(&m_Sound, bLooping);
    }

    float SoundGraphSound::GetVolume()
    {
        // TODO
        //~return ma_node_get_output_bus_volume(&m_Sound, 0);
        return 1.0f;
    }

    float SoundGraphSound::GetPitch()
    {
		return m_Source->GetEngineNode().GetPitch();
    }

	//==============================================================================
    /// Sound Parameter Interface
    void SoundGraphSound::SetParameter(uint32_t pareterID, float value)
    {
        m_Source->SetParameter(pareterID, choc::value::createFloat32(value));
    }

    void SoundGraphSound::SetParameter(uint32_t pareterID, int value)
    {
        m_Source->SetParameter(pareterID, choc::value::createInt32(value));
    }

    void SoundGraphSound::SetParameter(uint32_t pareterID, bool value)
    {
        m_Source->SetParameter(pareterID, choc::value::createBool(value));
    }

    //==============================================================================
    ///
    void SoundGraphSound::SetLocation(const glm::vec3& location, const glm::vec3& orientation)
    {
#ifdef SPATIALIZER_TEST

        ma_sound_set_position(&m_Sound, location.x, location.y, location.z);
#else     
        //if(m_Spatializer.IsInitialized())
           // m_Spatializer.SetPositionRotation(location, orientation);
#endif
        //m_AirAbsorptionFilter.UpdateDistance(glm::distance(location, glm::vec3(0.0f, 0.0f, 0.0f)));
    }

    void SoundGraphSound::SetVelocity(const glm::vec3& velocity /*= { 0.0f, 0.0f, 0.0f }*/)
    {
    }

    void SoundGraphSound::Update(Hazel::Timestep ts)
    {
        HZ_PROFILE_FUNC();

		m_Source->Update(ts);

        Ref<SoundGraph::SoundGraph> graph = m_Source->GetGraph();

        auto notifyIfFinished = [&]
        {
            if (/*ma_sound_at_end(&m_Sound) == MA_TRUE && */onPlaybackComplete)
                onPlaybackComplete();
        };

		//? not used
        auto isNodePlaying = [&]
        {
            if (!graph)
                return false;

			// TODO: maybe also check if not suspended?
            return m_Source->IsAudioCallbackStarted();
        };

        auto isFadeFinished = [&]
        {
            return m_StopFadeTime <= 0.0;
        };

        m_StopFadeTime = glm::max(0.0, m_StopFadeTime - (double)ts.GetSeconds());

        m_PlayState = m_NextPlayState;

        switch (m_PlayState)
        {
        case EPlayState::Stopped:
            if (!bFinished)
            {
                bFinished = true;
                notifyIfFinished();
            }
            else
            {
                bFinished = true;
            }
            break;
        case EPlayState::Starting:
            if (graph)
            {

                //if (m_Source->IsSuspended())
                //    m_Source->SuspendProcessing(false);

                m_Source->SuspendProcessing(false);

                if (m_Source->SendPlayEvent())
                {
                    m_NextPlayState = EPlayState::Playing;
                    LOG_PLAYBACK("Upd: " + StringFromState(m_PlayState) + "->" + StringFromState(m_NextPlayState));

                    // Apply SoundGraph preset
                    bool parametersSet = m_Source->ApplyParameterPreset(m_SoundGraphPreset);
                    // Preset must match parameters (input events) of the compiled patch player 
                    HZ_CORE_ASSERT(parametersSet);
                }
                else
                {
                    HZ_CORE_ASSERT("Failed to post Play event to SoundGraph instance.");
                }
            }
#if 0
            if (isNodePlaying())
            {
                m_PlayState = EPlayState::Playing;
                LOG_PLAYBACK("Upd: " + StringFromState(m_PlayState));
            }
#endif
            break;
        case EPlayState::Playing:
        {
            //? DBG. Parameter change test
            /*static float time = 0.0f;
            static float volume = 1.0f;

            time += ts;
            const float step = 0.1f;
            if (time >= step)
            {
                time = 0.0f;

                volume = std::fmodf(volume += step, 1.0f);

                if (!m_Source->SetParameter("VolumePar", choc::value::Value(volume)))
                    HZ_CORE_ERROR("Failed to set VolumePar");
            }*/

            //if (!m_Source->IsAnyDataSourceReading() || m_Source->IsFinished())
			if (m_Source->IsFinished())
            {
                m_NextPlayState = EPlayState::Stopped;
                LOG_PLAYBACK("Upd: " + StringFromState(m_PlayState) + "->" + StringFromState(m_NextPlayState));
            }
            break;
        }
        case EPlayState::Pausing:
            if (isFadeFinished())
            {
                StopNow();
                m_NextPlayState = EPlayState::Paused;
                LOG_PLAYBACK("Upd: " + StringFromState(m_PlayState) + "->" + StringFromState(m_NextPlayState));
            }
            break;
        case EPlayState::Paused:
            break;
        case EPlayState::Stopping:
            if (isFadeFinished())
            {
                StopNow(NotifyPlaybackComplete | ResetPlaybackPosition);
                m_NextPlayState = EPlayState::Stopped;
                LOG_PLAYBACK("Upd: " + StringFromState(m_PlayState) + "->" + StringFromState(m_NextPlayState));
            }
            break;
        case EPlayState::FadingOut:
            break;
        case EPlayState::FadingIn:
            break;
        default:
            break;
        }
    }

    int SoundGraphSound::StopNow(bool notifyPlaybackComplete /*= true*/, bool resetPlaybackPosition /*= true*/)
    {
        // TODO: if !resetPlaybackPosition, just suspend processing?

        if (auto graph = m_Source->GetGraph())
        {
            // TODO: fade out before stopping?
            // TODO: clear buffer
			// TODO: send Stop event?
            m_Source->SuspendProcessing(true);
            if (resetPlaybackPosition)
                graph->Reset();
            m_Source->SuspendProcessing(false); // Probably unnecessary if the graph is stopped?

            // Need to reinitialize parameters after the player has been reset
            bool parametersSet = false;
            if (resetPlaybackPosition)
			{
				parametersSet = m_Source->ApplyParameterPreset(m_SoundGraphPreset);
				// Preset must match parameters (input events) of the compiled patch player 
				HZ_CORE_ASSERT(parametersSet);
			}

        }

        if (resetPlaybackPosition)
        {
            // Mark this voice to be released.
            bFinished = true;

            HZ_CORE_ASSERT(m_PlayState != EPlayState::Starting);
            m_NextPlayState = EPlayState::Stopped;
        }

        // Need to notify AudioEngine of completion,
        // if this is one shot, AudioComponent needs to be destroyed.
        if (notifyPlaybackComplete && onPlaybackComplete)
            onPlaybackComplete();

        return 1; //m_SoundSourceID;
    }

    int SoundGraphSound::StopNow(uint16_t options /*= None*/)
    {
        return StopNow(((uint16_t)EStopNowOptions::NotifyPlaybackComplete & options), ((uint16_t)EStopNowOptions::ResetPlaybackPosition & options));
    }

    float SoundGraphSound::GetCurrentFadeVolume()
    {
        // TODO: return volume accounted for distance attenuation, or better read output volume envelope.
        //~float currentVolume = ma_sound_get_current_fade_volume(&m_Sound);

        return 1.0f;
    }

    float SoundGraphSound::GetPriority()
    {
        return GetCurrentFadeVolume() * ((float)m_Priority / 255.0f);
    }

    float SoundGraphSound::GetPlaybackPercentage()
    {
        //! SoundGraph doesn't have a notion of playback progress.
        //  Return 0 or 1 if finished
        return m_Source->AreAllDataSourcesAtEnd() ? 1.0f : 0.0f;

        //~ma_uint64 currentFrame;
        //~ma_uint64 totalFrames;
        //~ma_sound_get_cursor_in_pcm_frames(&m_Sound, &currentFrame);

        // TODO: concider storing this value when initializing sound;
        //~ma_sound_get_length_in_pcm_frames(&m_Sound, &totalFrames);


        //~return (float)currentFrame / (float)totalFrames;
    }

} // namespace Hazel
