#include "hzpch.h"
#include "Base.h"

#include "Log.h"
#include "Memory.h"

#include "Hazel/Renderer/RendererAPI.h"

namespace Hazel {

	void InitializeCore()
	{
		Platform::Init();
		Allocator::Init();
		Log::Init();

#ifdef HZ_HEADLESS
		RendererAPI::SetAPI(RendererAPIType::None);
#endif

		HZ_CORE_TRACE_TAG("Core", "Hazel Engine {}", HZ_VERSION);
		HZ_CORE_TRACE_TAG("Core", "Initializing...");
	}

	void ShutdownCore()
	{
		HZ_CORE_TRACE_TAG("Core", "Shutting down...");
		
		Log::Shutdown();
	}

}
