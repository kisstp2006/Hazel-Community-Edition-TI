#include "hzpch.h"
#include "SourceManager.h"
#include "ResourceManager.h"
#include "AudioEngine.h"
#include "DSP/Components/Effect.h"
#include "DSP/Reverb/Reverb.h"
#include "DSP/Reverb/ReverbParameters.h"
#include "SpatialAudio/Spatializer/Spatializer.h"
#if HZ_HAS_SPATIAL_AUDIO
#include "DSP/Components/SimpleEffects.h"
#include "SpatialAudio/SpatialAudioManager.h"
#include "SpatialAudio/EarlyReflections.h"  
#endif // HZ_HAS_SPATIAL_AUDIO

#include "MultiSend.h"

#include "Hazel/Serialization/FileStream.h"

#include "SoundGraph/SoundGraphSound.h"
#include "SoundGraph/SoundGraphSource.h"
#include "SoundGraph/GraphGeneration.h"
#include "SoundGraph/Utils/SoundGraphCache.h"

#include "Hazel/Physics/JoltPhysics/JoltUtils.h"

#include <JPLSpatial/DistanceAttenuation.h>

/*
	Source Routing
	
	>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>> Data flows left to right >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>

	                                                                         +---------------------+
	                                                                         | Master Reverb Send  =-----+
	                                                                         =---------------------+     |
	                                                                         |                           |
	                                                                      +--=---------------------+     |
	                                                 +----------+    +----=  Spatialized Bus (FX)  =-----+
	+--------+    +-----------------------------+    |          =----+    +------------------------+     |    +----------+
	| Source =----= Pitch/Doppler -> LPF -> HPF =----+ Splitter |    	                                    +----= ENDPOINT |
	+--------+    +-----------------------------+    |          =----+    +------------------------+     |    +----------+
	                                                 +----------+    +----=  Non-spatial. Bus (FX) |     |
	                                                                      +--=------=------=-------+     |
	                                                                         |      |      |             |
	                                                                         =------=------=--------+    |
	                                                                         | Environmental Busses =----+
	                                                                         +----------------------+
*/

#define HZ_DEBUG_REVERB_FADES 0


namespace Hazel
{
    void SourceManager::AllocationCallback(uint64_t size)
    {
		Audio::sMemoryUsedByResourceManager += size;
    }

    void SourceManager::DeallocationCallback(uint64_t size)
    {
		Audio::sMemoryUsedByResourceManager -= size;
    }

	static constexpr auto MAX_NUM_CACHED_GRAPHS = 256; // TODO: get this value from somewhere reasonable

    //==================================================================================

    SourceManager::SourceManager(MiniAudioEngine& audioEngine, Audio::ResourceManager& resourceManager)
        : m_AudioEngine(audioEngine), m_ResourceManager(resourceManager)
    {
        m_Spatializer = CreateScope<Audio::DSP::Spatializer>();

        m_SoundGraphCache = CreateScope<SoundGraphCache>(MAX_NUM_CACHED_GRAPHS);
    }

    SourceManager::~SourceManager()
    {
        // TODO: release all of the sources
    }

    void SourceManager::Initialize()
    {
        m_Spatializer->Initialize();
	}

    void SourceManager::UninitializeEffects()
    {
        for (auto* source : m_AudioEngine.m_SoundSources)
            ReleaseSource(source->GetSourceID());

		m_Spatializer->Uninitialize();

		m_ReflectionsBuses.clear();
#if HZ_HAS_SPATIAL_AUDIO
		m_RoomVerbs.clear();
#endif
		m_ActiveReverbFades.clear();
		m_CurrentReverbSendValues.clear();
    }

    bool SourceManager::InitializeSource(uint32_t sourceID, const Ref<SoundConfig>& sourceConfig)
    {
        // TODO: refactor this to use the same, or more common initialization interface

        // If sourceConfig is SoundGraphAsset, initialize SoundGraphSource
        AssetType type = AssetManager::GetAssetType(sourceConfig->DataSourceAsset);
        if (type == AssetType::SoundGraphSound) // TODO: !!! Replace this with the new Sound Graph
        {
			//? If asset is not loaded, it's goint to attempt to load it here, this must be avoided!
            auto graphAsset				= AssetManager::GetAsset<SoundGraphAsset>(sourceConfig->DataSourceAsset);

			// Try to get prototype from cache if it's not loaded yet to this asset
			//? This is wat too SLOW! Even if loaded when asset loads because first time it loads when it's needed to be used
			//? unless used by Graph Editor, it's going to load it from disk and compile into an instance now,
			//? when it's needed to be played!
			Ref<SoundGraph::Prototype>& prototype = graphAsset->Prototype;
			if (!prototype)
			{
				// TODO: need to set new cache directory when new project is loaded
				const std::filesystem::path cacheDirectory = Project::GetCacheDirectory() / "SoundGraph";
				m_SoundGraphCache->SetCacheDirectory(cacheDirectory);

				// TODO: this might be not the fastest thing ever, reading from disk at this stage might not be the best idea
				//		Special "Runtime" Cache could solve this by preloading into memory / asset packs
				std::string name = graphAsset->CachedPrototype.stem().string();
				if (name.find("sound_graph_cache_") != std::string::npos)
					name = name.substr(18);

				graphAsset->Prototype = m_SoundGraphCache->ReadPtototype(name.c_str());
			}

			// TODO: get prototype from Asset Pack / runtime cache
			//			Load from file first and then store in memory asset pack?
			//			Or preload asset pack when startign scene?

            Ref<SoundGraph::SoundGraph> graphInstance;
            if (graphAsset->Prototype)
            {
                graphInstance = SoundGraph::CreateInstance(graphAsset->Prototype);
            }
            else
            {
				HZ_CONSOLE_LOG_ERROR("SourceManager::InitializeSource. Failed to initialize source, SoundGraph has to be built.");
                return false;
            }

			SoundGraphSound* soundSource = static_cast<SoundGraphSound*>(m_AudioEngine.m_SoundSources.at(sourceID)->SetSound(CreateScope<SoundGraphSound>()));
            if (soundSource->InitializeDataSource(sourceConfig, &m_AudioEngine, graphInstance))
            {

                JPL::EngineNode& engineNode = soundSource->m_Source->GetEngineNode();
                if (!engineNode)
                {
                    HZ_CORE_ASSERT(false, "Failed to initialize audio data soruce.");
                    return false;
                }

                // Initialize spatialization source
				// TODO: handle using parent's (parent group) spatialization vs override (config probably would be passed down here from parrent)
                if (sourceConfig->bSpatializationEnabled)
				{
					JPL::NodeIO spatializerInsertionPoint
					{
						.Input = soundSource->m_SpatializedEffectsBus.GetInput(),									// spatialized audio destination
						.Output = soundSource->m_OutputSplitter.OutputBus(soundSource->SPLITTER_SPATIALIZED_BUS),	// spatialized audio source
					};
					m_Spatializer->InitSource(sourceID, spatializerInsertionPoint, engineNode, sourceConfig->Spatialization);
					
					// Initialize environmental sends
					
					// TODO: add a more optimized "Sends" object, that use only a single buffer/ma_node and maybe no "passthrough"
					//		also need a multi-send - node that sends to many-many other nodes, with send control values (current/target)
					//		and interpolating gains if topology hasn't changed


				}

                //--- Set up Master Reverb send for the new source ---
                //----------------------------------------------------
                // TODO: Temp. In the future move this to Effects interface
				{
					// For the basic master reverb send we send the spatialized audio
					// to attenuate the send along with the direct source,
					// since this is not an envitonmental effect, but rather a creative/source effect
					JPL::InputBus reverbInput = m_AudioEngine.GetMasterReverb()->GetInput();
					soundSource->m_ReverbSend = soundSource->m_SpatializedEffectsBus.AddSend(reverbInput, sourceConfig->MasterReverbSend);
				}
	
#if 0
				// TODO: need to attach to the correct Reflection bus, or initialize reflection bus here
				if (!m_ReflectionsBuses.empty())
				{
					auto& reflectionBus = *m_ReflectionsBuses.begin()->second.second;
					soundSource->m_ERSend = soundSource->m_EnvironmentalEffectsBus.AddSend(reflectionBus.GetInput());
					//? temp. mute dry spatialzied output
					//soundSource->m_SpatializedEffectsBus.GetOutput().SetVolume(0);
				}
#endif
                return true;
            }
            else
            {
                HZ_CORE_ASSERT(false, "Failed to initialize audio data soruce.");
            }
        }
        else
        {
			// TODO: JP. maybe completely remove this old non-SoundGraph API

            Sound* soundSource = static_cast<Sound*>(m_AudioEngine.m_SoundSources.at(sourceID)->SetSound(CreateScope<Sound>()));

            if (soundSource->InitializeDataSource(sourceConfig, &m_AudioEngine))
            {
				JPL::InputBus reverbInput = m_AudioEngine.GetMasterReverb()->GetInput();

                // Initialize spatialization source
                if (sourceConfig->bSpatializationEnabled)
				{
					JPL::NodeIO spatializerInsertionPoint
					{
						.Input = soundSource->m_SpatializedEffectsBus.GetInput(),									// spatialized audio destination
						.Output = soundSource->m_OutputSplitter.OutputBus(soundSource->SPLITTER_SPATIALIZED_BUS),	// spatialized audio source
					};
					m_Spatializer->InitSource(sourceID, spatializerInsertionPoint, &soundSource->m_Sound->engineNode, sourceConfig->Spatialization);
				}

                //--- Set up Master Reverb send for the new source ---
                //----------------------------------------------------
                // TODO: Temp. In the future move this to Effects interface
				{
					// For the basic master reverb send we send the spatialized audio
					// to attenuate the send along with the direct source,
					// since this is not an envitonmental effect, but rather a creative/source effect
					JPL::InputBus reverbInput = m_AudioEngine.GetMasterReverb()->GetInput();
					soundSource->m_ReverbSend = soundSource->m_SpatializedEffectsBus.AddSend(reverbInput, sourceConfig->MasterReverbSend);
				}
      
				return true;
            }
            else
            {
                HZ_CORE_ASSERT(false, "Failed to initialize audio data soruce.");
            }
        }

        return false;
    }

    void SourceManager::ReleaseSource(uint32_t sourceID)
    {
        m_Spatializer->ReleaseSource(sourceID);
        m_AudioEngine.m_SoundSources.at(sourceID)->ReleaseResources();

        m_FreeSourcIDs.push(sourceID);
    }

    bool SourceManager::GetFreeSourceId(int& sourceIdOut)
    {
        if (m_FreeSourcIDs.empty())
            return false;

        sourceIdOut = m_FreeSourcIDs.front();
        m_FreeSourcIDs.pop();
        
        return true;
    }

	void SourceManager::CreteReflectionsBus(UUID entityID)
	{
#if HZ_HAS_SPATIAL_AUDIO
		// TODO: m_ReflectionBuses not cleared when Scene stops
		if (!m_ReflectionsBuses.count(entityID))
		{
			// TODO: get from the parent Bus
			const uint32_t numChannels = JPL::GetMiniaudioEngine(nullptr).GetEndpointBus().GetNumChannels();

			auto [it, emplaced] = m_ReflectionsBuses.emplace(entityID, std::make_pair(m_BusID++, std::make_unique<Audio::DSP::EffectBus>(numChannels)));
			auto& [id, bus] = it->second;

			//? temp testing
			// TODO: convert ER Effect from Effect to special Bus class
			bus->Insert(new Audio::EarlyReflectionsEffect(numChannels, Audio::EarlyReflectionsEffect::DEFAULT_BUFFER_SIZE));

			// TODO: reverb time estimation based on Room volume

			//? temp. Attaching ER bus to master reverb
			// Attach Send from ER to the reverb
			JPL::InputBus reverbInput = m_AudioEngine.GetMasterReverb()->GetInput();
			if (Audio::DSP::EffectSend* erBusReverbSend = bus->AddSend(reverbInput))
			{
				erBusReverbSend->SetSendLevel(0.3f);
			}
		}
#endif // HZ_HAS_SPATIAL_AUDIO

	}

	SourceManager::ReflectionsBusesMapEntry& SourceManager::GetOrCreteReflectionsBus(UUID entityID)
	{
		CreteReflectionsBus(entityID);
		return m_ReflectionsBuses.at(entityID);
	}

	void SourceManager::ReleaseReflectionsBus(UUID entityID)
	{
		auto it = m_ReflectionsBuses.find(entityID);
		
		if (it == m_ReflectionsBuses.end())
			return;
#if 0
		auto& [id, bus] = it->second;

		m_Spatializer->ReleaseSource(id);
#endif	
		//? do we need to reconnect input to the output of this bus?
		m_ReflectionsBuses.erase(it);
	}

#if HZ_HAS_SPATIAL_AUDIO
	void SourceManager::UpdateReflectionBus(UUID entityID, JPH::Array<Audio::ReflectionPathData>& reflections)
	{
		if (reflections.empty() || entityID == 0) [[unlikely]]
			return;

		auto& [id, reflectionBus] = GetOrCreteReflectionsBus(entityID);

		const uint32_t numChannels = reflectionBus->GetOutput().GetNumChannels();

		auto* tappedDelay = static_cast<Audio::EarlyReflectionsEffect*>(reflectionBus->GetEffect(0));
			
		std::vector<Audio::EarlyReflectionsEffect::Tap> taps;
		taps.reserve(reflections.size());

		for (Audio::ReflectionPathData& reflection : reflections)
		{
			//? this would be only useful if we store reflection ID in taps, but then the reflections need to also have a persistent ID
			//if (reflection.Updated.CheckAndResetIfDirty())
			{
				const float delayInSecons = reflection.PathLength * Audio::SPEED_OF_SOUND_INV;
				const uint32_t tapOffset = static_cast<uint32_t>(delayInSecons * MiniAudioEngine::Get().GetSampleRate());

				// Compute channel gains from VBAP
				// TODO:	Do we want to use spread and focus values for ERs?
				choc::SmallVector<float, Audio::DEFAULT_MAX_CHANNELS> channelGains =
					m_Spatializer->ComputeChannelGains(reflection.SourcePosition, numChannels);
				
				channelGains[0] *= reflection.VolumeMultiplier;
				channelGains[1] *= reflection.VolumeMultiplier;

				// TODO: find a way to keep filters and Taps persistent
				auto* filter = new Audio::MaterialAbsorptionFilter();
				const double sampleRate = MiniAudioEngine::Get().GetSampleRate();
				filter->Init(reflection.MaterialAbsorption, sampleRate, numChannels);

				taps.push_back(Audio::EarlyReflectionsEffect::Tap{
									.ReadPos = tapOffset,
									.ChannelGains = channelGains,
									.Filter = std::shared_ptr<Audio::MaterialAbsorptionFilter>(filter)
								});
			}
		}

		tappedDelay->SetTaps(std::move(taps));
	}

	class LateReverbEffect
	{
	public:
		LateReverbEffect() = default;
		LateReverbEffect(uint32_t numChannels, const Audio::ReverbParameters& reverbParameters)
		{
			Initialize(numChannels, reverbParameters);
		}

		bool Initialize(uint32_t numChannels, const Audio::ReverbParameters& reverbParameters)
		{
			auto* reverb = new Audio::DSP::Reverb();
			if (reverb->Initialize(JPL::GetMiniaudioEngine(nullptr).GetEndpointBus(), reverbParameters))
			{
				auto* panningGains = new Audio::DSP::VBAPPanner();
				if (panningGains->Initialize(numChannels) && reverb->GetOutput().AttachTo(panningGains->GetInput()))
				{
					m_Reverb = std::shared_ptr<Audio::DSP::Reverb>(reverb);
					m_Panner = std::shared_ptr<Audio::DSP::VBAPPanner>(panningGains);
					return true;
				}
				else
				{
					HZ_CORE_ASSERT(false, "Failed to initialize Panning Gains for Late Reverb Effect.");
					delete reverb;
					delete panningGains;
				}
			}
			else
			{
				HZ_CORE_ASSERT(false, "Failed to initialize Room Reverb for Late Reverb Effect.");
				delete reverb;
			}

			return false;
		}

		bool IsInitialized() const { return m_Reverb && m_Panner; }

		std::shared_ptr<Audio::DSP::Reverb> GetReverb() { return m_Reverb; }
		std::shared_ptr<Audio::DSP::VBAPPanner> GetPanner() { return m_Panner; }

	private:
		std::shared_ptr<Audio::DSP::Reverb> m_Reverb{ nullptr };
		std::shared_ptr<Audio::DSP::VBAPPanner> m_Panner{ nullptr };
	};

	void SourceManager::CreateRoomVerb(UUID roomEntityID, const Audio::ReverbParameters& reverbParameters)
	{
		if (!m_RoomVerbs.count(roomEntityID))
		{
			auto* reverbEffect = new LateReverbEffect();
			if (reverbEffect->Initialize(m_AudioEngine.GetMiniaudioEngine().GetEndpointBus().GetNumChannels(), reverbParameters))
			{
				// TODO: spatialization
				m_RoomVerbs[roomEntityID] = std::shared_ptr<LateReverbEffect>(reverbEffect);
				
			}
			else
			{
				HZ_CORE_ASSERT(false, "Failed to initialize Room Reverb");
				delete reverbEffect;
			}
		}
	}

	void SourceManager::DeleteRoomVerb(UUID roomEntityID)
	{
		m_RoomVerbs.erase(roomEntityID);
	}

	std::shared_ptr<Audio::DSP::Reverb> SourceManager::GetRoomVerb(UUID entityID) const
	{
		return m_RoomVerbs.at(entityID)->GetReverb();
	}

	bool SourceManager::UpdateLateReverbs(UUID entityID, const JPH::Array<Audio::AuxSendData>& reverbSends)
	{
		// TODO: room / reverb volume mutual exclusions

		choc::SmallVector<Audio::AuxFade, 4>& currentFades = m_ActiveReverbFades[entityID];

		for (const Audio::AuxSendData& sendData : reverbSends)
		{
			auto existingFade = std::ranges::find_if(currentFades,
													[busID = sendData.SendValue.AuxBusID](const Audio::AuxFade& fade) { return fade.AuxBusID == busID; });

			if (existingFade != std::ranges::end(currentFades))
			{
				existingFade->IsFadingOut = false;
				existingFade->UpdateValues(sendData.FadeValue);
			}
			else
			{
				currentFades.emplace_back(sendData);
			}
		}

		for (Audio::AuxFade& fade : currentFades)
		{
			auto existingFade = std::ranges::find_if(reverbSends,
													[busID = fade.AuxBusID](const Audio::AuxSendData& sendData) { return sendData.SendValue.AuxBusID == busID; });

			if (existingFade == std::ranges::end(reverbSends))
			{
				// This fade of this sound source not valid for the new location of the sound source,
				// start fading out.
				fade.IsFadingOut = true;
			}
		}

		return true;
	}

	bool SourceManager::SetReverbSends(UUID entityID, JPH::Array<Audio::AuxSendValue>&& reverbSends)
	{
		m_CurrentReverbSendValues[entityID] = { std::move(reverbSends) };

		if (onReverbSendsChagned) [[likely]]
		{
			onReverbSendsChagned.Invoke(entityID, m_CurrentReverbSendValues.at(entityID));
			return true;
		}
		else
		{
			return false;
		}
	}

	void SourceManager::UpdateFades(Timestep ts)
	{
		for (auto& [sourceID, fades] : m_ActiveReverbFades)
		{
			// First we tick interpolating values
			std::ranges::reverse_view fadesView(fades);
			
			for (auto fade = fadesView.begin(); fade != fadesView.end(); ++fade)
			{
				
#if HZ_DEBUG_REVERB_FADES
					auto value = fade->GetSendValue();
					HZ_CONSOLE_LOG_INFO("Rev ID: {} | fade: {}", value.AuxBusID, value.SendValue);
#endif
				if (!fade->Update(ts))
				{
					// Remove the fade if completely faded out
					fades.erase(std::next(fade).base());

					if ((++fade) == fadesView.end())
						break;
				}
			}

			// Update actual sends if needed
			const Audio::SendValuesUpdate& currentSendValues = m_CurrentReverbSendValues[sourceID];
			if (currentSendValues.NeedUpdate(fades))
			{
				JPH::Array<Audio::AuxSendValue> newSendValues;
				newSendValues.reserve(fades.size());
				
				for (const Audio::AuxFade& fade : fades)
					newSendValues.push_back(fade.GetSendValue());

				SetReverbSends(sourceID, std::move(newSendValues));
			}
		}
	}
#endif

	void SourceManager::ReleaseResources(UUID entityID)
	{
		m_ActiveReverbFades.erase(entityID);
		m_CurrentReverbSendValues.erase(entityID);
	}

	void SourceManager::ResetEnvironmentalSends()
	{
		m_ActiveReverbFades.clear();
		m_CurrentReverbSendValues.clear();
	}

#if HZ_HAS_SPATIAL_AUDIO
	void SourceManager::UpdateReverbVolumePositions(const std::unordered_map<UUID, Audio::VolumePositionData>& updatedPosition)
	{
		// We should only receive data for LateReverbComponents with Spatialization enabled

		// Update spatialziation
		for (auto& [entityID, reverb] : m_RoomVerbs)
		{
			auto it = updatedPosition.find(entityID);
			if (it == updatedPosition.end())
				continue;

			const auto& [entityPosition, leftEdge, rightEdge] = it->second;

			auto panner = reverb->GetPanner();

			if (!panner) [[unlikely]]
				continue;

			const uint32_t numChannels = panner->GetOutput().GetNumChannels();
			
#if 0
			choc::SmallVector<float, Audio::DEFAULT_MAX_CHANNELS> channelGainsL =
					m_Spatializer->ComputeChannelGains(leftEdge, numChannels);

			choc::SmallVector<float, Audio::DEFAULT_MAX_CHANNELS> channelGainsR =
				m_Spatializer->ComputeChannelGains(rightEdge, numChannels);

			choc::SmallVector<float, Audio::DEFAULT_MAX_CHANNELS>& channelGainsCombined = channelGainsL;

			const float numChannelsInverse = 1.0f / static_cast<float>(numChannels);

			std::transform(channelGainsCombined.begin(), channelGainsCombined.end(), channelGainsCombined.begin(),
				[&, gainsR = channelGainsR.begin()](float v) mutable
				{

					const float v2 = *gainsR++;
					return std::sqrtf((v * v + v2 * v2) * numChannelsInverse);
				});

			panner->SetGains({ channelGainsCombined.data(), numChannels });
#else

			const uint32_t numOutChannels = 2;
			// For now we assume reverb has only two channels that we position at the edges of the volume
			HZ_CORE_ASSERT(numOutChannels == numChannels);

			choc::SmallVector<float, Audio::DEFAULT_MAX_CHANNELS> sourceChannelAngles;
			sourceChannelAngles.resize(numOutChannels);
			sourceChannelAngles[0] = JPH::ATan2(leftEdge.GetX(), -leftEdge.GetZ());
			sourceChannelAngles[1] = JPH::ATan2(rightEdge.GetX(), -rightEdge.GetZ());

			/*std::generate_n(sourceChannelAngles.data(), numChannels, [&, i = 0]() mutable
			{
				return Audio::DSP::VectorAngle(updatedPosition[i++]);
			});*/

			const Audio::Transform& listenerPosition = m_Spatializer->GetListenerPosition();
			const float distance = (listenerPosition.GetTranslation() - entityPosition).Length();

			//? these are just arbitrary for now
			const float arbitraryMinDistance = (rightEdge - leftEdge).Length();
			static constexpr float maxDistance = 10'000.0f;
			static constexpr float rolloff = 0.6f;

			const JPL::AttenuationBaseModel inverseAttenuation = [arbitraryMinDistance]()
			{
				JPL::AttenuationBaseModel attenuation;
				attenuation.Model = JPL::AttenuationModel::Inverse;
				attenuation.Parameters = {
					.MinDistance = arbitraryMinDistance,
					.MaxDistance = maxDistance,
					.Rolloff = rolloff
				};
				return attenuation;
			}();

			const float distanceAttenuation = inverseAttenuation.Evaluate(distance);

			panner->SetAzimuth(sourceChannelAngles);
			panner->SetMasterVolume(distanceAttenuation);
#endif
		}
	}
#endif

    void SourceManager::SetMasterReverbSendForSource(uint32_t sourceID, float sendLevel)
    {
        // TODO: Temp. In the future move this to Effects interface

        auto& engine = MiniAudioEngine::Get();
        //auto* reverbNode = engine.GetMasterReverb()->GetNode();

        auto* sound = dynamic_cast<Sound*>(engine.m_SoundSources.at(sourceID));
        
        // TODO: SoundGraph Sounds not going to use master reverb for now.
        if (!sound)
            return;

        // Set send level to the Master Reverb
        sound->m_ReverbSend->SetSendLevel(sendLevel);
    }

    void SourceManager::SetMasterReverbSendForSource(SoundObject* source, float sendLevel)
    {
        SetMasterReverbSendForSource(source->GetSourceID(), sendLevel);
    }

    float SourceManager::GetMasterReverbSendForSource(SoundObject* source)
    {
        auto& engine = MiniAudioEngine::Get();

        auto* sound = dynamic_cast<Sound*>(source);

        // TODO: SoundGraph Sounds not going to use master reverb for now.
        if (!sound)
            return -1.0f;


        return sound->m_ReverbSend->GetSendLevel();
    }

	bool Audio::SendValuesUpdate::NeedUpdate(const JPH::Array<Audio::AuxSendValue>& newValues) const
	{
		if (Values.size() != newValues.size())
			return true;

		for (uint32_t i = 0; i < Values.size(); ++i)
		{
			if (newValues[i] != Values[i])
				return true;
		}

		return false;
	}

	bool Audio::SendValuesUpdate::NeedUpdate(const std::span<const Audio::AuxFade>& fades) const
	{
		if (Values.size() != fades.size())
			return true;

		for (uint32_t i = 0; i < Values.size(); ++i)
		{
			if (fades[i] != Values[i])
				return true;
		}

		return false;
	}

} // namespace Hazel
