#include "hzpch.h"
#include "Texture.h"

#include "Hazel/Renderer/RendererAPI.h"

#ifndef HZ_HEADLESS
#include "Hazel/Platform/Vulkan/VulkanTexture.h"
#endif

#include "Hazel/Renderer/RendererAPI.h"

namespace Hazel {

	Ref<Texture2D> Texture2D::Create(const TextureSpecification& specification)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None: return nullptr;
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan: return Ref<VulkanTexture2D>::Create(specification);
#endif
		}
		HZ_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}

	Ref<Texture2D> Texture2D::Create(const TextureSpecification& specification, const std::filesystem::path& filepath)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None: return nullptr;
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan: return Ref<VulkanTexture2D>::Create(specification, filepath);
#endif
		}
		HZ_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}

	Ref<Texture2D> Texture2D::Create(const TextureSpecification& specification, Buffer imageData)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None: return nullptr;
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan: return Ref<VulkanTexture2D>::Create(specification, imageData);
#endif
		}
		HZ_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}

	Ref<Texture2D> Texture2D::CreateFromSRGB(Ref<Texture2D> texture)
	{
		TextureSpecification spec;
		spec.Width = texture->GetWidth();
		spec.Height = texture->GetHeight();
		spec.Format = ImageFormat::SRGBA;
		BufferSafe buffer;
		texture->GetImage()->CopyToHostBuffer(buffer);
		auto srgbTexture = Texture2D::Create(spec, buffer);
		return srgbTexture;
	}

	Ref<TextureCube> TextureCube::Create(const TextureSpecification& specification, Buffer imageData)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None: return nullptr;
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan: return Ref<VulkanTextureCube>::Create(specification, imageData);
#endif
		}
		HZ_CORE_ASSERT(false, "Unknown RendererAPI");
		return nullptr;
	}
		

}
