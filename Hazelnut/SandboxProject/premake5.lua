FileVersion = 1.2

HazelRootDirectory = os.getenv("HAZEL_DIR")
workspace "Sandbox"
	startproject "Sandbox"
	configurations { "Debug", "Release", "Dist" }

group "Hazel"

include (path.join(HazelRootDirectory, "Hazel", "vendor", "Coral", "Coral.Managed"))
include (path.join(HazelRootDirectory, "Hazel-ScriptCore"))

group ""

project "Sandbox"
	location "Assets/Scripts"
	kind "SharedLib"
	language "C#"
	dotnetframework "net9.0"

	targetname "Sandbox"
	targetdir ("%{prj.location}/Binaries")
	objdir ("%{prj.location}/Intermediates")

	vsprops {
		AppendTargetFrameworkToOutputPath = "false",
		Nullable = "enable",
		CopyLocalLockFileAssemblies = "true",
		EnableDynamicLoading = "true",
	}

	files  {
		"Assets/Scripts/Source/**.cs", 
	}

	links {
		"Hazel-ScriptCore",
		"Coral.Managed",
	}	

	filter "configurations:Debug"
		optimize "Off"
		symbols "Default"

	filter "configurations:Release"
		optimize "On"
		symbols "Default"

	filter "configurations:Dist"
		optimize "Full"
		symbols "Off"
