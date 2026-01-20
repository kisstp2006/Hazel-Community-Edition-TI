project "Hazel-Server"
	kind "ConsoleApp"

	targetdir ("%{wks.location}/bin/" .. outputdir .. "/%{prj.name}")
	objdir ("%{wks.location}/bin-int/" .. outputdir .. "/%{prj.name}")

	links  { "Hazel", "Hazel-Net" }

	defines  { "GLM_FORCE_DEPTH_ZERO_TO_ONE", }

	files { "Source/**.h", "Source/**.cpp" }

	includedirs
	{
		"Source",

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

		postbuildcommands {
			'{COPY} "%{wks.location}/Hazel/vendor/NvidiaAftermath/lib/x64/windows/GFSDK_Aftermath_Lib.x64.dll" "%{cfg.targetdir}"',
		}

   	filter "system:linux"
		defines { "HZ_PLATFORM_LINUX" }
		files { "Platform/Linux/**.h", "Platform/Linux/**.cpp" }
		includedirs { "Platform/Linux" }
		links {
			"Hazel-Net",
			"GameNetworkingSockets"	
		}

	filter { "system:windows", "configurations:Debug or configurations:Debug-AS" }	
		postbuildcommands {
			'{COPY} "%{wks.location}/Hazel/vendor/assimp/bin/windows/Debug/assimp-vc143-mtd.dll" "%{cfg.targetdir}"',
			'{COPY} "%{wks.location}/Net/Hazel-Net/vendor/GameNetworkingSockets/bin/Windows/Debug/GameNetworkingSockets.dll" "%{cfg.targetdir}"',
			'{COPY} "%{wks.location}/Net/Hazel-Net/vendor/GameNetworkingSockets/bin/Windows/Debug/libprotobufd.dll" "%{cfg.targetdir}"',
			'{COPY} "%{wks.location}/Net/Hazel-Net/vendor/GameNetworkingSockets/bin/Windows/Debug/libcrypto-3-x64.dll" "%{cfg.targetdir}"',
		}


	filter { "system:windows", "configurations:Release or configurations:Dist" }	
		postbuildcommands {
			'{COPY} "%{wks.location}/Hazel/vendor/assimp/bin/windows/Release/assimp-vc143-mt.dll" "%{cfg.targetdir}"',
			'{COPY} "%{wks.location}/Net/Hazel-Net/vendor/GameNetworkingSockets/bin/Windows/Release/GameNetworkingSockets.dll" "%{cfg.targetdir}"',
			'{COPY} "%{wks.location}/Net/Hazel-Net/vendor/GameNetworkingSockets/bin/Windows/Release/libprotobuf.dll" "%{cfg.targetdir}"',
			'{COPY} "%{wks.location}/Net/Hazel-Net/vendor/GameNetworkingSockets/bin/Windows/Release/libcrypto-3-x64.dll" "%{cfg.targetdir}"',
		}

	filter "configurations:Debug or configurations:Debug-AS"
		symbols "On"
		defines { "HZ_DEBUG", }

		ProcessDependencies("Debug")

	filter "configurations:Release"
		optimize "On"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "HZ_RELEASE" }

		ProcessDependencies("Release")

	filter "configurations:Debug or configurations:Release"
		defines {
			"HZ_TRACK_MEMORY"
		}

	filter "configurations:Debug or configurations:Release"
		defines {
			"HZ_TRACK_MEMORY",
			
            "JPH_DEBUG_RENDERER",
            "JPH_FLOATING_POINT_EXCEPTIONS_ENABLED",
            "JPH_EXTERNAL_PROFILE"
		}

	filter "configurations:Dist"
		defines { "HZ_DIST" }
		optimize "On"
		symbols "Off"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }

	filter "system:linux"
		defines { "HZ_PLATFORM_LINUX", "__EMULATE_UUID", "BACKWARD_HAS_DW", "BACKWARD_HAS_LIBUNWIND" }
		links { "dw", "dl", "unwind", "pthread" }

		result, err = os.outputof("pkg-config --libs gtk+-3.0")
		linkoptions { result }