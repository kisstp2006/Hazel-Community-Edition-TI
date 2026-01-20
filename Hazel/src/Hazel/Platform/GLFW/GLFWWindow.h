#pragma once

#include "Hazel/Core/Base.h"
#include "Hazel/Core/Events/Event.h"
#include "Hazel/Core/Window.h"

#include "Hazel/Renderer/RendererContext.h"

#include <functional>
#include <filesystem>

#include <vulkan/vulkan.h> // NOTE(Emily): This ensures that the first inclusion of GLFW defines
//			   Vulkan exclusive procs before include guards trip.
#include <GLFW/glfw3.h>

namespace Hazel {

	class VulkanSwapChain;

	class GLFWWindow : public Window
	{
	public:
		using EventCallbackFn = std::function<void(Event&)>;

		GLFWWindow(const WindowSpecification& specification);
		virtual ~GLFWWindow() = default;

		virtual void Init() override;
		virtual void Shutdown() override;
		virtual void ProcessEvents() override;
		virtual void SwapBuffers() override;

		virtual uint32_t GetWidth() const override { return m_Data.Width; }
		virtual uint32_t GetHeight() const override { return m_Data.Height; }

		virtual std::pair<uint32_t, uint32_t> GetSize() const override { return { m_Data.Width, m_Data.Height }; }
		virtual std::pair<float, float> GetWindowPos() const override;

		// Window attributes
		virtual void SetEventCallback(const EventCallbackFn& callback) override { m_Data.EventCallback = callback; }
		virtual void SetVSync(bool enabled) override;
		virtual bool IsVSync() const override;
		virtual void SetResizable(bool resizable) const override;

		virtual void Maximize() override;
		virtual void CenterWindow() override;

		virtual const std::string& GetTitle() const override { return m_Data.Title; }
		virtual void SetTitle(const std::string& title) override;

		inline void* GetNativeWindow() const { return m_Window; }

		virtual Ref<RendererContext> GetRenderContext() override { return m_RendererContext; }
		VulkanSwapChain& GetSwapChain();
	private:
		GLFWwindow* m_Window;
		GLFWcursor* m_ImGuiMouseCursors[9] = { 0 };
		WindowSpecification m_Specification;
		struct WindowData
		{
			std::string Title;
			uint32_t Width, Height;

			EventCallbackFn EventCallback;
		};

		WindowData m_Data;
		float m_LastFrameTime = 0.0f;

		Ref<RendererContext> m_RendererContext;
		VulkanSwapChain* m_SwapChain;
	};

}
