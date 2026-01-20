#pragma once

#include "Hazel/Core/Base.h"
#include "Hazel/Core/Events/Event.h"

#include "Hazel/Renderer/RendererContext.h"

#include <functional>
#include <filesystem>

namespace Hazel {

	struct WindowSpecification
	{
		std::string Title = "Hazel";
		uint32_t Width = 1600;
		uint32_t Height = 900;
		bool Decorated = true;
		bool Fullscreen = false;
		bool VSync = true;
		std::filesystem::path IconPath;
	};

	class VulkanSwapChain;

	class Window : public RefCounted
	{
	public:
		using EventCallbackFn = std::function<void(Event&)>;

		virtual ~Window() = default;

		virtual void Init() = 0;
		virtual void Shutdown() = 0;
		virtual void ProcessEvents() = 0;
		virtual void SwapBuffers() = 0;

		virtual uint32_t GetWidth() const = 0;
		virtual uint32_t GetHeight() const = 0;

		virtual std::pair<uint32_t, uint32_t> GetSize() const = 0;
		virtual std::pair<float, float> GetWindowPos() const = 0;

		// Window attributes
		virtual void SetEventCallback(const EventCallbackFn& callback) = 0;
		virtual void SetVSync(bool enabled) = 0;
		virtual bool IsVSync() const = 0;
		virtual void SetResizable(bool resizable) const = 0;

		virtual void Maximize() = 0;
		virtual void CenterWindow() = 0;

		virtual const std::string& GetTitle() const = 0;
		virtual void SetTitle(const std::string& title) = 0;

		virtual Ref<RendererContext> GetRenderContext() = 0;
	public:
		static Ref<Window> Create(const WindowSpecification& specification = WindowSpecification());
	};

}
