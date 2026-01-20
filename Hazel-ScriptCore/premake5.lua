HazelRootDirectory = os.getenv("HAZEL_DIR")

include (path.join(HazelRootDirectory, "Hazel", "vendor", "Coral", "Coral.Managed"))

project "Hazel-ScriptCore"

	-- Linux builds are handled as a separate step.
	filter { "not action:vs*", "not system:windows" }
		kind "StaticLib"

	filter { "action:vs* or system:windows" }
		kind "SharedLib"
		language "C#"
		dotnetframework "net9.0"
		clr "Unsafe"
		targetdir "%{HazelRootDirectory}/Hazelnut/Resources/Scripts"
		objdir "%{HazelRootDirectory}/Hazelnut/Resources/Scripts/Intermediates"

		links {
			"Coral.Managed"
		}

		vsprops {
			AppendTargetFrameworkToOutputPath = "false",
			Nullable = "enable",
			CopyLocalLockFileAssemblies = "true",
			EnableDynamicLoading = "true",
		}

		files {
			"%{HazelRootDirectory}/Hazel-ScriptCore/Source/**.cs",
			"%{HazelRootDirectory}/Hazel-ScriptCore/Properties/**.cs"
		}
