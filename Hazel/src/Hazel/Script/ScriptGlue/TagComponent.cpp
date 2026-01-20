#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::String TagComponent_GetTag(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);

		const auto& tagComponent = entity.GetComponent<TagComponent>();
		return Coral::String::New(tagComponent.Tag);
	}

	void TagComponent_SetTag(uint64_t entityID, Coral::String inTag)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		auto& tagComponent = entity.GetComponent<TagComponent>();
		tagComponent.Tag = inTag;
	}
}
