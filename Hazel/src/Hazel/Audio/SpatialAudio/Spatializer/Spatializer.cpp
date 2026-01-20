#include <hzpch.h>
#include "Spatializer.h"

#include "Hazel/Audio/SampleBufferOperations.h"
#include "Hazel/Audio/Types.h"

#include "Hazel/Debug/Profiler.h"

#include <JPLSpatial/Math/Vec3Traits.h>
#include <JPLSpatial/SpatialManager.h>

#include <memory_resource>

namespace Hazel::Audio::DSP
{
	//==============================================================================
	// JPLSpatial setup

	// SpatialManager struct declared in the header, defined here.
	// This lets us avoid including header-heavy JPLSpatial in Spatializer.h
	struct SpatialManager : public JPL::Spatial::SpatialManager<Vec3>{};

	// We avoid default std pmr resource because it uses default new/delete resource,
	// which would call into Hazel's global allocator, which would destroy JPLSpatial's performance.
	JPL::PmrMallocResource gJPLMallocResource;

#ifndef HZ_DIST
	// Tracking global memory usage by JPLSpatial if not Dist build
	JPL::CountingResource gJPLMemoryCounter{ &gJPLMallocResource };
	std::pmr::memory_resource* gJPLSpatialMemoryResource = &gJPLMemoryCounter;
	
	struct Spatializer::ScopedMemUsageUpdater
	{
		ScopedMemUsageUpdater(Spatializer& spatializer) : m_Spatializer(spatializer) {}
		~ScopedMemUsageUpdater() { m_Spatializer.m_MemoryUsage = gJPLMemoryCounter.InUse; }
		
		Spatializer& m_Spatializer;
	};

#define HZ_SA_UPDATE_MEM_USAGE_ON_EXIT ScopedMemUsageUpdater _hzAudioSpatialzierScopedMemUpdater(*this)

#else
	std::pmr::memory_resource* gJPLSpatialMemoryResource = &gJPLMallocResource;

#define HZ_SA_UPDATE_MEM_USAGE_ON_EXIT
#endif

	//==============================================================================
	//using ChannelGains = JPL::StandartChannelGains;
	using ChannelGains = choc::SmallVector<float, 2>;

	// Thread-safe object to update channel gains from non-realtime thread and read from realtime thread.
	using RealtimeGains = farbot::RealtimeObject<choc::SmallVector<ChannelGains, 2>, farbot::RealtimeObjectOptions::nonRealtimeMutatable>;
	using RealtimeGainsWrite = RealtimeGains::ScopedAccess<farbot::ThreadType::nonRealtime>;
	using RealtimeGainsRead = RealtimeGains::ScopedAccess<farbot::ThreadType::realtime>;


	//==============================================================================
	struct spatializer_node
	{
		ma_node_base base;
		ma_engine_node* targetEngineNode = nullptr;

		// This accessed from audio callback to set Miniaudio's spatializer doppler pitch
		std::atomic<float> DopplerPitch;

		JPL::ChannelMap TargetChannelMap;
		RealtimeGains ModifiedGains;
		choc::SmallVector<ChannelGains, 2> OldGains;
		choc::SmallVector<ChannelGains, 2> NewGains;

		AtomicFlag fDirty;

		void Process(JPL::ProcessCallbackData& processBlock);
		static constexpr int FLAGS = 0;
	};

	//==============================================================================
	struct Spatializer::Source
	{
		// Static data
		//------------
		uint32_t SourceID;						// ID of the sound source this Source is associated to
		JPL::Spatial::SourceId JPLSourceHandle;	// Handle for the internal JPL Spatial source

		bool bInitialPositionSet = false;

		JPL::TBaseNode<spatializer_node> SpatializerNode;

		JPL::AttenuationCurveRef BaseAttenuationCurve;

		// Dynamic data
		//-------------
		// TODO: handle angle attenuation gain with JPL curves
		float AngleAttenuationOuterGain;

		std::optional<float> DopplerFactor;
		Vec3 Velocity = Vec3(0, 0, 0);   // For doppler pitch calculation.

		bool IsInitialized() const { return SpatializerNode; }
	};
	
	//==============================================================================
	// TODO: remove old models from Hazel namespace
	static JPL::AttenuationModel OldAttenuationModelToNew(AttenuationModel oldModel)
	{
		switch (oldModel)
		{
			case Hazel::AttenuationModel::None:			return JPL::AttenuationModel::None;
			case Hazel::AttenuationModel::Inverse:		return JPL::AttenuationModel::Inverse;
			case Hazel::AttenuationModel::Linear:		return JPL::AttenuationModel::Linear;
			case Hazel::AttenuationModel::Exponential:	return JPL::AttenuationModel::Exponential;
			default:
				return JPL::AttenuationModel::None;
		}
	}

	//==============================================================================
	void spatializer_node::Process(JPL::ProcessCallbackData& processBlock)
	{
		// Audio Buffer data
		const auto inputBuffer = processBlock.GetInputBuffer(0);
		const auto outputBufferSpatialized = processBlock.GetOutputBuffer(0);
		const auto outputBufferNonSpatialized = processBlock.GetOutputBuffer(1);

		const float* ppFramesIn = inputBuffer.data.data;
		float* pFramesOutSpatialized = outputBufferSpatialized.data.data;
		const uint32_t frameCount = processBlock.GetInputFrameCount();

		// Assuming these two are the same!
		const uint32_t numImputChannels = inputBuffer.getNumChannels();
		const uint32_t numOutputChannels = outputBufferSpatialized.getNumChannels();

		// Retrieve updated panning gain values

		if (fDirty.CheckAndResetIfDirty())
		{
			RealtimeGainsRead modifiedGains(ModifiedGains);
			const auto& gains = *modifiedGains;
			// Set new gains as targets to ramp to
			for (uint32_t i = 0; i < gains.size(); ++i)
			{
				std::memcpy(NewGains[i].data(), gains[i].data(), sizeof(float) * numImputChannels);
			}

			// Letting miniaudio handle pitch shifting
			targetEngineNode->spatializer.dopplerPitch = DopplerPitch;
		}

		// Silence output buffer before mixing into it
		processBlock.FillOutputBusWithSilence(0);
		
		// TODO: handle LFE (?) - we can either copy it as it, or do something clever

		// Apply panning gains to the output
		// Push data from all input channels to all output channels applying channel gains
		for (uint32_t iChannelIn = 0; iChannelIn < numImputChannels; ++iChannelIn)
		{
			auto& channelGroupOldGains = OldGains[iChannelIn];
			const auto& channelGroupNewGains = NewGains[iChannelIn];

			for (uint32_t iChannelOut = 0; iChannelOut < numOutputChannels; ++iChannelOut)
			{
				const float startGain = channelGroupOldGains[iChannelOut];
				const float endGain = channelGroupNewGains[iChannelOut];

				// TODO: this is uggly
				SampleBufferOperations::AddAndApplyGainRamp(
					pFramesOutSpatialized,
					ppFramesIn,
					iChannelOut,
					iChannelIn,
					numOutputChannels,
					numImputChannels,
					frameCount,
					startGain,
					endGain);

				channelGroupOldGains[iChannelOut] = endGain;
			}
		}
	}

	//==============================================================================
	Spatializer::Spatializer() = default;
	Spatializer::~Spatializer()
	{
		Uninitialize();
	}

	bool Spatializer::Initialize()
	{
		HZ_SA_UPDATE_MEM_USAGE_ON_EXIT;

		// Set default memory resource for JPLSpatial to use
		JPL::gDefaultMemoryResource = gJPLSpatialMemoryResource;

		m_JPLSpatial = CreateScope<SpatialManager>();

		// We can get this from some confing if necessary
		static constexpr auto targetChannelMapsToInitialize = {
			JPL::ChannelMask::Stereo,
			JPL::ChannelMask::Quad,
			JPL::ChannelMask::Surround_5_1,
			JPL::ChannelMask::Surround_7_1
		};

		// Preinitialize pannes for some default target channel maps
		for (uint32_t channelMask : targetChannelMapsToInitialize)
			m_JPLSpatial->GetPanningService().CreatePannerFor(JPL::ChannelMap::FromChannelMask(channelMask));

		// This can also be retrieved from some config
		static constexpr auto sourceChannelMapsToInitialize = {
				JPL::ChannelMask::Mono,
				JPL::ChannelMask::Stereo,
				JPL::ChannelMask::Quad,
		};

		// Preinitialize panning data for some common source channel maps
		for (uint32_t sourceChannelMask : sourceChannelMapsToInitialize)
		{
			for (uint32_t targetChannelMask : targetChannelMapsToInitialize)
			{
				const JPL::SourceLayoutKey key{
					JPL::ChannelMap::FromChannelMask(sourceChannelMask),
					JPL::ChannelMap::FromChannelMask(targetChannelMask),
				};
				m_JPLSpatial->GetPanningService().CreatePanningDataFor(key);
			}
		}

		return true;
	}

	void Spatializer::Uninitialize()
	{
		HZ_SA_UPDATE_MEM_USAGE_ON_EXIT;

		while (!m_Sources.empty())
		{
			auto it = m_Sources.begin();
			if (!ReleaseSource(it->first))
			{
				HZ_CORE_ASSERT(false, "Failed to uninitialize Spatializer Source while uninitializing Spatializer! Source ID: {0}", it->first);
				break;
			}
		}
		m_JPLSpatial.reset();
	}

	bool Spatializer::InitSource(
		uint32_t sourceID,
		JPL::NodeIO& insertionPoint,
		ma_engine_node* engineNode /* for doppler pitch */,
		const Ref<SpatializationConfig>& config)
	{
		if (!m_JPLSpatial)
			return false;

		HZ_SA_UPDATE_MEM_USAGE_ON_EXIT;

		HZ_CORE_ASSERT(m_Sources.find(sourceID) == m_Sources.end());
		
		// Create new Source object
		const auto& [it, success] = m_Sources.emplace(sourceID, Source());
		auto& source = it->second;

		// TODO: miniaudio makes all (or just mono?) ma_sound nodes stereo, can we bypass that?
		//const uint32_t sourceChannels = engineNode->resampler.config.channels;
		const uint32_t sourceNodeChannels = insertionPoint.Output.GetNumChannels();
		const uint32_t sourceTargetChannels = insertionPoint.Input.GetNumChannels();

		// Base Node
		{
			// TODO: Initialize 2 busses, 1st for spatialized outpup, 2nd for non-spatialized output
			const bool initialized = source.SpatializerNode.Init(JPL::NodeLayout()
																	.WithInputs(sourceNodeChannels)
																	.WithOutputs(sourceTargetChannels), false);

			if (!HZ_CORE_ENSURE(initialized, "Failed to initialize spatializer node."))
			{
				ReleaseSource(sourceID);
				return false;
			}

			source.SpatializerNode->targetEngineNode = engineNode;
			source.SpatializerNode->TargetChannelMap = JPL::ChannelMap::FromNumChannels(sourceTargetChannels);
		}
		
		// Initialzie panning gains
		{
			{
				RealtimeGainsWrite gains(source.SpatializerNode->ModifiedGains);
				gains->resize(sourceNodeChannels);
				for (auto& channelGains : *gains)
				{
					channelGains.resize(sourceTargetChannels);
					std::ranges::fill(channelGains, 0.0f);
				}
			}
			source.SpatializerNode->OldGains.resize(sourceNodeChannels);
			source.SpatializerNode->NewGains.resize(sourceNodeChannels);
			for (auto& gains : source.SpatializerNode->OldGains)
			{
				gains.resize(sourceTargetChannels);
				std::ranges::fill(gains, 0.0f);
			}
			for (auto& gains : source.SpatializerNode->NewGains)
			{
				gains.resize(sourceTargetChannels);
				std::ranges::fill(gains, 0.0f);
			}
		}

		// Initialize JPL Spatial source
		{
			auto attenuationCurve = std::make_shared<JPL::AttenuationBaseModel>();
			attenuationCurve->Model = OldAttenuationModelToNew(config->AttenuationMod);
			attenuationCurve->Parameters = {
				.MinDistance = config->MinDistance,
				.MaxDistance = config->MaxDistance,
				.Rolloff = config->Rolloff,
			};

			const JPL::Spatial::SourceInitParameters parameters{
				.NumChannels = sourceNodeChannels,
				.NumTargetChannels = sourceTargetChannels,
				.PanParameters =
				{
					.Focus = config->Focus,
					.Spread = config->Spread
				},
				.ObjectSize = config->SpreadFromSourceSize ? config->SourceSize : std::optional<float>(),
				.DistanceAttenuationCurve = attenuationCurve,
				.AttenuationCone =
				{
					.InnerAngle = config->ConeInnerAngleInRadians,
					.OuterAngle = config->ConeOuterAngleInRadians
				}
			};

			const JPL::Spatial::SourceId sourceHandle = m_JPLSpatial->CreateSource(parameters);
			if (sourceHandle.IsValid())
			{
				source.JPLSourceHandle = sourceHandle;
				source.BaseAttenuationCurve = attenuationCurve;
				source.DopplerFactor = config->DopplerFactor > 0.0f ? config->DopplerFactor : std::optional<float>();
				source.AngleAttenuationOuterGain = config->ConeOuterGain;
			}

			if (!HZ_CORE_ENSURE(source.JPLSourceHandle.IsValid(), "Failed to initialize JPL Spatial source."))
			{
				ReleaseSource(sourceID);
				return false;
			}
		}

		// Routing
		{
			// Attach spatializer output to the same destination as the node it's connecting to
			bool attached = source.SpatializerNode.OutputBus(0).AttachTo(insertionPoint.Input);
			if (!HZ_CORE_ENSURE(attached, "Node attach failed"))
			{
				ReleaseSource(sourceID);
				return false;
			}

			// Attach passed in node to spatializer
			attached = insertionPoint.Output.AttachTo(source.SpatializerNode.InputBus(0));
			if (!HZ_CORE_ENSURE(attached, "Node attach failed"))
			{
				ReleaseSource(sourceID);
				return false;
			}
		}

		return true;
	}

	bool Spatializer::ReleaseSource(uint32_t sourceID)
	{
		if (!m_JPLSpatial)
			return false;

		HZ_SA_UPDATE_MEM_USAGE_ON_EXIT;

		auto sIt = m_Sources.find(sourceID);
		if (sIt == m_Sources.end())
		{
			//? Disabled the error massage to prevent the spam. Neen to not update position on audio objects with disabled spatializer.
			//HZ_CORE_ERROR_TAG("Sound Spatializer", "Invalid sourceID {}.", sourceID);
			return false;
		}

		Source& source = sIt->second;

		if (source.SpatializerNode)
		{
			source.SpatializerNode.StopNode();

			// Reattach input to output
#if 0	//? proabaly no need to reattach, since this attachment is going to be reinitialized when the source is initialized
			//? unsafe access
			auto* output = static_cast<ma_node_base*>(source.SpatializerNode->base.pOutputBuses->pInputNode);
			auto* input = source.SpatializerNode->targetEngineNode;

			const bool result = JPL::Traits::OutputBusIndex(0).Of(input).AttachTo(JPL::Traits::InputBusIndex(0).Of(output));
			HZ_CORE_ASSERT(result, "Failed to reattach nodes when releasing spatialzier node.");
#endif		
			// Uninitialize miniaudio nodes
			source.SpatializerNode.reset();
		}

		m_JPLSpatial->DeleteSource(source.JPLSourceHandle);
		
		source.bInitialPositionSet = false;
		
		m_Sources.erase(sourceID);

		return true;
	}

	void Spatializer::UpdateSourcePosition(uint32_t sourceID, const Audio::Transform& transform, Vec3 velocity /*= Vec3(0, 0, 0)*/)
	{
		if (!m_JPLSpatial)
			return;

		HZ_SA_UPDATE_MEM_USAGE_ON_EXIT;

		auto sIt = m_Sources.find(sourceID);
		if (sIt == m_Sources.end())
		{
			//? For now this is going to be firing for all of the entities with disabled spatialization.
			//? Disabled the error massage to prevent the spam. Neen to not update position on audio objects with disabled spatializer.
			//HZ_CORE_ERROR_TAG("Sound Spatializer", "UpdateSourcePosition() Invalid sourceID {}.", sourceID);
			return;
		}

		Source& source = sIt->second;

		if (!HZ_CORE_ENSURE(source.IsInitialized()))
		{
			return;
		}
		
		m_JPLSpatial->SetSourcePosition(source.JPLSourceHandle, transform);

		source.Velocity = velocity;

		if (source.DopplerFactor)
		{
			source.SpatializerNode->DopplerPitch = ProcessDopplerPitch(
				m_DefaultListenerTransform.Location - transform.Location,
				velocity,
				m_DefaultListenerVelocity,
				SPEED_OF_SOUND,
				*source.DopplerFactor);
		}
		else
		{
			source.SpatializerNode->DopplerPitch = 1.0f;
		}
	}

	void Spatializer::UpdateListener(const Audio::Transform& transform, Vec3 velocity /*= Vec3(0, 0, 0)*/)
	{
		if (!m_JPLSpatial)
			return;

		HZ_SA_UPDATE_MEM_USAGE_ON_EXIT;

		m_JPLSpatial->SetListenerPosition(m_JPLSpatial->GetDefaultListener(), transform);
		
		// We may be out of sync between velocity and position,
		// since we cache m_DefaultListenerPosition on UpdateSpatialAudio,
		// but that's not a big deal.
		m_DefaultListenerVelocity = velocity;
	}

	const Audio::Transform& Spatializer::GetListenerPosition() const
	{
		return m_DefaultListenerTransform;
	}

	void Spatializer::UpdateSpatialAudio()
	{
		if (!m_JPLSpatial)
			return;

		HZ_PROFILE_FUNC();

		HZ_SA_UPDATE_MEM_USAGE_ON_EXIT;

		{
			HZ_PROFILE_SCOPE_DYNAMIC("JPL::Spatial::AdvanceSimulation");

			// Process submitted changes to source and listener positions
			// TODO: we may want to move this up the abstraction and keep Hazel::Spatializer
			//		only for  spatialzied sources
			m_JPLSpatial->AdvanceSimulation();
		}

		// Update gains for sources

		const auto& lastUpdatedSources = m_JPLSpatial->GetLastUpdatedSource();

		for (const auto& sourceConst : m_Sources.values())
		{
			if (std::ranges::find(lastUpdatedSources, sourceConst.JPLSourceHandle) == std::ranges::end(lastUpdatedSources))
				continue;

			// This is dirty, but okay, as long as we promise to not modify m_Sources.values() container
			// (maybe in the future JPL::FlatMap can provide non-const iterators for values)
			Source& source = const_cast<Source&>(sourceConst);

			auto& spatializerNode = source.SpatializerNode;

			const auto newGains = m_JPLSpatial->GetChannelGains(source.JPLSourceHandle, spatializerNode->TargetChannelMap);

			if (!newGains.data())
				continue;
			
			const auto numValidGains = source.SpatializerNode->TargetChannelMap.GetNumChannels();

			// TODO: for now we only support distance based gain attenuation, no user defined bindings
			const float distanceAttenuation = m_JPLSpatial->GetDistanceAttenuation(source.JPLSourceHandle, source.BaseAttenuationCurve);
			const float coneAttenuationFactor = m_JPLSpatial->GetConeAttenuation(source.JPLSourceHandle);
			// TODO: handle angle attenuation gain with JPL curves
			const float coneAttenuation = Lerp(1.0f, source.AngleAttenuationOuterGain, coneAttenuationFactor);

			// TODO: make this cone and distance attenuation based on user defined bindings.
			//		E.g. user may want to use the attenuation factors for LPF, instead of gain
			const float directPathAttenuation = distanceAttenuation * coneAttenuation;

			{
				RealtimeGainsWrite gainsPtr(spatializerNode->ModifiedGains);
				auto& gains = *gainsPtr;

				for (uint32_t i = 0; i < newGains.size(); ++i)
				{
					std::ranges::copy_n(newGains[i].begin(), numValidGains, gains[i].begin());

					// Apply gain attenuation
					for (float& gain : gains[i])
						gain *= directPathAttenuation;
				}
			}

			// Now that the initial gain values have been set, we can start the audio callback
			if (!source.bInitialPositionSet)
			{
				for (uint32_t i = 0; i < newGains.size(); ++i)
				{
					std::copy_n(newGains[i].data(), numValidGains, source.SpatializerNode->OldGains[i].data());
					std::copy_n(newGains[i].data(), numValidGains, source.SpatializerNode->NewGains[i].data());
				}

				source.SpatializerNode.StartNode();
				source.bInitialPositionSet = true;
			}

			source.SpatializerNode->fDirty.SetDirty();
		}

		// Update cached listener position
		if (const auto position = m_JPLSpatial->GetListenerPosition(m_JPLSpatial->GetDefaultListener()))
		{
			m_DefaultListenerTransform = *position;
		}
	}

	std::size_t Spatializer::GetMemoryUsage() const
	{
#ifndef HZ_DIST
		return m_MemoryUsage;
#else
		return 0;
#endif
	}

#if 0
    using ChannelGains = std::array<float, Audio::DEFAULT_MAX_CHANNELS>;


	inline JPH::Vec3 ToJolt(const glm::vec3& vec)
	{
		return JPH::Vec3::sLoadFloat3Unsafe(*reinterpret_cast<const JPH::Float3*>(glm::value_ptr(vec)));
	}
		
	inline glm::vec3 FromJolt(const JPH::Vec3& vec)
	{
		return  glm::make_vec3(vec.mF32);
	};


    //==============================================================================
    /// UPDATE  PARAMETERS AFTER A POSITION CHANGE

    void Spatializer::UpdatePositionalData(Source& source, const ma_spatializer_listener* listener)
    {
        auto* pEngineNode = source.SpatializerNode->targetEngineNode;
        const float distance = source.Distance;
        const JPH::Vec3& positionRelative = source.PositionRelative;   // Source to listener position
        const JPH::Vec3& position = source.Transform.Position;         // Source absolute position
        const JPH::Vec3& relativeDir = source.RelativeDir;             // Source to listener direction
        const JPH::Vec3 velocity = source.Velocity;

        // TODO: rewrite this to use my listener, instead of ma_listener
        
        //const int channels = node->channels;

        //===== Distance Attenuation ======

        float gainAttenuation = ProcessDistanceAttenuation(source.SpatializationConfig->AttenuationMod,
                                                           source.Distance,
                                                           source.SpatializationConfig->MinDistance,
                                                           source.SpatializationConfig->MaxDistance,
                                                           source.SpatializationConfig->Rolloff);

        // Store value to be used elsewehere
        source.DistanceAttenuationFactor = gainAttenuation;

        // TODO: expose Cone Angle and Distance based attenuation factors separately to use with filters and user parameters

        //===== Cone Angle Attenuation ======

        // TODO: rewrite this to use stored relativeTransform matrix
        if (distance > 0)
        {
            float angleAttenuation = 1.0f;

            // Source anglular gain.
            angleAttenuation *= ProcessAngularAttenuation(JPH::Vec3(0.0f, 0.0f, -1.0f), relativeDir, source.SpatializationConfig->ConeInnerAngleInRadians,
                                                                                                     source.SpatializationConfig->ConeOuterAngleInRadians,
                                                                                                     source.SpatializationConfig->ConeOuterGain);
            
            /** Listener angular gain, to reduce the volume of sounds that are position behind the listener.
                  On default settings, this will have no effect.
              */
            if (listener != nullptr && listener->config.coneInnerAngleInRadians < 6.283185f)
            {
                JPH::Vec3 listenerDirection;
                float listenerInnerAngle;
                float listenerOuterAngle;
                float listenerOuterGain;

                if (listener->config.handedness == ma_handedness_right)
                {
                    listenerDirection = JPH::Vec3(0, 0, -1);
                }
                else
                {
                    listenerDirection = JPH::Vec3(0, 0, +1);
                }

                listenerInnerAngle = listener->config.coneInnerAngleInRadians;
                listenerOuterAngle = listener->config.coneOuterAngleInRadians;
                listenerOuterGain = listener->config.coneOuterGain;

                angleAttenuation *= ProcessAngularAttenuation(listenerDirection, positionRelative.Normalized(), listenerInnerAngle, listenerOuterAngle, listenerOuterGain);

                //HZ_CORE_TRACE_TAG("Sound Spatializer", "Angle Attenuation: {}", angleAttenuation);
            }

            gainAttenuation *= angleAttenuation;

            // Store value to be used elsewehere
            source.AngleAttenuationFactor = angleAttenuation;
        }
        else
        {
            /* The sound is right on top of the listener. Don't do any angular attenuation. */
        }

        // TODO: make this affect where the curve starts and where it hits 0.0f instead of just clamping the multiplier
        gainAttenuation = std::clamp(gainAttenuation, source.SpatializationConfig->MinGain, source.SpatializationConfig->MaxGain);

        //HZ_CORE_TRACE_TAG("Sound Spatializer", "Gain attenuation: {}", gainAttenuation);

        JPH::Vec3 listenerVel = JPH::Vec3::sZero();
        if (listener)
        {
			const auto v = ma_spatializer_listener_get_velocity(listener);
            listenerVel = JPH::Vec3(v.x, v.y, v.z);
        }


        //===== Doppler Effect ======

        /*
            Pitch shifting applied externally by Miniaudio. Note that we need to negate the relative positionRelative here
            because the doppler calculation needs to be source-to-listener, but ours is listener-to-
            source.
         */

        if (source.SpatializationConfig->DopplerFactor > 0.0f)
        {
            if (listener != nullptr)
            {
				const auto p = ma_spatializer_listener_get_position(listener);
                JPH::Vec3 lp(p.x, p.y, p.z);

                source.SpatializerNode->DopplerPitch = ProcessDopplerPitch(lp - position, velocity, listenerVel, SPEED_OF_SOUND, source.SpatializationConfig->DopplerFactor);

                //? A bit of a hack to let Miniaudio know that we need to update pitch and handle all of the resapling boilerplate
				// TODO: this is an unsafe access, this value is read from miniaudio audio render thread
                pEngineNode->spatializer.dopplerPitch = source.SpatializerNode->DopplerPitch;
            }
        }
        else
        {
            source.SpatializerNode->DopplerPitch = 1.0f;
        }
    }
#endif
} // namespace Hazel::Audio::DSP
