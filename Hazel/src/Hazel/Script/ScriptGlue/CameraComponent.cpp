#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void CameraComponent_SetPerspective(uint64_t entityID, float inVerticalFOV, float inNearClip, float inFarClip)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		camera.SetPerspective(inVerticalFOV, inNearClip, inFarClip);
	}

	void CameraComponent_SetOrthographic(uint64_t entityID, float inSize, float inNearClip, float inFarClip)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		camera.SetOrthographic(inSize, inNearClip, inFarClip);
	}

	float CameraComponent_GetVerticalFOV(uint64_t entityID)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		const auto& component = entity.GetComponent<CameraComponent>();
		return component.Camera.GetDegPerspectiveVerticalFOV();
	}

	void CameraComponent_SetVerticalFOV(uint64_t entityID, float inVerticalFOV)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		auto& component = entity.GetComponent<CameraComponent>();
		return component.Camera.SetDegPerspectiveVerticalFOV(inVerticalFOV);
	}

	float CameraComponent_GetPerspectiveNearClip(uint64_t entityID)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		return camera.GetPerspectiveNearClip();
	}

	void CameraComponent_SetPerspectiveNearClip(uint64_t entityID, float inNearClip)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		camera.SetPerspectiveNearClip(inNearClip);
	}

	float CameraComponent_GetPerspectiveFarClip(uint64_t entityID)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		return camera.GetPerspectiveFarClip();
	}

	void CameraComponent_SetPerspectiveFarClip(uint64_t entityID, float inFarClip)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		camera.SetPerspectiveFarClip(inFarClip);
	}

	float CameraComponent_GetOrthographicSize(uint64_t entityID)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		return camera.GetOrthographicSize();
	}

	void CameraComponent_SetOrthographicSize(uint64_t entityID, float inSize)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		camera.SetOrthographicSize(inSize);
	}

	float CameraComponent_GetOrthographicNearClip(uint64_t entityID)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		return camera.GetOrthographicNearClip();
	}

	void CameraComponent_SetOrthographicNearClip(uint64_t entityID, float inNearClip)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		camera.SetOrthographicNearClip(inNearClip);
	}

	float CameraComponent_GetOrthographicFarClip(uint64_t entityID)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		return camera.GetOrthographicFarClip();
	}

	void CameraComponent_SetOrthographicFarClip(uint64_t entityID, float inFarClip)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		SceneCamera& camera = entity.GetComponent<CameraComponent>().Camera;
		camera.SetOrthographicFarClip(inFarClip);
	}

	CameraComponent::Type CameraComponent_GetProjectionType(uint64_t entityID)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		const auto& component = entity.GetComponent<CameraComponent>();
		return component.ProjectionType;
	}

	void CameraComponent_SetProjectionType(uint64_t entityID, CameraComponent::Type inType)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		auto& component = entity.GetComponent<CameraComponent>();
		component.ProjectionType = inType;
		component.Camera.SetProjectionType((SceneCamera::ProjectionType)inType);
	}

	Coral::Bool32 CameraComponent_GetPrimary(uint64_t entityID)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		const auto& component = entity.GetComponent<CameraComponent>();
		return component.Primary;
	}

	void CameraComponent_SetPrimary(uint64_t entityID, Coral::Bool32 inValue)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		auto& component = entity.GetComponent<CameraComponent>();
		component.Primary = inValue;
	}

	void CameraComponent_ToScreenSpace(uint64_t entityID, glm::vec3* inWorldTranslation, glm::vec2* outResult)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		auto& component = entity.GetComponent<CameraComponent>();

		uint32_t viewportWidth = ScriptEngine::GetInstance().GetCurrentScene()->GetViewportWidth();
		uint32_t viewportHeight = ScriptEngine::GetInstance().GetCurrentScene()->GetViewportHeight();

		Ref<Scene> scene = ScriptEngine::GetInstance().GetCurrentScene();
		glm::mat4 cameraViewMatrix = glm::inverse(scene->GetWorldSpaceTransformMatrix(entity));

		glm::vec4 clipSpace = component.Camera.GetProjectionMatrix() * cameraViewMatrix * glm::vec4(*inWorldTranslation, 1.0f);
		clipSpace /= clipSpace.w;
		glm::vec2 screenSpace(clipSpace);
		screenSpace = screenSpace * 0.5f + 0.5f;
		screenSpace *= glm::vec2((float)viewportWidth, (float)viewportHeight);
		*outResult = screenSpace;
	}

	void CameraComponent_GetRayDirection(uint64_t entityID, glm::vec2* inScreenPos, glm::vec3* outResult)
	{
		Entity entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<CameraComponent>());
		auto& component = entity.GetComponent<CameraComponent>();
		auto inverseProj = glm::inverse(component.Camera.GetProjectionMatrix());
		auto scene = ScriptEngine::GetInstance().GetCurrentScene();
		auto inverseView = scene->GetWorldSpaceTransformMatrix(entity);
		auto [left, top, right, bottom] = component.Camera.GetViewportBounds();
		auto uv = glm::vec2{ (inScreenPos->x - left) / (right - left), 1.0f - (inScreenPos->y - top) / (bottom - top) } * 2.0f - 1.0f;
		auto target = inverseProj * glm::vec4(uv, 1.0f, 1.0f);
		*outResult = glm::normalize(glm::vec3(inverseView * glm::vec4(target.x, target.y, target.z, 0.0f)));
	}
}
