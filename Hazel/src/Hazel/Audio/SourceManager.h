#pragma once

#include "Sound.h"
#include "ResourceManager.h"
#include "DSP/Components/Effect.h"
#include "AuxBus.h"

#include <queue>

namespace Hazel
{
    class MiniAudioEngine;
    class SoundGraphCache;

	class LateReverbEffect;

    namespace Audio::DSP
    {
        class Spatializer;
    }

	namespace Audio
	{
		using BusID = uint32_t;
		using Bus = DSP::EffectBus;

		struct ReflectionPathData;
		struct ReverbParameters;

		struct SendValuesUpdate
		{
			choc::SmallVector<Audio::AuxSendValue, 4> Values;
			bool NeedUpdate(const JPH::Array<Audio::AuxSendValue>& fades) const;
			bool NeedUpdate(const std::span<const Audio::AuxFade>& fades) const;
		};

		// Spatial volume positional data
		struct VolumePositionData
		{
			JPH::Vec3 EntityPosition;
			JPH::Vec3 LeftEdge;
			JPH::Vec3 RightEdge;
		};
	}

    /* ===========================================================
        Sound Source Manager
    
        Handles lifetime of sound sources, source parameter changes
        Building and updating effect chains
        -----------------------------------------------------------
    */
    class SourceManager
    {
    public:
        SourceManager(MiniAudioEngine& audioEngine, Audio::ResourceManager& resourceManager);
        ~SourceManager();

        void Initialize();
        void UninitializeEffects();

        bool InitializeSource(uint32_t sourceID, const Ref<SoundConfig>& sourceConfig);
        void ReleaseSource(uint32_t sourceID);

        bool GetFreeSourceId(int& sourceIdOut);

		using ReflectionsBusesMapEntry = std::pair<const Audio::BusID, std::unique_ptr<Audio::Bus>>;
		using ReflectionsBusesMap = std::unordered_map<UUID, ReflectionsBusesMapEntry>;

		void CreteReflectionsBus(UUID entityID);
		ReflectionsBusesMapEntry& GetOrCreteReflectionsBus(UUID entityID);
		void ReleaseReflectionsBus(UUID entityID);
#if HZ_HAS_SPATIAL_AUDIO
		void UpdateReflectionBus(UUID entityID, JPH::Array<Audio::ReflectionPathData>& reflections);


		void CreateRoomVerb(UUID roomEntityID, const Audio::ReverbParameters& reverbParameters);
		void DeleteRoomVerb(UUID roomEntityID);
		std::shared_ptr<Audio::DSP::Reverb> GetRoomVerb(UUID entityID) const;

		// Called to update dynamic fade controls for reverb sends of a sound source.
		// Should be called when position of the sound source or relevant reverb volume changes.
		bool UpdateLateReverbs(UUID entityID, const JPH::Array<Audio::AuxSendData>& reverbSends);

		// Set Reverb Send values.
		bool SetReverbSends(UUID entityID, JPH::Array<Audio::AuxSendValue>&& reverbSends);

		void UpdateFades(Timestep ts);
#endif // HZ_HAS_SPATIAL_AUDIO

		// Release resources assiciated with entity
		void ReleaseResources(UUID entityID);
		// Reset all fading sends. Should be called when scene playback is stopped.
		void ResetEnvironmentalSends();

#if HZ_HAS_SPATIAL_AUDIO
		void UpdateReverbVolumePositions(const std::unordered_map<UUID, Audio::VolumePositionData>& updatedPositions);
#endif

		const ReflectionsBusesMap& GetReflectionBuses() const { return m_ReflectionsBuses; }

        static void SetMasterReverbSendForSource(uint32_t sourceID, float sendLevel);
        static void SetMasterReverbSendForSource(SoundObject* source, float sendLevel);
        static float GetMasterReverbSendForSource(SoundObject* source);

		Audio::DSP::Spatializer* GetSpatializer() { return m_Spatializer.get(); }
		const Audio::DSP::Spatializer* GetSpatializer() const { return m_Spatializer.get(); }

    private:
        static void AllocationCallback(uint64_t size);
        static void DeallocationCallback(uint64_t size);

	public:
		Delegate<void(UUID entityID, const Audio::SendValuesUpdate& newSends)> onReverbSendsChagned;

    private:
        friend class MiniAudioEngine;
        MiniAudioEngine& m_AudioEngine;
		Audio::ResourceManager& m_ResourceManager;

        std::queue<int> m_FreeSourcIDs;

        Scope<Audio::DSP::Spatializer> m_Spatializer = nullptr;
        Scope<SoundGraphCache> m_SoundGraphCache {nullptr}; // TODO: reaplace this with RuntimeCache which can hold graphs in memory

		ReflectionsBusesMap m_ReflectionsBuses;
		Audio::BusID m_BusID{ 32 }; // TODO: for now we assume we have max 32 regular sources and our BusIDs can start from 32

#if HZ_HAS_SPATIAL_AUDIO
		// TODO: Aux Buses instead of direct reverbs
		std::unordered_map<UUID, std::shared_ptr<LateReverbEffect>> m_RoomVerbs;
#endif

		std::unordered_map<UUID, Audio::SendValuesUpdate> m_CurrentReverbSendValues;
		std::unordered_map<UUID, choc::SmallVector<Audio::AuxFade, 4>> m_ActiveReverbFades;

    public:
        template<typename T>
        class Allocator : public std::allocator<T>
        {
        private:
            using Base = std::allocator<T>;
            using Pointer = typename std::allocator_traits<Base>::pointer;
            using SizeType = typename std::allocator_traits<Base>::size_type;

        public:
            Allocator() = default;

            template<typename U>
            Allocator(const Allocator<U>& other)
                : Base(other) {}

            template<typename U>
            struct rebind { using other = Allocator<U>; };

            Pointer allocate(SizeType n)
            {
                AllocationCallback(n * sizeof(T));
                return Base::allocate(n);
            }

            void deallocate(Pointer p, SizeType n)
            {
                DeallocationCallback(n * sizeof(T));
                Base::deallocate(p, n);
            }
        };
    };

} // namespace Hazel
