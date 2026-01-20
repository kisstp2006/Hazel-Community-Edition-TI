#include "hzpch.h"
#include "Material.h"

#ifndef HZ_HEADLESS
#include "Hazel/Platform/Vulkan/VulkanMaterial.h"
#endif

#include "Hazel/Renderer/RendererAPI.h"

namespace Hazel {

	Ref<Material> Material::Create(const Ref<Shader>& shader, const std::string& name)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None: return nullptr;
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan: return Ref<VulkanMaterial>::Create(shader, name);
#endif
		}
		HZ_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}
	
	Ref<Material> Material::Copy(const Ref<Material>& other, const std::string& name)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None: return nullptr;
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan: return Ref<VulkanMaterial>::Create(other, name);
#endif
		}
		HZ_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}

}
