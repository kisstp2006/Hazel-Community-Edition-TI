#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void DirectionalLightComponent_GetRadiance(uint64_t entityID, glm::vec3* outRadiance)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		*outRadiance = entity.GetComponent<DirectionalLightComponent>().Radiance;
	}

	void DirectionalLightComponent_SetRadiance(uint64_t entityID, glm::vec3* inRadiance)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		entity.GetComponent<DirectionalLightComponent>().Radiance = *inRadiance;
	}

	float DirectionalLightComponent_GetIntensity(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		return entity.GetComponent<DirectionalLightComponent>().Intensity;
	}

	void DirectionalLightComponent_SetIntensity(uint64_t entityID, float intensity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		entity.GetComponent<DirectionalLightComponent>().Intensity = intensity;
	}

	Coral::Bool32 DirectionalLightComponent_GetCastShadows(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		return entity.GetComponent<DirectionalLightComponent>().CastShadows;
	}

	void DirectionalLightComponent_SetCastShadows(uint64_t entityID, Coral::Bool32 castShadows)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		entity.GetComponent<DirectionalLightComponent>().CastShadows = castShadows;
	}

	Coral::Bool32 DirectionalLightComponent_GetSoftShadows(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		return entity.GetComponent<DirectionalLightComponent>().SoftShadows;
	}

	void DirectionalLightComponent_SetSoftShadows(uint64_t entityID, Coral::Bool32 softShadows)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		entity.GetComponent<DirectionalLightComponent>().SoftShadows = softShadows;
	}

	float DirectionalLightComponent_GetLightSize(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		return entity.GetComponent<DirectionalLightComponent>().LightSize;
	}

	void DirectionalLightComponent_SetLightSize(uint64_t entityID, float lightSize)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<DirectionalLightComponent>());
		entity.GetComponent<DirectionalLightComponent>().LightSize = lightSize;
	}
}
