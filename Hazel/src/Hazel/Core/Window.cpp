#include "hzpch.h"
#include "Window.h"

#include "Hazel/Renderer/RendererAPI.h"
#include "Hazel/Platform/Null/NullWindow.h"

#ifndef HZ_HEADLESS
#include "Hazel/Platform/GLFW/GLFWWindow.h"
#endif

namespace Hazel {

	Ref<Window> Window::Create(const WindowSpecification& specification)
	{
		switch (RendererAPI::Current())
		{
			case RendererAPIType::None:   return Ref<NullWindow>::Create(specification);
#ifndef HZ_HEADLESS
			case RendererAPIType::Vulkan: return Ref<GLFWWindow>::Create(specification);
#endif
		}
	}

}
