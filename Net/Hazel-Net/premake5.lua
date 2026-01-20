project "Hazel-Net"
	kind "StaticLib"

	targetdir ("%{wks.location}/bin/" .. outputdir .. "/%{prj.name}")
	objdir ("%{wks.location}/bin-int/" .. outputdir .. "/%{prj.name}")

	files { "Source/**.h", "Source/**.cpp" }

	includedirs
	{
		"Source",

		"vendor/GameNetworkingSockets/include",

		"%{wks.location}/Hazel/src",
		"%{wks.location}/Hazel/vendor",
	}

	IncludeDependencies()

	filter "system:windows"
		systemversion "latest"
		defines { "HZ_PLATFORM_WINDOWS" }

		files { "Platform/Windows/**.h", "Platform/Windows/**.cpp" }
		includedirs { "Platform/Windows" }
		links { "Ws2_32.lib" }

    filter "system:linux"
		defines { "HZ_PLATFORM_LINUX" }
		files { "Platform/Linux/**.h", "Platform/Linux/**.cpp" }
		includedirs { "Platform/Linux" }

	filter { "system:windows", "configurations:Debug" }	
		links
		{
			"vendor/GameNetworkingSockets/bin/Windows/Debug/GameNetworkingSockets.lib"
		}

	filter { "system:windows", "configurations:Release or configurations:Dist" }	
		links
		{
			"vendor/GameNetworkingSockets/bin/Windows/Release/GameNetworkingSockets.lib"
		}

	filter "configurations:Debug"
		symbols "On"
		defines { "HZ_DEBUG", }

	filter "configurations:Release"
		optimize "On"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "HZ_RELEASE" }

	filter "configurations:Debug or configurations:Release"
		defines {
			"HZ_TRACK_MEMORY"
		}

	filter "configurations:Dist"
		defines { "HZ_DIST" }
		optimize "On"
		symbols "Off"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }