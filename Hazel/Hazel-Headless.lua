project "Hazel-Headless"
	kind "StaticLib"
	dependson "Coral.Managed"

	debuggertype "NativeWithManagedCore"

	targetdir ("../bin/" .. outputdir .. "/%{prj.name}")
	objdir ("../bin-int/" .. outputdir .. "/%{prj.name}")

	pchheader "hzpch.h"
	pchsource "src/hzpch.cpp"

	files {
		"src/**.h",
		"src/**.c",
		"src/**.hpp",
		"src/**.cpp",

		"Platform/" .. firstToUpper(os.target()) .. "/**.hpp",
		"Platform/" .. firstToUpper(os.target()) .. "/**.cpp",

		"vendor/FastNoise/**.cpp",

		"vendor/yaml-cpp/src/**.cpp",
		"vendor/yaml-cpp/src/**.h",
		"vendor/yaml-cpp/include/**.h",
	}

	removefiles {
		"src/Hazel/Asset/AssimpAnimationImporter.cpp",
		"src/Hazel/Asset/AssimpMeshImporter.cpp",
--		"src/Hazel/Asset/AssetManager/EditorAssetManager.h",
--		"src/Hazel/Asset/AssetManager/EditorAssetManager.cpp",
--		"src/Hazel/Asset/AssetSystem/EditorAssetSystem.h",
--		"src/Hazel/Asset/AssetSystem/EditorAssetSystem.cpp",
		"src/Hazel/Asset/SoundGraphSerializer.h",
		"src/Hazel/Asset/SoundGraphSerializer.cpp",
		"src/Hazel/Audio/**.h",
		"src/Hazel/Audio/**.cpp",
		"src/Hazel/Core/Application.h",
		"src/Hazel/Core/Application.cpp",
		"src/Hazel/Core/Input.cpp",
		"src/Hazel/Editor/**.h",
		"src/Hazel/Editor/**.cpp",
		"src/Hazel/ImGui/**.h",
		"src/Hazel/ImGui/**.cpp",
		"src/Hazel/Platform/Vulkan/**.cpp",
		"src/Hazel/Platform/GLFW/**.cpp",
		"src/Hazel/Renderer/DebugRenderer.h",
		"src/Hazel/Renderer/DebugRenderer.cpp",
		"src/Hazel/Renderer/Renderer.h",
		"src/Hazel/Renderer/Renderer.cpp",
		"src/Hazel/Renderer/Renderer2D.h",
		"src/Hazel/Renderer/Renderer2D.cpp",
		"src/Hazel/Renderer/SceneRenderer.h",
		"src/Hazel/Renderer/SceneRenderer.cpp",
		"src/Hazel/Renderer/ShaderPack.h",
		"src/Hazel/Renderer/ShaderPack.cpp",
		"src/Hazel/Renderer/UI/**.h",
		"src/Hazel/Renderer/UI/**.cpp",
		"src/Hazel/Vendor/imgui-node-editor/**.h",
		"src/Hazel/Vendor/imgui-node-editor/**.cpp",
		"src/Hazel/Vendor/miniaudio.cpp",
	}

	includedirs { "src/", "vendor/"	}

	links { "Hazel-Net" }

	IncludeDependenciesHeadless()

	defines { "GLM_FORCE_DEPTH_ZERO_TO_ONE" }

	filter "files:vendor/FastNoise/**.cpp or files:vendor/yaml-cpp/src/**.cpp or files:vendor/imgui/misc/cpp/imgui_stdlib.cpp or files:src/Hazel/Tiering/TieringSerializer.cpp or files:src/Hazel/Core/ApplicationSettings.cpp"
	flags { "NoPCH" }

	filter "system:windows"
		systemversion "latest"
		defines { "HZ_PLATFORM_WINDOWS", }

	filter "system:linux"
		defines { "HZ_PLATFORM_LINUX", "__EMULATE_UUID", "BACKWARD_HAS_DW", "BACKWARD_HAS_LIBUNWIND" }
		links { "dw", "dl", "unwind", "pthread" }

	filter "configurations:Debug or configurations:Debug-AS"
		symbols "On"
		defines { "HZ_DEBUG", "_DEBUG", "ACL_ON_ASSERT_ABORT", }

	filter { "system:windows", "configurations:Debug-AS" }	
		sanitize { "Address" }
		flags { "NoRuntimeChecks", "NoIncrementalLink" }

	filter "configurations:Release"
		optimize "On"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "HZ_RELEASE", "NDEBUG", }

	filter { "configurations:Debug or configurations:Debug-AS or configurations:Release" }
		defines {
			"HZ_TRACK_MEMORY",

			"JPH_DEBUG_RENDERER",
			"JPH_FLOATING_POINT_EXCEPTIONS_ENABLED",
			"JPH_EXTERNAL_PROFILE"
		}

	filter "configurations:Dist"
		optimize "On"
		symbols "Off"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "HZ_DIST" }
	
	filter { "configurations:Debug-AS" }
	postbuildcommands {
		'{MKDIR} "%{wks.location}/Hazelnut/DotNet"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Coral.Managed/Coral.Managed.runtimeconfig.json" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.runtimeconfig.json"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Coral.Managed/Build/Debug-AS-%{cfg.system}/Coral.Managed.dll" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.dll"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Coral.Managed/Build/Debug-AS-%{cfg.system}/Coral.Managed.pdb" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.pdb"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Coral.Managed/Build/Debug-AS-%{cfg.system}/Coral.Managed.deps.json" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.deps.json"',
	}

	filter { "configurations:Debug" }
	postbuildcommands {
		'{MKDIR} "%{wks.location}/Hazelnut/DotNet"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Coral.Managed/Coral.Managed.runtimeconfig.json" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.runtimeconfig.json"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Build/Debug/Coral.Managed.dll" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.dll"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Build/Debug/Coral.Managed.pdb" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.pdb"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Build/Debug/Coral.Managed.deps.json" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.deps.json"',
	}

	filter { "configurations:Release" }
	postbuildcommands {
		'{MKDIR} "%{wks.location}/Hazelnut/DotNet"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Coral.Managed/Coral.Managed.runtimeconfig.json" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.runtimeconfig.json"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Build/Release/Coral.Managed.dll" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.dll"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Build/Release/Coral.Managed.pdb" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.pdb"',
		'{COPYFILE} "%{wks.location}/Hazel/vendor/Coral/Build/Release/Coral.Managed.deps.json" "%{wks.location}/Hazelnut/DotNet/Coral.Managed.deps.json"',
	}
