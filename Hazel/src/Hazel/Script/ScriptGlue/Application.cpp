#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Core/Application.h"
#include "Hazel/Core/Events/EditorEvents.h"

#include "Hazel/Project/Project.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	void Application_Quit(void)
	{
	#ifdef HZ_DIST
		Application::Get().DispatchEvent<WindowCloseEvent>();
	#else
		// TODO: Is this correct for non-editor non-dist applications?
		Application::Get().DispatchEvent<EditorExitPlayModeEvent>();
	#endif
	}

	float Application_GetTime() {
		return Application::Get().GetTime();
	}

	uint32_t Application_GetWidth() {
		return ScriptEngine::GetInstance().GetCurrentScene()->GetViewportWidth();
	}

	uint32_t Application_GetHeight() {
		return ScriptEngine::GetInstance().GetCurrentScene()->GetViewportHeight();
	}

	Coral::String Application_GetSetting(Coral::String name, Coral::String defaultValue)
	{
		std::string key = name;
		return Coral::String::New(Application::Get().GetSettings().Get(key, defaultValue));
	}

	int Application_GetSettingInt(Coral::String name, int defaultValue)
	{
		std::string key = name;
		return Application::Get().GetSettings().GetInt(key, defaultValue);
	}

	float Application_GetSettingFloat(Coral::String name, float defaultValue)
	{
		std::string key = name;
		return Application::Get().GetSettings().GetFloat(key, defaultValue);
	}

	Coral::String Application_GetDataDirectoryPath()
	{
		auto filepath = Project::GetProjectDirectory() / "Data";
		if (!std::filesystem::exists(filepath))
			std::filesystem::create_directory(filepath);

		return Coral::String::New(filepath.string());
	}
}
