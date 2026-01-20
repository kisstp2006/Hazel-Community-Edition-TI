#include "hzpch.h"
#include "Sound.h"
#include "AudioEngine.h"

#include "ResourceManager.h"

#include "Hazel/Asset/AssetManager.h"
#include "Hazel/Core/Application.h"

namespace Hazel
{
    using namespace Audio;
    using EPlayState = ESoundPlayState;

#if 0 // Enable logging of playback state changes
    #define LOG_PLAYBACK(...) HZ_CONSOLE_LOG_INFO(__VA_ARGS__)
#else
    #define LOG_PLAYBACK(...)
#endif
	
    //==============================================================================

	Sound::Sound()
	{
	}

	Sound::~Sound()
    {
        // Technically, we should never have to unitit source here, because they are persistant with pool
        // and uninitialized when the engine is shut down. At least at this moment.
    }

    bool Sound::InitializeDataSource(const Ref<SoundConfig>& config, MiniAudioEngine* audioEngine)
    {
        HZ_CORE_ASSERT(!IsPlaying());
        HZ_CORE_ASSERT(!bIsReadyToPlay);
        
        // Reset Finished flag so that we don't accidentally release this voice again while it's starting for the new source
        bFinished = false;

        // TODO: handle passing in different flags for decoding (from data source asset)
        // TODO: and handle decoding somewhere else, in some other way
        
        if (!config->DataSourceAsset)
            return false;

		const std::string sourceFile = std::to_string(config->DataSourceAsset);

		if (Application::IsRuntime())
		{
			if (!audioEngine->GetResourceManager()->GetSoundBank()->Contains(config->DataSourceAsset))
			{
				HZ_CORE_ASSERT(false);
				return false;
			}

			m_DebugName = std::to_string(config->DataSourceAsset);
		}
		else
		{
			if (AssetManager::GetAssetType(config->DataSourceAsset) != AssetType::Audio)
			{
				HZ_CORE_ASSERT(false);
				return false;
			}

			m_DebugName = Project::GetEditorAssetManager()->GetFileSystemPath(config->DataSourceAsset).string();
		}


		//? For now preloading is handled only via C# API, later we might want to move some sort of automatic preloading to Resource Manager
		//audioEngine->GetResourceManager()->PreloadAudioFile(filepath);

		// TODO: move this whole init_from_file block to Source Manager
		const bool streaming = audioEngine->GetResourceManager()->IsStreaming(config->DataSourceAsset);
		const uint32_t flags = MA_SOUND_FLAG_DECODE | (streaming ? MA_SOUND_FLAG_STREAM : 0);
		
		// TODO: consider using initNotification to get notified when the sound fully decoded
		const bool result = m_Sound.Init(sourceFile.c_str(), flags);

        if (!result)
            return false;

        InitializeEffects(config);

        // Setting base Volume and Pitch
        m_Volume = config->VolumeMultiplier;
        m_Pitch = config->PitchMultiplier;
        m_Sound.SetVolume(config->VolumeMultiplier);
		m_Sound.SetPitch(config->PitchMultiplier);
        
        SetLooping(config->bLooping);

        bIsReadyToPlay = result;
        return result;
    }

    void Sound::InitializeEffects(const Ref<SoundConfig>& config)
    {
		JPL::OutputBus sourceNodeOutput = m_Sound.OutputBus(0);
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

    void Sound::ReleaseResources()
    {
        // Duck-tape because uninitializing uninitialized na_nodes causes issues
        if (bIsReadyToPlay)
        {
			m_Sound.reset();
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

    bool Sound::Play()
    {
        if (!IsReadyToPlay())
            return false;

        bool result = false;
        LOG_PLAYBACK("Old state: {}", SoundObject::StringFromState(m_PlayState));

        switch (m_PlayState)
        {
        case EPlayState::Stopped:
            bFinished = false;
            result = m_Sound.Start();
            m_PlayState = EPlayState::Starting;
            break;
        case EPlayState::Starting:
            HZ_CORE_ASSERT(false);
            break;
        case EPlayState::Playing:
            StopNow(false, true);
            bFinished = false;
            result = m_Sound.Start();
            m_PlayState = EPlayState::Starting;
            break;
        case EPlayState::Pausing:
            StopNow(false, false);
            result = m_Sound.Start();
            m_PlayState = EPlayState::Starting;
            break;
        case EPlayState::Paused:
            // Prepare fade-in for un-pause
            m_Sound.SetFade(0.0f, m_StoredFaderValue, STOPPING_FADE_MS / 2);
            result = m_Sound.Start();
            m_PlayState = EPlayState::Starting;
            break;
        case EPlayState::Stopping:
            StopNow(true, true);
            result = m_Sound.Start();
            m_PlayState = EPlayState::Starting;
            break;
        case EPlayState::FadingOut:
            break;
        case EPlayState::FadingIn:
            break;
        default:
            break;
        }
        LOG_PLAYBACK("New state: {}", SoundObject::StringFromState(m_PlayState));
        HZ_CORE_ASSERT(result);
        return result;

        // TODO: consider marking this sound for stop-fade and switching to new one to prevent click on restart
        //       or some other, lower level solution to fade-out stopping while starting to read from the beginning

    }

    bool Sound::Stop()
    {
        bool result = true;
        switch (m_PlayState)
        {
        case EPlayState::Stopped:
            bFinished = true;
            result = false;
            break;
        case EPlayState::Starting:
            StopNow(false, true); // consider stop-fading
            m_PlayState = EPlayState::Stopping;
            break;
        case EPlayState::Playing:
            result = StopFade(STOPPING_FADE_MS);
            m_PlayState = EPlayState::Stopping;
            break;
        case EPlayState::Pausing:
            StopNow(true, true);
            m_PlayState = EPlayState::Stopping;
            break;
        case EPlayState::Paused:
            StopNow(true, true);
            m_PlayState = EPlayState::Stopping;
            break;
        case EPlayState::Stopping:
            StopNow(true, true);
            break;
        case EPlayState::FadingOut:
            break;
        case EPlayState::FadingIn:
            break;
        default:
            break;
        }
        m_LastFadeOutDuration = static_cast<float>(STOPPING_FADE_MS)/ 1000.0f;
        LOG_PLAYBACK("{}", SoundObject::StringFromState(m_PlayState));
        return result;
    }

    bool Sound::Pause()
    {
        bool result = true;

        switch (m_PlayState)
        {
        case EPlayState::Playing:
            result = StopFade(STOPPING_FADE_MS);
            m_PlayState = EPlayState::Pausing;
            break;
        case EPlayState::FadingOut:
            break;
        case EPlayState::FadingIn:
            break;
        default:
            // If was called to Pause while not playing
            m_PlayState = EPlayState::Paused;
            result = true;
            break;
        }
        LOG_PLAYBACK("{}", SoundObject::StringFromState(m_PlayState));

        return result;
    }

    bool Sound::StopFade(uint64_t numSamples)
    {
        constexpr double stopFadeTime = (double)STOPPING_FADE_MS * 1.1 / 1000.0;
        m_StopFadeTime = static_cast<float>(stopFadeTime);

        // Negative volumeBeg starts the fade from the current volume
        m_Sound.SetFadeInFrames(-1.0f, 0.0f, numSamples);

        return true;
    }

    bool Sound::StopFade(int milliseconds)
    {
        HZ_CORE_ASSERT(milliseconds > 0);
        
		const uint64_t fadeInFrames = (milliseconds * m_Sound->engineNode.sampleRate) / 1000;

        return StopFade(fadeInFrames);
    }

    bool Sound::FadeIn(const float duration, const float targetVolume)
    {
        /*if (IsPlaying() || bStopping)
            return false;

        ma_result result;
        result = ma_sound_set_fade_in_milliseconds(&m_Sound, 0.0f, targetVolume, uint64_t(duration * 1000));
        if (result != MA_SUCCESS)
            return false;

        bPaused = false;
        m_StoredFaderValue = targetVolume;*/

        return m_Sound.Start() == MA_SUCCESS;
    }

    bool Sound::FadeOut(const float duration, const float targetVolume)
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

    bool Sound::IsPlaying() const
    {
        return m_PlayState != EPlayState::Stopped && m_PlayState != EPlayState::Paused;
    }

    bool Sound::IsFinished() const
    {
        return bFinished/* && !bPaused*/;
    }

    bool Sound::IsStopping() const
    {
        return m_PlayState == EPlayState::Stopping;
    }

    void Sound::SetVolume(float newVolume)
    {
        m_Sound.SetVolume(m_Volume * newVolume);
    }

    void Sound::SetPitch(float newPitch)
    {
		m_Sound.SetPitch(m_Pitch * newPitch);
    }

    void Sound::SetLooping(bool looping)
    {
        bLooping = looping;
		m_Sound.SetLooping(bLooping);
    }

    float Sound::GetVolume()
    {
        return ma_node_get_output_bus_volume(&m_Sound, 0);
    }

    float Sound::GetPitch()
    {
        return m_Sound.GetPitch();
    }

    void Sound::SetLocation(const glm::vec3& location, const glm::vec3& orientation)
    {
#ifdef SPATIALIZER_TEST

        ma_sound_set_position(&m_Sound, location.x, location.y, location.z);
#else     
        //if(m_Spatializer.IsInitialized())
           // m_Spatializer.SetPositionRotation(location, orientation);
#endif
        //m_AirAbsorptionFilter.UpdateDistance(glm::distance(location, glm::vec3(0.0f, 0.0f, 0.0f)));
    }

    void Sound::SetVelocity(const glm::vec3& velocity /*= { 0.0f, 0.0f, 0.0f }*/)
    {
    }

    void Sound::Update(Hazel::Timestep ts)
    {
        auto notifyIfFinished = [&]
        {
            if (m_Sound.IsAtEnd() && onPlaybackComplete)
                onPlaybackComplete();
        };

        auto isNodePlaying = [&]
        {
			return m_Sound.IsPlaying();
        };

        auto isFadeFinished = [&]
        {
            return m_StopFadeTime <= 0.0;
        };

        m_StopFadeTime = std::max(0.0f, m_StopFadeTime - ts.GetSeconds());

        switch (m_PlayState)
        {
        case EPlayState::Stopped:
            break;
        case EPlayState::Starting:
            if (isNodePlaying())
            {
                m_PlayState = EPlayState::Playing;
                LOG_PLAYBACK("Upd: {}", SoundObject::StringFromState(m_PlayState));
			}
			break;
		case EPlayState::Playing:
			if (!m_Sound.IsPlaying())
			{
				m_PlayState = EPlayState::Stopped;
				bFinished = true;
				notifyIfFinished();
				LOG_PLAYBACK("Upd: {}", SoundObject::StringFromState(m_PlayState));
			}
			break;
		case EPlayState::Pausing:
			if (isFadeFinished())
			{
				StopNow(false, false);
				m_PlayState = EPlayState::Paused;
				LOG_PLAYBACK("Upd: {}", SoundObject::StringFromState(m_PlayState));
            }
            break;
        case EPlayState::Paused:
            break;
        case EPlayState::Stopping:
            if (isFadeFinished())
            {
                StopNow(true, true);
                m_PlayState = EPlayState::Stopped;
                LOG_PLAYBACK("Upd: {}", SoundObject::StringFromState(m_PlayState));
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

    int Sound::StopNow(bool notifyPlaybackComplete /*= true*/, bool resetPlaybackPosition /*= true*/)
    {
        // Stop reading the data source
        m_Sound.Stop();

        if (resetPlaybackPosition)
        {
            // Reset data source read position to the beginning of the data
            m_Sound.SeekToFrame(0);

            // Mark this voice to be released.
            bFinished = true;

            HZ_CORE_ASSERT(m_PlayState != EPlayState::Starting);
            m_PlayState = EPlayState::Stopped;
        }
		// Force reset fader
        m_Sound->engineNode.fader.volumeEnd = 1.0f;

        // Need to notify AudioEngine of completion,
        // if this is one shot, AudioComponent needs to be destroyed.
        if (notifyPlaybackComplete && onPlaybackComplete)
            onPlaybackComplete();

        return 1; //m_SoundSourceID;
    }

    float Sound::GetCurrentFadeVolume()
    {
        // TODO: return volume accounted for distance attenuation, or better read output volume envelope.
        const float currentVolume = m_Sound.GetCurrentFadeVolume();
        return currentVolume;
    }

    float Sound::GetPriority()
    {
        return GetCurrentFadeVolume() * (static_cast<float>(m_Priority) / 255.0f);
    }

    float Sound::GetPlaybackPercentage()
    {
        const uint64_t currentFrame = m_Sound.GetCursorInFrames();
        // TODO: concider storing this value when initializing sound;
        const uint64_t totalFrames = m_Sound.GetLengthInFrames();
        return static_cast<float>(currentFrame)/ static_cast<float>(totalFrames);
    }

} // namespace Hazel
