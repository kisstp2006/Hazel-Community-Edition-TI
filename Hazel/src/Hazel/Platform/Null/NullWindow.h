#pragma once

#include "Hazel/Core/Window.h"

namespace Hazel {

	class NullWindow : public Window
	{
	public:
		using EventCallbackFn = std::function<void(Event&)>;

		NullWindow(const WindowSpecification& specification)
			: m_Specification(specification)
		{
		}

		virtual ~NullWindow() = default;

		virtual void Init() override {}
		virtual void Shutdown() override {}
		virtual void ProcessEvents() override {}
		virtual void SwapBuffers() override {}

		virtual uint32_t GetWidth() const override { return m_Specification.Width; }
		virtual uint32_t GetHeight() const override { return m_Specification.Height; }

		virtual std::pair<uint32_t, uint32_t> GetSize() const override { return { m_Specification.Width, m_Specification.Height }; }
		virtual std::pair<float, float> GetWindowPos() const override { return { 0.0f, 0.0f }; }

		// Window attributes
		virtual void SetEventCallback(const EventCallbackFn& callback) override {}
		virtual void SetVSync(bool enabled) override {}
		virtual bool IsVSync() const override { return false; }
		virtual void SetResizable(bool resizable) const override {}

		virtual void Maximize() override {}
		virtual void CenterWindow() override {}

		virtual const std::string& GetTitle() const override { return m_Specification.Title; }
		virtual void SetTitle(const std::string& title) override {}

		virtual Ref<RendererContext> GetRenderContext() override { return m_RendererContext; }
	private:
		WindowSpecification m_Specification;

		float m_LastFrameTime = 0.0f;

		Ref<RendererContext> m_RendererContext;
	};

}
