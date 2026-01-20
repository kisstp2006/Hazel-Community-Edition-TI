#include "hzpch.h"
#include "RendererContext.h"

#include "Hazel/Renderer/RendererAPI.h"

#include "Hazel/Platform/Null/NullContext.h"

#ifndef HZ_HEADLESS
	#include "Hazel/Platform/Vulkan/VulkanContext.h"
#endif

namespace Hazel {

	Ref<RendererContext> RendererContext::Create()
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None:    return Ref<NullContext>::Create();
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan:  return Ref<VulkanContext>::Create();
#endif
		}
		HZ_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}

}
