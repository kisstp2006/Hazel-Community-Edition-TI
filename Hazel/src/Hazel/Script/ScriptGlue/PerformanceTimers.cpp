#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Core/Application.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	float PerformanceTimers_GetFrameTime()
	{
		return (float)Application::Get().GetFrametime().GetMilliseconds();
	}

	float PerformanceTimers_GetGPUTime()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		return (float)sceneRenderer->GetStatistics().TotalGPUTime;
	}

	float PerformanceTimers_GetMainThreadWorkTime()
	{
		return (float)Application::Get().GetPerformanceTimers().MainThreadWorkTime;
	}

	float PerformanceTimers_GetMainThreadWaitTime()
	{
		return (float)Application::Get().GetPerformanceTimers().MainThreadWaitTime;
	}

	float PerformanceTimers_GetRenderThreadWorkTime()
	{
		return (float)Application::Get().GetPerformanceTimers().RenderThreadWorkTime;
	}

	float PerformanceTimers_GetRenderThreadWaitTime()
	{
		return (float)Application::Get().GetPerformanceTimers().RenderThreadWaitTime;
	}

	uint32_t PerformanceTimers_GetFramesPerSecond()
	{
		return (uint32_t)(1.0f / (float)Application::Get().GetFrametime());
	}

	uint32_t PerformanceTimers_GetEntityCount()
	{
		Ref<Scene> activeScene = ScriptEngine::GetInstance().GetCurrentScene();
		HZ_CORE_ASSERT(activeScene, "No active scene!");

		return (uint32_t) activeScene->GetEntityMap().size();
	}

	uint32_t PerformanceTimers_GetScriptEntityCount()
	{
		//return (uint32_t)ScriptEngine::GetEntityInstances().size();
		return 0;
	}
}
