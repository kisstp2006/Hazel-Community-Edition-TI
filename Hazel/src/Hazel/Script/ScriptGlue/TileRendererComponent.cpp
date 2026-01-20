#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	uint32_t TileRendererComponent_GetWidth(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TileRendererComponent>());
		return entity.GetComponent<TileRendererComponent>().Width;
	}

	void TileRendererComponent_SetWidth(uint64_t entityID, uint32_t width)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TileRendererComponent>());

		auto& trc = entity.GetComponent<TileRendererComponent>();
		trc.Width = width;
		trc.MaterialIDs.resize(trc.Width * trc.Height);
	}

	uint32_t TileRendererComponent_GetHeight(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TileRendererComponent>());
		return entity.GetComponent<TileRendererComponent>().Height;
	}

	void TileRendererComponent_SetHeight(uint64_t entityID, uint32_t height)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TileRendererComponent>());
		auto& trc = entity.GetComponent<TileRendererComponent>();
		trc.Height = height;
		trc.MaterialIDs.resize(trc.Width * trc.Height);
	}

	Coral::Array<uint8_t> TileRendererComponent_GetMaterialIDs(uint64_t entityID)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TileRendererComponent>());

		auto& trc = entity.GetComponent<TileRendererComponent>();
		return Coral::Array<uint8_t>::New(trc.MaterialIDs);
	}

	void TileRendererComponent_SetMaterialIDs(uint64_t entityID, Coral::Array<uint8_t> inData)
	{
		auto entity = GetEntity(entityID);
		HZ_ICALL_VALIDATE_PARAM_V(entity, entityID);
		HZ_ICALL_VALIDATE_PARAM(entity.HasComponent<TileRendererComponent>());

		auto& trc = entity.GetComponent<TileRendererComponent>();
		auto& materialIDs = trc.MaterialIDs;

		if (inData.Length() >= materialIDs.size())
		{
			memcpy(materialIDs.data(), inData.Data(), materialIDs.size());

			if (inData.Length() > materialIDs.size())
			{
				HZ_CORE_WARN_TAG("Scripting", "TileRenderer.SetMaterialIDs - provided {} IDs but only needed {}", inData.Length(), materialIDs.size());
			}
		}
		else
		{
			HZ_CORE_WARN_TAG("Scripting", "TileRenderer.SetMaterialIDs - provided {} IDs but needed {}. Setting remainder to ID 0.", inData.Length(), materialIDs.size());

			memcpy(materialIDs.data(), inData.Data(), inData.Length());

			// Set remaining to 0
			for (size_t i = inData.Length(); i < materialIDs.size(); i++)
				materialIDs[i] = 0;
		}

	}
}
