project "Hazel-Launcher"
	kind "ConsoleApp"
	language "C++"
	cppdialect "C++20"
	staticruntime "off"
	targetname "Hazel-Launcher"
	
	targetdir ("../bin/" .. outputdir .. "/%{prj.name}")
	objdir ("../bin-int/" .. outputdir .. "/%{prj.name}")
	
	defines 
	{
		"GLM_FORCE_DEPTH_ZERO_TO_ONE"
	}
	
	files 
	{ 
		"src/**.h", 
		"src/**.c", 
		"src/**.hpp", 
		"src/**.cpp",

		"../Hazel/vendor/yaml-cpp/src/**.cpp",
		"../Hazel/vendor/yaml-cpp/src/**.h",
		"../Hazel/vendor/yaml-cpp/include/**.h",

		-- Include tiering serialization
		"../Hazel/src/Hazel/Tiering/TieringSerializer.h",
		"../Hazel/src/Hazel/Tiering/TieringSerializer.cpp",
		"../Hazel/src/Hazel/Core/ApplicationSettings.h",
		"../Hazel/src/Hazel/Core/ApplicationSettings.cpp",
	}
	
	includedirs 
	{
		"src",
		"../Hazel/src",
		"../Hazel/vendor"
	}

	filter "system:windows"
		systemversion "latest"
	
		defines 
		{ 
			"HZ_PLATFORM_WINDOWS",
			"WL_PLATFORM_WINDOWS"
		}

	filter "system:linux"
		defines { "HZ_PLATFORM_LINUX", "WL_PLATFORM_LINUX", "__EMULATE_UUID", "BACKWARD_HAS_DW", "BACKWARD_HAS_LIBUNWIND" }
		links { "dw", "dl", "unwind", "pthread" }

		result, err = os.outputof("pkg-config --libs gtk+-3.0")
		linkoptions { result }

	filter "configurations:Debug or configurations:Debug-AS"
		symbols "on"
	
		defines 
		{
			"HZ_DEBUG",
			"WL_DEBUG"
		}
	
        ProcessDependencies("Debug")

	filter "configurations:Release"
		optimize "On"
        vectorextensions "AVX2"
        isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
	
		defines 
		{
			"HZ_RELEASE",
			"WL_RELEASE"
		}

		ProcessDependencies("Release")

	filter "configurations:Dist"
		kind "WindowedApp"
		optimize "On"
		symbols "Off"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "HZ_DIST" }

		defines 
		{
			"HZ_DIST",
			"WL_DIST"
		}

        ProcessDependencies("Dist")
