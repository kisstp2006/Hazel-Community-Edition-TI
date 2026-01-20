#include <Hazel.h>
#include <Hazel/EntryPoint.h>

#include "ServerLayer.h"

#include <iostream>

class ServerApplication : public Hazel::Application
{
public:
	ServerApplication(const Hazel::ApplicationSpecification& specification, std::string_view projectPath)
		: Application(specification)
		, m_ProjectPath(projectPath)
	{
#ifndef HZ_HEADLESS
		s_IsRuntime = true;
		s_IsServer = true;
#endif
	}

	virtual void OnInit() override
	{
		PushLayer(new Hazel::Net::ServerLayer(m_ProjectPath));
	}

private:
	std::string m_ProjectPath;
};

Hazel::Application* Hazel::CreateApplication(int argc, char** argv)
{
	// Project path specified as root directory of project
	std::string_view projectPath = "SandboxProject";
	if (argc > 1)
	{
		projectPath = argv[1];
	}

	Hazel::ApplicationSpecification specification;

	specification.Name = "Hazel Server " HZ_VERSION " (" HZ_BUILD_PLATFORM_NAME " " HZ_BUILD_CONFIG_NAME ")";
	specification.WindowWidth = 1600;
	specification.WindowHeight = 900;
	specification.VSync = true;
	specification.EnableImGui = true;
	specification.StartMaximized = false;
	specification.IconPath = "Resources/Icon.png";

	// IMPORTANT: Disable for ACTUAL Dist builds
	specification.WorkingDirectory = "../../Hazelnut";

	// specification.ScriptConfig.EnableDebugging = false;
	// specification.ScriptConfig.EnableProfiling = false;

	specification.RenderConfig.ShaderPackPath = "Resources/ShaderPack.hsp";
	specification.RenderConfig.FramesInFlight = 3;

	specification.CoreThreadingPolicy = ThreadingPolicy::SingleThreaded;

	return new ServerApplication(specification, projectPath);
}
