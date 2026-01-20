#pragma once
#include "Hazel/Core/TimeStep.h"
#include "Hazel/Scene/Entity.h"

#include "concurrentqueue/concurrentqueue.h"

namespace Hazel {
	class Scene;
	class EditorCamera;
	struct TransformComponent;

	//==============================================================================
	namespace Audio
	{
		struct SceneGameThreadData
		{
			// We're going to use this to synchronize and reschedule stuff
			std::atomic<uint64_t> SceneCurrentFrame { 0 }; // TODO: should use Hazel Game Thread frame counter, but we don't have one yet

			// Entities created for "one-shot" sounds, must be cleared/destroyed from Game Thread
			moodycamel::ConcurrentQueue<UUID> InactiveEntities;
		};
	}


	//==============================================================================
	// TODO: tie lifetime to the Scene when/if Hazel supports multiple Scenes
	class AudioSceneSubsystem
	{
	public:
		static Audio::SceneGameThreadData& GetGameThreadData(Scene& scene);

		static void OnSceneStart(Scene& scene);
		static void OnSceneStop(Scene& scene);
		static void SceneUpdate(Timestep ts, Scene& scene, std::optional<TransformComponent>& outListenerTransform);
		static void EditorSceneUpdate(Timestep ts, Scene& scene, const EditorCamera& editorCamera);

		static bool ForceUpdateSourceData(Scene& scene, UUID entityID);
		
		static void OnAudioComponentConstruct(Entity entity, Scene& scene);
		static void OnAudioComponentDestruct(Entity entity, Scene& scene);

		static void OnLateReverbComponentConstruct(Entity entity, Scene& scene);
		static void OnLateReverbComponentDestroy(Entity entity, Scene& scene);

	private:
		static void ClearInactiveEntities(Scene& scene);
	};


} // namespace Hazel
