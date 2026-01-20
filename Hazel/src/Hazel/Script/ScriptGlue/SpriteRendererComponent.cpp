#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	void SpriteRendererComponent_GetColor(uint64_t entityID, glm::vec4* outColor)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpriteRendererComponent>());
		*outColor = entity.GetComponent<SpriteRendererComponent>().Color;
	}

	void SpriteRendererComponent_SetColor(uint64_t entityID, glm::vec4* inColor)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpriteRendererComponent>());
		entity.GetComponent<SpriteRendererComponent>().Color = *inColor;
	}

	float SpriteRendererComponent_GetTilingFactor(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpriteRendererComponent>());
		return entity.GetComponent<SpriteRendererComponent>().TilingFactor;
	}

	void SpriteRendererComponent_SetTilingFactor(uint64_t entityID, float tilingFactor)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpriteRendererComponent>());
		entity.GetComponent<SpriteRendererComponent>().TilingFactor = tilingFactor;
	}

	void SpriteRendererComponent_GetUVStart(uint64_t entityID, glm::vec2* outUVStart)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpriteRendererComponent>());
		*outUVStart = entity.GetComponent<SpriteRendererComponent>().UVStart;
	}

	void SpriteRendererComponent_SetUVStart(uint64_t entityID, glm::vec2* inUVStart)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpriteRendererComponent>());
		entity.GetComponent<SpriteRendererComponent>().UVStart = *inUVStart;
	}

	void SpriteRendererComponent_GetUVEnd(uint64_t entityID, glm::vec2* outUVEnd)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpriteRendererComponent>());
		*outUVEnd = entity.GetComponent<SpriteRendererComponent>().UVEnd;
	}

	void SpriteRendererComponent_SetUVEnd(uint64_t entityID, glm::vec2* inUVEnd)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<SpriteRendererComponent>());
		entity.GetComponent<SpriteRendererComponent>().UVEnd = *inUVEnd;
	}
}
