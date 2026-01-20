#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	size_t TextComponent_GetHash(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TextComponent>());

		return entity.GetComponent<TextComponent>().TextHash;
	}

	Coral::String TextComponent_GetText(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TextComponent>());

		const auto& component = entity.GetComponent<TextComponent>();
		return Coral::String::New(component.TextString);
	}

	void TextComponent_SetText(uint64_t entityID, Coral::String text)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TextComponent>());

		auto& component = entity.GetComponent<TextComponent>();
		component.TextString = text;
		component.TextHash = std::hash<std::string>()(component.TextString);
	}

	void TextComponent_GetColor(uint64_t entityID, glm::vec4* outColor)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TextComponent>());

		const auto& component = entity.GetComponent<TextComponent>();
		*outColor = component.Color;
	}

	void TextComponent_SetColor(uint64_t entityID, glm::vec4* inColor)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TextComponent>());

		auto& component = entity.GetComponent<TextComponent>();
		component.Color = *inColor;
	}
}
