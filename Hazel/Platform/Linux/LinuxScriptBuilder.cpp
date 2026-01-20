#include "hzpch.h"
#include "Hazel/Script/ScriptBuilder.h"
#include "Hazel/Utilities/ProcessHelper.h"

#include <spdlog/fmt/fmt.h>

namespace Hazel {

	void ScriptBuilder::BuildCSProject(const std::filesystem::path& filepath)
	{
		ProcessInfo info = {
			.FilePath = "dotnet",
			.WorkingDirectory = ".",
			.CommandLine = std::format("build -property:Configuration=Debug -t:restore,build {}", filepath.filename().string())
		};

		ProcessHelper::CreateProcess(info);
	}

	void ScriptBuilder::BuildScriptAssembly(Ref<Project> project)
	{
		BuildCSProject(project->GetScriptProjectPath());
	}

}
