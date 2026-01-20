#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Asset/AssetManager.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	Coral::Bool32 Texture2D_Create(uint32_t width, uint32_t height, TextureWrap wrapMode, TextureFilter filterMode, Handle* outHandle)
	{
		TextureSpecification spec;
		spec.Width = width;
		spec.Height = height;
		spec.SamplerWrap = wrapMode;
		spec.SamplerFilter = filterMode;

		auto result = Texture2D::Create(spec);
		*outHandle = AssetManager::AddMemoryOnlyAsset<Texture2D>(result);
		return true;
	}

	void Texture2D_GetSize(Handle inHandle, uint32_t* outWidth, uint32_t* outHeight)
	{
		Ref<Texture2D> instance = AssetManager::GetAsset<Texture2D>(inHandle);
		if (!instance)
		{
			ErrorWithTrace("Tried to get texture size using an invalid handle!");
			return;
		}

		*outWidth = instance->GetWidth();
		*outHeight = instance->GetHeight();
	}

	void Texture2D_SetData(Handle inHandle, Coral::Array<glm::vec4> inData)
	{
		Ref<Texture2D> instance = AssetManager::GetAsset<Texture2D>(inHandle);

		if (!instance)
		{
			ErrorWithTrace("Tried to set texture data in an invalid texture!");
			return;
		}

		size_t length = inData.Length();
		uint32_t dataSize = (uint32_t)(length * sizeof(glm::vec4) / 4);

		instance->Lock();
		Buffer buffer = instance->GetWriteableBuffer();
		HZ_CORE_VERIFY(dataSize <= buffer.Size);
		// Convert RGBA32F color to RGBA8
		uint8_t* pixels = (uint8_t*)buffer.Data;
		uint32_t index = 0;

		for (uint32_t i = 0; i < instance->GetWidth() * instance->GetHeight(); i++)
		{
			const auto& value = inData[i];
			*pixels++ = (uint32_t)(value.x * 255.0f);
			*pixels++ = (uint32_t)(value.y * 255.0f);
			*pixels++ = (uint32_t)(value.z * 255.0f);
			*pixels++ = (uint32_t)(value.w * 255.0f);
		}

		instance->Unlock();
	}

	// TODO(Peter): Uncomment when Hazel can actually read texture data from the CPU or when image data is persistently stored in RAM
	/*MonoArray* Texture2D_GetData(Handle* inHandle)
	{
		Ref<Texture2D> instance = AssetManager::GetAsset<Texture2D>(*inHandle);

		if (!instance)
		{
			ErrorWithTrace("Tried to get texture data for an invalid texture!");
			return nullptr;
		}

		uint32_t width = instance->GetWidth();
		uint32_t height = instance->GetHeight();
		ManagedArray result = ManagedArray::Create<glm::vec4>(width * height);

		instance->Lock();
		Buffer buffer = instance->GetImage()->GetBuffer();
		uint8_t* pixels = (uint8_t*)buffer.Data;

		for (uint32_t i = 0; i < width * height; i++)
		{
			glm::vec4 value;
			value.r = (float)*pixels++ / 255.0f;
			value.g = (float)*pixels++ / 255.0f;
			value.b = (float)*pixels++ / 255.0f;
			value.a = (float)*pixels++ / 255.0f;

			result.Set(i, value);
		}

		instance->Unlock();
		return result;
	}*/
}
