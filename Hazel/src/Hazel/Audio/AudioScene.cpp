#include "hzpch.h"
#include "AudioScene.h"

#if HZ_HAS_SPATIAL_AUDIO
#include "Hazel/Audio/SpatialAudio/SpatialAudioManager.h"  
#endif // HZ_HAS_SPATIAL_AUDIO
#include "Hazel/Audio/AudioEngine.h"


#include "Hazel/Scene/Scene.h"
#include "Hazel/Physics/PhysicsScene.h"
#include "Hazel/Physics/JoltPhysics/JoltUtils.h"
#include "Hazel/Debug/Profiler.h"

namespace Hazel
{
	namespace Utils
	{
		// ..this can be moved outside of this .cpp, if needed.
		Audio::Transform GetAudioTransform(const TransformComponent& transformComponent)
		{
#if HZ_AUIDO_VEC3_TYPE == HZ_AUIDO_VEC3_TYPE_GLM
			const glm::vec3 location = transformComponent.Translation;

			const auto rotation = glm::normalize(transformComponent.GetRotation());
			glm::vec3 up = glm::rotate(rotation, glm::vec3(0.0f, 1.0f, 0.0f));
			glm::vec3 forward = glm::rotate(rotation, glm::vec3(0.0f, 0.0f, -1.0f));

#elif HZ_AUIDO_VEC3_TYPE == HZ_AUIDO_VEC3_TYPE_JOLT
			JPH::Vec3 location = JoltUtils::ToJoltVector(transformComponent.Translation));
			
			const auto rotation = JoltUtils::ToJoltQuat(glm::normalize(transformComponent.GetRotation()));
			JPH::Vec3 up = rotation * JPH::Vec3(0.0f, 1.0f, 0.0f);
			JPH::Vec3 forward = rotation * JPH::Vec3(0.0f, 0.0f, -1.0f);
#else
#error "HZ_AUIDO_VEC3_TYPE results to unknown Vec3 type. Should be set to glm or Jolt."
#endif

			return Audio::Transform{
				.Location = location,
				.Orientation {
					.Up = up,
					.Forward = forward
				}
			};
		}
	} // namespace Utils

	// TODO: map of data per scene (currently multiple scenes not supported by Hazel?)
	static Audio::SceneGameThreadData s_SceneData;

	Audio::SceneGameThreadData& AudioSceneSubsystem::GetGameThreadData(Scene& /*scene*/)
	{
		// TODO: scene to data map
		return s_SceneData;
	}

	void AudioSceneSubsystem::OnSceneStart(Scene& scene)
	{
		s_SceneData.SceneCurrentFrame = 0;


		{	//--- Make sure we have an audio listener ---
			//===========================================

			// If no audio listeners were added by the user, create one on the main camera

			// TODO: make a user option to automatically set active listener to the main camera vs override

			// Main Camera should have listener component in case of fallback
			Entity mainCam = scene.GetMainCameraEntity();
			Entity listener;

			auto view = scene.GetAllEntitiesWith<AudioListenerComponent>();
			bool listenerFound = !view.empty();

			if (mainCam != Entity{})
			{
				if (!mainCam.HasComponent<AudioListenerComponent>())
					mainCam.AddComponent<AudioListenerComponent>();
			}

			if (listenerFound)
			{
				for (auto entity : view)
				{
					listener = { entity, &scene };
					if (listener.GetComponent<AudioListenerComponent>().Active)
					{
						listenerFound = true;
						break;
					}
					listenerFound = false;
				}
			}

			// If found listener has not been set Active, fallback to using Main Camera
			if (!listenerFound)
				listener = mainCam;

			// Don't update position if we faild to get active listener and Main Camera
			if (listener != Entity{})
			{
				auto& listenerComponent = listener.GetComponent<AudioListenerComponent>();

				// Initialize listener's position
				auto transform = Utils::GetAudioTransform(scene.GetWorldSpaceTransform(listener));
				listenerComponent.CachedTransform = transform;

				MiniAudioEngine::Get().UpdateListenerPosition(transform);
				MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
					listenerComponent.ConeOuterAngleInRadians,
					listenerComponent.ConeOuterGain);
			}
		}

		{	//--- Initialize audio component sound positions ---
			//==================================================

			auto view = scene.GetAllEntitiesWith<AudioComponent>();

			std::vector<SoundSourcePositionUpdate> positionsData;
			std::vector<SoundSourceParametersUpdate> parametersData;
			positionsData.reserve(view.size());
			parametersData.reserve(view.size());

			for (auto entity : view)
			{
				auto& audioComponent = view.get(entity);

				Entity e = { entity, &scene };
				auto transform = Utils::GetAudioTransform(scene.GetWorldSpaceTransform(e));
				audioComponent.CachedTransform = transform;

				// 2. Update parameters of associated sound sources
				parametersData.emplace_back(SoundSourceParametersUpdate{
												.EntityID = e.GetUUID(),
												.VolumeMultiplier = audioComponent.VolumeMultiplier,
												.PitchMultiplier = audioComponent.PitchMultiplier
											});

				// 4. Update velocities of associated sound sources
				Audio::Vec3 velocity = Audio::Vec3(0, 0, 0);

				positionsData.emplace_back(SoundSourcePositionUpdate{
											.EntityID = e.GetUUID(),
											.Transform = transform,
											.Velocity = velocity
										});
			}

			//--- Submit values to AudioEngine to update associated sound sources ---
			//-----------------------------------------------------------------------
			if (!positionsData.empty())
				MiniAudioEngine::Get().SubmitSourcePositionalData(std::move(positionsData));

			if (!parametersData.empty())
				MiniAudioEngine::Get().SubmitSourceParametersData(std::move(parametersData));
		}

		// Now that the scene has initialized, we can start sounds marked to "play on awake"
		// or the sounds that were deserialized in playing state (in the future).
		MiniAudioEngine::OnRuntimeStarting(scene.GetUUID());
	}

	void AudioSceneSubsystem::OnSceneStop(Scene& scene)
	{
		MiniAudioEngine::SetSceneContext(nullptr);
	}

	void AudioSceneSubsystem::SceneUpdate(Timestep ts, Scene& scene, std::optional<TransformComponent>& outListenerTransform)
	{
		auto physicsScene = scene.GetPhysicsScene();

		{	//--- Update Audio Listener ---
			//=============================

			// TODO: should probably store active listener handle somewhere
			//		and subscribe to destroy and created events to update the handle?

			HZ_PROFILE_SCOPE("Scene::OnUpdate - Update Audio Listener");
			auto view = scene.GetAllEntitiesWith<AudioListenerComponent>();
			Entity listener;
			for (auto entity : view)
			{
				Entity e = { entity, &scene };
				auto& listenerComponent = e.GetComponent<AudioListenerComponent>();
				if (listenerComponent.Active)
				{
					listener = e;
					outListenerTransform = scene.GetWorldSpaceTransform(listener);
					auto transform = Utils::GetAudioTransform(*outListenerTransform);

					if (transform == listenerComponent.CachedTransform)
						continue;

					listenerComponent.CachedTransform = transform;

					MiniAudioEngine::Get().UpdateListenerPosition(transform);
					MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
																		 listenerComponent.ConeOuterAngleInRadians,
																		 listenerComponent.ConeOuterGain);

					if (physicsScene)
					{
						auto physicsActor = physicsScene->GetBody(listener);
						if (physicsActor && physicsActor->IsDynamic())
							MiniAudioEngine::Get().UpdateListenerVelocity(physicsActor->GetLinearVelocity());
					}
					break;
				}
			}

			// If listener wasn't found, fallback to using main camera as an active listener
			if (listener == Entity{})
			{
				listener = scene.GetMainCameraEntity();
				if (listener != Entity{})
				{
					bool componentCreated = false;
					// If camera was changed or destroyed during Runtime, it might not have Listener Component (?)
					if (!listener.HasComponent<AudioListenerComponent>())
					{
						listener.AddComponent<AudioListenerComponent>();
						componentCreated = true;
					}

					outListenerTransform = scene.GetWorldSpaceTransform(listener);
					auto transform = Utils::GetAudioTransform(*outListenerTransform);

					auto& listenerComponent = listener.GetComponent<AudioListenerComponent>();
					const bool needUpdate = componentCreated ^ (transform != listenerComponent.CachedTransform);

					if (needUpdate)
					{
						listenerComponent.CachedTransform = transform;

						MiniAudioEngine::Get().UpdateListenerPosition(transform);

						auto& listenerComponent = listener.GetComponent<AudioListenerComponent>();
						MiniAudioEngine::Get().UpdateListenerConeAttenuation(listenerComponent.ConeInnerAngleInRadians,
																			 listenerComponent.ConeOuterAngleInRadians,
																			 listenerComponent.ConeOuterGain);

						if (physicsScene)
						{
							auto physicsActor = physicsScene->GetBody(listener);
							if (physicsActor && physicsActor->IsDynamic())
								MiniAudioEngine::Get().UpdateListenerVelocity(physicsActor->GetLinearVelocity());
						}
					}
				}
			}
			//! If we don't have Main Camera in the scene, nor any user created Listeners,
			//! we won't be able to hear any sound!
			//! Unless there's a way to retrieve the editor's camera,
			//! which is not a part of this runtime scene.

			//? allow updating listener settings at runtime?
			//auto& audioListenerComponent = view.get(entity); 
		}

		{	//--- Update Audio Components ---
			//===============================

			HZ_PROFILE_SCOPE("Scene::OnUpdate - Update Audio Components");

			// 1. We need to handle entities that are no longer used by Audio Engine,
			// mainly the ones that were created for "fire and forge" audio events.
			ClearInactiveEntities(scene);

			auto view = scene.GetAllEntitiesWith<AudioComponent>();

			std::vector<SoundSourcePositionUpdate> positionsData;
			std::vector<SoundSourceParametersUpdate> parametersData;
			positionsData.reserve(view.size());
			parametersData.reserve(view.size());

			for (auto e : view)
			{
				Entity entity = { e, &scene };
				auto& audioComponent = entity.GetComponent<AudioComponent>();

				// 2. Update parameters of associated sound sources
				parametersData.push_back(SoundSourceParametersUpdate{
												.EntityID = entity.GetUUID(),
												.VolumeMultiplier = audioComponent.VolumeMultiplier,
												.PitchMultiplier = audioComponent.PitchMultiplier
											});

				// 3. Update positions of associated sound sources
				auto transform = Utils::GetAudioTransform(scene.GetWorldSpaceTransform(entity));
				if (transform == audioComponent.CachedTransform)
					continue;

				audioComponent.CachedTransform = transform;

				// 4. Update velocities of associated sound sources
				Audio::Vec3 velocity = Audio::Vec3(0, 0, 0);
				if (auto physicsActor = physicsScene->GetBody(entity))
				{
					if (physicsActor->IsDynamic())
						velocity = physicsActor->GetLinearVelocity();
				}

				positionsData.push_back(SoundSourcePositionUpdate{
											.EntityID = entity.GetUUID(),
											.Transform = transform,
											.Velocity = velocity
										});
			}

			//--- Submit values to AudioEngine to update associated sound sources ---
			//-----------------------------------------------------------------------
			if (!positionsData.empty())
				MiniAudioEngine::Get().SubmitSourcePositionalData(std::move(positionsData));

			if (!parametersData.empty())
				MiniAudioEngine::Get().SubmitSourceParametersData(std::move(parametersData));
		}

		++s_SceneData.SceneCurrentFrame;
	}

	void AudioSceneSubsystem::EditorSceneUpdate(Timestep ts, Scene& scene, const EditorCamera& editorCamera)
	{
		// TODO: workaround for Scene not being updated if SceneState is Edit (not Play), need to update audio listener position somewhere
		{
			const Audio::Transform cameraTransform{
				.Location = editorCamera.GetPosition(),
				.Orientation = {
					.Up = editorCamera.GetUpDirection(),
					.Forward = editorCamera.GetForwardDirection(),
				}
			};
			
			MiniAudioEngine::Get().UpdateListenerPosition(cameraTransform);

			//? allow updating listener settings at ruSntime?
			//auto& audioListenerComponent = view.get(entity); 
		}


		{	//--- Update Audio Component (editor scene update) ---
			//====================================================

			// 1st We need to handle entities that are no longer used by Audio Engine,
			// mainly the ones that were created for "fire and forge" audio events.
			ClearInactiveEntities(scene);

			auto view = scene.GetAllEntitiesWith<AudioComponent>();

			std::vector<SoundSourcePositionUpdate> positionsData;
			std::vector<SoundSourceParametersUpdate> parametersData;
			positionsData.reserve(view.size());
			parametersData.reserve(view.size());

			for (auto entity : view)
			{
				Entity e = { entity, &scene };
				auto& audioComponent = e.GetComponent<AudioComponent>();

				// 2. Update parameters of associated sound sources
				parametersData.emplace_back(SoundSourceParametersUpdate{
												.EntityID = e.GetUUID(),
												.VolumeMultiplier = audioComponent.VolumeMultiplier,
												.PitchMultiplier = audioComponent.PitchMultiplier
											});

				// 3. Update positions of associated sound sources
				auto transform = Utils::GetAudioTransform(scene.GetWorldSpaceTransform(e));
				if (transform == audioComponent.CachedTransform)
					continue;

				audioComponent.CachedTransform = transform;

				// 4. Update velocities of associated sound sources
				Audio::Vec3 velocity = Audio::Vec3(0, 0, 0);

				positionsData.emplace_back(SoundSourcePositionUpdate{
												.EntityID = e.GetUUID(),
												.Transform = transform,
												.Velocity = velocity
											});
			}

			//--- Submit values to AudioEngine to update associated sound sources ---
			//-----------------------------------------------------------------------
			if (!positionsData.empty())
				MiniAudioEngine::Get().SubmitSourcePositionalData(std::move(positionsData));

			if (!parametersData.empty())
				MiniAudioEngine::Get().SubmitSourceParametersData(std::move(parametersData));
		}
	}

	bool AudioSceneSubsystem::ForceUpdateSourceData(Scene& scene, UUID entityID)
	{
		SoundSourcePositionUpdate positionsData;
		SoundSourceParametersUpdate parametersData;

		Entity entity = scene.TryGetEntityWithUUID(entityID);
		if (entity == Entity{} || !entity.HasComponent<AudioComponent>())
			return false;

		auto& audioComponent = entity.GetComponent<AudioComponent>();

		// 1. Update parameters of associated sound source
		parametersData = SoundSourceParametersUpdate{
							.EntityID = entityID,
							.VolumeMultiplier = audioComponent.VolumeMultiplier,
							.PitchMultiplier = audioComponent.PitchMultiplier
		};

		// 2. Update position of associated sound source
		audioComponent.CachedTransform = Utils::GetAudioTransform(scene.GetWorldSpaceTransform(entity));

		// 3. Update velocity of associated sound source
		Audio::Vec3 velocity = Audio::Vec3(0, 0, 0);
	{
		auto physicsScene = scene.GetPhysicsScene();
		if (auto physicsActor = physicsScene->GetBody(entity))
		{
			if (physicsActor->IsDynamic())
				velocity = physicsActor->GetLinearVelocity();
		}
	}

	positionsData = SoundSourcePositionUpdate{
						.EntityID = entityID,
						.Transform = audioComponent.CachedTransform,
						.Velocity = velocity
					};

	//--- Submit values to AudioEngine to update associated sound sources ---
	//-----------------------------------------------------------------------
	MiniAudioEngine::Get().SubmitSourcePositionalData({ positionsData });
	MiniAudioEngine::Get().SubmitSourceParametersData({ parametersData });
	
	return true;
}

void AudioSceneSubsystem::OnAudioComponentConstruct(Entity entity, Scene& scene)
{
	//auto entityID = registry.get<IDComponent>(entity).ID;
	//HZ_CORE_ASSERT(m_EntityIDMap.find(entityID) != m_EntityIDMap.end());
	//registry.get<AudioComponent>(entity).ParentHandle = entityID;
	//MiniAudioEngine::Get().OnAudibleEntityCreated(m_EntityIDMap.at(entityID));
	//entity.GetComponent<AudioComponent>().ParentHandle = entity.GetUUID();
	MiniAudioEngine::Get().OnAudibleEntityCreated(entity);
}

void AudioSceneSubsystem::OnAudioComponentDestruct(Entity entity, Scene& scene)
{
#if HZ_HAS_SPATIAL_AUDIO
	auto* spatialAudioManager = MiniAudioEngine::Get().GetSpatialAudioManager();
	spatialAudioManager->DeleteReflectionPathsCache(entity.GetUUID());
#endif // HZ_HAS_SPATIAL_AUDIO

#if 0
	if (registry.has<IDComponent>(entity))
	{
		auto entityID = registry.get<IDComponent>(entity).ID;
		MiniAudioEngine::Get().OnAudioComponentDestroy(GetUUID(), entityID);
	}
#endif
}

void AudioSceneSubsystem::OnLateReverbComponentConstruct(Entity entity, Scene& scene)
{
#if HZ_HAS_SPATIAL_AUDIO
	auto& component = entity.GetComponent<LateReverbComponent>();
	
	// Create Room Reverb for the LateReverbComponent
	auto* sourceManager = MiniAudioEngine::Get().GetSourceManager();

	// TODO: calculate reverb parameters from room physical parameters
	sourceManager->CreateRoomVerb(entity.GetUUID(), component.ReverbParameters);
#endif
}

void AudioSceneSubsystem::OnLateReverbComponentDestroy(Entity entity, Scene& scene)
{
#if HZ_HAS_SPATIAL_AUDIO
	auto* sourceManager = MiniAudioEngine::Get().GetSourceManager();
	sourceManager->DeleteRoomVerb(entity.GetUUID());
#endif // HZ_HAS_SPATIAL_AUDIO

}

void AudioSceneSubsystem::ClearInactiveEntities(Scene& scene)
{
	auto& gameThreadData = GetGameThreadData(scene);

	std::array<UUID, 64> inactiveEntities;

	uint32_t inactiveEntityCount = 0;
	do
	{
		inactiveEntityCount = static_cast<uint32_t>(gameThreadData.InactiveEntities.try_dequeue_bulk(inactiveEntities.begin(), inactiveEntities.size()));

		for (UUID entityID : inactiveEntities | std::views::take(inactiveEntityCount))
		{
			Entity entity = scene.TryGetEntityWithUUID(entityID);
			if (entity == Entity{})
				continue;

			const auto &audioComponent = entity.GetComponent<AudioComponent>();

			// AutoDestroy flag is only set for "one-shot" sounds
			if (audioComponent.AutoDestroy)
				scene.DestroyEntity(entityID);
		}

	} while (inactiveEntityCount);
}

} // namespace Hazel
