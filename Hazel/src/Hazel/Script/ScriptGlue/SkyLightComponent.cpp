#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	float SkyLightComponent_GetIntensity(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SkyLightComponent>());
		return entity.GetComponent<SkyLightComponent>().Intensity;
	}

	void SkyLightComponent_SetIntensity(uint64_t entityID, float intensity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SkyLightComponent>());
		entity.GetComponent<SkyLightComponent>().Intensity = intensity;
	}

	float SkyLightComponent_GetTurbidity(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SkyLightComponent>());
		return entity.GetComponent<SkyLightComponent>().TurbidityAzimuthInclination.x;
	}

	void SkyLightComponent_SetTurbidity(uint64_t entityID, float turbidity)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SkyLightComponent>());
		entity.GetComponent<SkyLightComponent>().TurbidityAzimuthInclination.x = turbidity;
	}

	float SkyLightComponent_GetAzimuth(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SkyLightComponent>());
		return entity.GetComponent<SkyLightComponent>().TurbidityAzimuthInclination.y;
	}

	void SkyLightComponent_SetAzimuth(uint64_t entityID, float azimuth)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SkyLightComponent>());
		entity.GetComponent<SkyLightComponent>().TurbidityAzimuthInclination.y = azimuth;
	}

	float SkyLightComponent_GetInclination(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SkyLightComponent>());
		return entity.GetComponent<SkyLightComponent>().TurbidityAzimuthInclination.z;
	}

	void SkyLightComponent_SetInclination(uint64_t entityID, float inclination)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SkyLightComponent>());
		entity.GetComponent<SkyLightComponent>().TurbidityAzimuthInclination.z = inclination;
	}
}
