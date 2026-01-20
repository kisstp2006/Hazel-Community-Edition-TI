#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	void DebugRenderer_DrawLine(glm::vec3* p0, glm::vec3* p1, glm::vec4* color)
	{
		HZ_NOT_HEADLESS
		(
			Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
			Ref<DebugRenderer> debugRenderer = sceneRenderer->GetDebugRenderer();

			debugRenderer->DrawLine(*p0, *p1, *color);
		)
	}

	void DebugRenderer_DrawCircle(glm::vec3* centre, glm::vec3* rotation, float radius, glm::vec4* color)
	{
		HZ_NOT_HEADLESS
		(
			Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
			Ref<DebugRenderer> debugRenderer = sceneRenderer->GetDebugRenderer();

			debugRenderer->DrawCircle(*centre, *rotation, radius, *color);
		)
	}

	void DebugRenderer_DrawQuadBillboard(glm::vec3* translation, glm::vec2* size, glm::vec4* color)
	{
		HZ_NOT_HEADLESS
		(
			Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
			Ref<DebugRenderer> debugRenderer = sceneRenderer->GetDebugRenderer();

			debugRenderer->DrawQuadBillboard(*translation, *size, *color);
		)
	}

	void DebugRenderer_SetLineWidth(float width)
	{
		HZ_NOT_HEADLESS
		(
			Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
			Ref<DebugRenderer> debugRenderer = sceneRenderer->GetDebugRenderer();

			debugRenderer->SetLineWidth(width);
		)
	}
}
