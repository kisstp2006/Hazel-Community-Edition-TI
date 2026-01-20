#include "hzpch.h"
#include "IndexBuffer.h"

#include "Renderer.h"

#ifndef HZ_HEADLESS
#include "Hazel/Platform/Vulkan/VulkanIndexBuffer.h"
#endif

#include "Hazel/Renderer/RendererAPI.h"

namespace Hazel {

	Ref<IndexBuffer> IndexBuffer::Create(uint64_t size)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None:    return nullptr;
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan:  return Ref<VulkanIndexBuffer>::Create(size);
#endif
		}
		HZ_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}

	Ref<IndexBuffer> IndexBuffer::Create(void* data, uint64_t size)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None:    return nullptr;
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan:  return Ref<VulkanIndexBuffer>::Create(data, size);
#endif
		}
		HZ_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}

}
