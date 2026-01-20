#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void SpotLightComponent_GetRadiance(uint64_t entityID, glm::vec3* outRadiance)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		*outRadiance = entity.GetComponent<SpotLightComponent>().Radiance;
	}

	void SpotLightComponent_SetRadiance(uint64_t entityID, glm::vec3* inRadiance)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		HZ_ICALL_VALIDATE_PARAM_V(inRadiance, "nullptr");
		entity.GetComponent<SpotLightComponent>().Radiance = *inRadiance;
	}

	float SpotLightComponent_GetIntensity(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		return entity.GetComponent<SpotLightComponent>().Intensity;
	}

	void SpotLightComponent_SetIntensity(uint64_t entityID, float intensity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		entity.GetComponent<SpotLightComponent>().Intensity = intensity;
	}

	float SpotLightComponent_GetRange(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		return entity.GetComponent<SpotLightComponent>().Range;
	}

	void SpotLightComponent_SetRange(uint64_t entityID, float range)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		entity.GetComponent<SpotLightComponent>().Range = range;
	}

	float SpotLightComponent_GetAngle(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		return entity.GetComponent<SpotLightComponent>().Angle;
	}

	void SpotLightComponent_SetAngle(uint64_t entityID, float angle)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		entity.GetComponent<SpotLightComponent>().Angle = angle;
	}

	float SpotLightComponent_GetFalloff(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		return entity.GetComponent<SpotLightComponent>().Falloff;
	}

	void SpotLightComponent_SetFalloff(uint64_t entityID, float falloff)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		entity.GetComponent<SpotLightComponent>().Falloff = falloff;
	}

	float SpotLightComponent_GetAngleAttenuation(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		return entity.GetComponent<SpotLightComponent>().AngleAttenuation;
	}

	void SpotLightComponent_SetAngleAttenuation(uint64_t entityID, float angleAttenuation)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		entity.GetComponent<SpotLightComponent>().AngleAttenuation = angleAttenuation;
	}

	Coral::Bool32 SpotLightComponent_GetCastsShadows(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		return entity.GetComponent<SpotLightComponent>().CastsShadows;
	}

	void SpotLightComponent_SetCastsShadows(uint64_t entityID, Coral::Bool32 castsShadows)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		entity.GetComponent<SpotLightComponent>().CastsShadows = castsShadows;
	}

	Coral::Bool32 SpotLightComponent_GetSoftShadows(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		return entity.GetComponent<SpotLightComponent>().SoftShadows;
	}

	void SpotLightComponent_SetSoftShadows(uint64_t entityID, Coral::Bool32 softShadows)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpotLightComponent>());
		entity.GetComponent<SpotLightComponent>().SoftShadows = softShadows;
	}
}
