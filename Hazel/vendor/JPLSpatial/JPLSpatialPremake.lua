project "JPLSpatial"
    kind "StaticLib"
    language "C++"
    cppdialect "C++20"
    staticruntime "off"

    targetdir ("bin/" .. outputdir .. "/%{prj.name}")
	objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

    files {
		"JPLSpatial/Spatialization/src/**.h",
		"JPLSpatial/Spatialization/src/**.inl",
		"JPLSpatial/Spatialization/src/**.cpp",
		"JPLSpatial/Spatialization/include/**.h",
	}

	includedirs {
		"JPLSpatial/Spatialization/include",
	}

    defines
    {
        "BUILD_TESTING=OFF",
        "JPL_FETCH_DEPS=OFF"
    }

    filter "not configurations:Debug"
        defines { "NDEBUG" }

    filter "system:windows" 
		systemversion "latest"
		cppdialect "C++20"

	filter "system:linux"
		pic "On"
		systemversion "latest"
		cppdialect "C++20"

	filter "configurations:Debug"
		runtime "Debug"
		symbols "on"
		
	filter "configurations:Release"
		runtime "Release"
		optimize "speed"
        vectorextensions "AVX2"
		
	filter "configurations:Dist"
		runtime "Release"
        optimize "speed"
        symbols "off"
        vectorextensions "AVX2"