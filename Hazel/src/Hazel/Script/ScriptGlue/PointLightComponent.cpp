#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void PointLightComponent_GetRadiance(uint64_t entityID, glm::vec3* outRadiance)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<PointLightComponent>());
		*outRadiance = entity.GetComponent<PointLightComponent>().Radiance;
	}

	void PointLightComponent_SetRadiance(uint64_t entityID, glm::vec3* inRadiance)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<PointLightComponent>());
		HZ_ICALL_VALIDATE_PARAM_V(inRadiance, "nullptr");
		entity.GetComponent<PointLightComponent>().Radiance = *inRadiance;
	}

	float PointLightComponent_GetIntensity(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<PointLightComponent>());
		return entity.GetComponent<PointLightComponent>().Intensity;
	}

	void PointLightComponent_SetIntensity(uint64_t entityID, float intensity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<PointLightComponent>());
		entity.GetComponent<PointLightComponent>().Intensity = intensity;
	}

	float PointLightComponent_GetRadius(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<PointLightComponent>());
		return entity.GetComponent<PointLightComponent>().Radius;
	}

	void PointLightComponent_SetRadius(uint64_t entityID, float radius)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<PointLightComponent>());
		entity.GetComponent<PointLightComponent>().Radius = radius;
	}

	float PointLightComponent_GetFalloff(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<PointLightComponent>());
		return entity.GetComponent<PointLightComponent>().Falloff;
	}

	void PointLightComponent_SetFalloff(uint64_t entityID, float falloff)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<PointLightComponent>());
		entity.GetComponent<PointLightComponent>().Falloff = falloff;
	}
}
