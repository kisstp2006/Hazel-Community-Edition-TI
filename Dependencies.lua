include "./vendor/premake_customization/ordered_pairs.lua"

-- Utility function for converting the first character to uppercase
function firstToUpper(str)
	return (str:gsub("^%l", string.upper))
end

-- Grab Vulkan SDK path
VULKAN_SDK = os.getenv("VULKAN_SDK")

--[[
	If you're adding a new dependency all you have to do to get it linking
	and included is define it properly in the table below, here's some example usage:

	MyDepName = {
		LibName = "my_dep_name",
		LibDir = "some_path_to_dependency_lib_dir",
		IncludeDir = "my_include_dir",
		Windows = { DebugLibName = "my_dep_name_debug" },
		Configurations = "Debug,Release"
	}

	MyDepName - This is just for organizational purposes, it doesn't actually matter for the build process
	LibName - This is the name of the .lib file that you want e.g Hazelnut to link against (you shouldn't include the .lib extension since Linux uses .a)
	LibDir - Indicates which directory the lib file is located in, this can include "%{cfg.buildcfg}" if you have a dedicated Debug / Release directory
	IncludeDir - Pretty self explanatory, the filepath that will be included in externalincludedirs
	Windows - This defines a platform-specific scope for this dependency, anything defined in that scope will only apply for Windows, you can also add one for Linux
	DebugLibName - Use this if the .lib file has a different name in Debug builds (e.g "shaderc_sharedd" vs "shaderc_shared")
	Configurations - Defines a list of configurations that this dependency should be used in, if no Configurations is specified all configs will link and include this dependency (which is what we want in most cases)

	Most of the properties I've listed can be used in either the "global" dependency scope OR in a specific platform scope,
	the only property that doesn't support that is "Configurations" which HAS to be defined in the global scope.

	Of course you can put only SOME properties in a platform scope, and others in the global scope if you want to.

	Naturally I suggest taking a look at existing dependency definitions when adding a new dependency.

	Remember that in most cases you only need to update this list, no need to manually add dependencies to the "links" list or "includedirs" list

	HEADER-ONLY LIBRARIES: If your dependency is header-only you shouldn't specify e.g LibName, just add IncludeDir and it'll be treated like a header-only library

]]--

Dependencies = {
	Vulkan = {
		Windows = {
			LibName = "vulkan-1",
			IncludeDir = "%{VULKAN_SDK}/Include/",
			LibDir = "%{VULKAN_SDK}/Lib/",
			Headless = false
		},
		Linux =  {
			LibName = "vulkan",
			IncludeDir = "%{VULKAN_SDK}/include/",
			LibDir = "%{VULKAN_SDK}/lib/",
			Headless = false
		},
	},
	DirectXCompiler = {
		LibName = "dxcompiler",
		Headless = false
	},
	TBB = {
		Linux = { LibName = "tbb" },
	},
	NvidiaAftermath = {
		LibName = "GFSDK_Aftermath_Lib.x64",
		IncludeDir = "%{wks.location}/Hazel/vendor/NvidiaAftermath/include",
		Windows = { LibDir = "%{wks.location}/Hazel/vendor/NvidiaAftermath/lib/x64/windows/" },
		Linux = { LibDir = "%{wks.location}/Hazel/vendor/NvidiaAftermath/lib/x64/linux/" },
		Headless = false
	},
	Assimp = {
		IncludeDir = "%{wks.location}/Hazel/vendor/assimp/include",
		Windows = { LibName = "assimp-vc143-mt", DebugLibName = "assimp-vc143-mtd", LibDir = "%{wks.location}/Hazel/vendor/assimp/bin/windows/%{cfg.buildcfg}/" },
		Linux = { LibName = "assimp", LibDir = "%{wks.location}/Hazel/vendor/assimp/bin/linux/" },
		Configurations = "Debug,Release",
		Headless = false
	},
	ShaderC = {
		LibName = "shaderc_shared",
		Windows = { DebugLibName = "shaderc_sharedd", },
		IncludeDir = "%{wks.location}/Hazel/vendor/shaderc/include",
		Configurations = "Debug,Release",
		Headless = false
	},
	ShaderCUtil = {
		LibName = "shaderc_util",
		Windows = { DebugLibName = "shaderc_utild", },
		IncludeDir = "%{wks.location}/Hazel/vendor/shaderc/libshaderc_util/include",
		Configurations = "Debug,Release",
		Headless = false
	},
	SPIRVCrossCore = {
		LibName = "spirv-cross-core",
		Windows = { DebugLibName = "spirv-cross-cored", },
		Configurations = "Debug,Release",
		Headless = false
	},
	SPIRVCrossGLSL = {
		LibName = "spirv-cross-glsl",
		Windows = { DebugLibName = "spirv-cross-glsld", },
		Configurations = "Debug,Release",
		Headless = false
	},
	SPIRVTools = {
		LibName = "SPIRV-Tools",
		Windows = { DebugLibName = "SPIRV-Toolsd", },
		Configurations = "Debug,Release",
		Headless = false
	},
	GLFW = {
		-- No need to specify LibDir for GLFW since it's automatically handled by premake
		LibName = "GLFW",
		IncludeDir = "%{wks.location}/Hazel/vendor/GLFW/include",
		Headless = false
	},
	GLM = {
		IncludeDir = "%{wks.location}/Hazel/vendor/glm",
	},
	EnTT = {
		IncludeDir = "%{wks.location}/Hazel/vendor/entt/include",
	},
    Coral = {
		LibName = "Coral.Native",
        IncludeDir = "%{wks.location}/Hazel/vendor/Coral/Coral.Native/Include"
    },
	ImGui = {
		LibName = "ImGui",
		IncludeDir = "%{wks.location}/Hazel/vendor/imgui",
		Headless = false
	},
	ImGuiNodeEditor = {
		IncludeDir = "%{wks.location}/Hazel/vendor/imgui-node-editor",
		Headless = false
	},
	NFDExtended = {
		LibName = "NFD-Extended",
		IncludeDir = "%{wks.location}/Hazel/vendor/NFD-Extended/NFD-Extended/src/include",
		Headless = false
	},
	FastNoise = {
		IncludeDir = "%{wks.location}/Hazel/vendor/FastNoise",
	},
	Farbot = {
		IncludeDir = "%{wks.location}/Hazel/vendor/farbot/include",
	},
	Choc = {
		IncludeDir = "%{wks.location}/Hazel/vendor/choc",
	},
	MagicEnum = {
		IncludeDir = "%{wks.location}/Hazel/vendor/magic_enum/include",
	},
	Box2D = {
		LibName = "Box2D",
		IncludeDir = "%{wks.location}/Hazel/vendor/Box2D/include",
	},
	Tracy = {
		LibName = "Tracy",
		IncludeDir = "%{wks.location}/Hazel/vendor/tracy/tracy/public",
	},
	JoltPhysics = {
		LibName = "JoltPhysics",
		IncludeDir = "%{wks.location}/Hazel/vendor/JoltPhysics/JoltPhysics",
	},
	MSDFAtlasGen = {
		LibName = "msdf-atlas-gen",
		IncludeDir = "%{wks.location}/Hazel/vendor/msdf-atlas-gen/msdf-atlas-gen",
		Headless = false
	},
	MSDFGen = {
		LibName = "msdfgen",
		IncludeDir = "%{wks.location}/Hazel/vendor/msdf-atlas-gen/msdfgen",
		Headless = false
	},
	Freetype = {
		LibName = "freetype",
		Headless = false
	},
	STB = {
		IncludeDir = "%{wks.location}/Hazel/vendor/stb/include",
	},
	YAML_CPP = {
		IncludeDir = "%{wks.location}/Hazel/vendor/yaml-cpp/include",
	},
	WS2 = {
		Windows = { LibName = "ws2_32", },
	},
	Dbghelp = {
		Windows = { LibName = "	Dbghelp" },
	},
	FileWatch = {
		IncludeDir = "%{wks.location}/Hazel/vendor/filewatch/include"
	},
	CDT = {
		IncludeDir = "%{wks.location}/Hazel/vendor/CDT"
	},
	RTM = {
		IncludeDir = "%{wks.location}/Hazel/vendor/rtm/include"
	},
	ACL = {
		IncludeDir = "%{wks.location}/Hazel/vendor/acl/include"
	},
	BackwardCPP = {
		IncludeDir = "%{wks.location}/Hazel/vendor/backward-cpp"
	},
	DSPFilters = {
		LibName = "DSPFilters",
		IncludeDir = "%{wks.location}/Hazel/vendor/DSPFilters/include",
		Headless = false
	},
	MiniaudioCpp = {
		LibName = "MiniaudioCpp",
		IncludeDir = "%{wks.location}/Hazel/vendor/JPLMiniaudioCpp/MiniaudioCpp/MiniaudioCpp/include",
		Headless = false
	},
	miniaudio = {
		IncludeDir = "%{wks.location}/Hazel/vendor/JPLMiniaudioCpp/MiniaudioCpp/MiniaudioCpp/vendor",
		Headless = false
	},
	JPLSpatial = {
		LibName = "JPLSpatial",
		IncludeDir = "%{wks.location}/Hazel/vendor/JPLSpatial/JPLSpatial/Spatialization/include",
		Headless = false
	},
	Hazel_Net = {
		IncludeDir = "%{wks.location}/Net/Hazel-Net/Source"
	},
	Hazel_Net_GNS = {
		IncludeDir = "%{wks.location}/Net/Hazel-Net/vendor/GameNetworkingSockets/include",
		Linux = {
			LibDir = "%{wks.location}/Net/Hazel-Net/vendor/GameNetworkingSockets/bin/Linux/",
			LibName = "GameNetworkingSockets"
		},
	},
	Base64 = {
		IncludeDir = "%{wks.location}/Hazel/vendor/base64/include"
	}
}

-- NOTE(Peter): Probably don't touch these functions unless you know what you're doing (or just ask me if you need help extending them)

function LinkDependency(table, is_debug, target)

	-- Setup library directory
	if table.LibDir ~= nil then
		libdirs { table.LibDir }
	end

	-- Try linking
	local libraryName = nil
	if table.LibName ~= nil then
		libraryName = table.LibName
	end

	if table.DebugLibName ~= nil and is_debug and target == "Windows" then
		libraryName = table.DebugLibName
	end

	if libraryName ~= nil then
		links { libraryName }
		return true
	end

	return false
end

function AddDependencyIncludes(table)
	if table.IncludeDir ~= nil then
		externalincludedirs { table.IncludeDir }
	end
end

function ProcessDependencies(config_name)
	local target = firstToUpper(os.target())

	for key, libraryData in orderedPairs(Dependencies) do

		-- Always match config_name if no Configurations list is specified
		local matchesConfiguration = true

		if config_name ~= nil and libraryData.Configurations ~= nil then
			matchesConfiguration = string.find(libraryData.Configurations, config_name)
		end

		local isDebug = config_name == "Debug"

		if matchesConfiguration then
			local continueLink = true

			-- Process Platform Scope
			if libraryData[target] ~= nil then
				continueLink = not LinkDependency(libraryData[target], isDebug, target)
				AddDependencyIncludes(libraryData[target])
			end

			-- Process Global Scope
			if continueLink then
				LinkDependency(libraryData, isDebug, target)
			end

			AddDependencyIncludes(libraryData)
		end

	end
end

function ProcessDependenciesHeadless(config_name)
	local target = firstToUpper(os.target())

	for key, libraryData in orderedPairs(Dependencies) do

		-- Always match config_name if no Configurations list is specified
		local matchesConfiguration = true

		if config_name ~= nil and libraryData.Configurations ~= nil then
			matchesConfiguration = string.find(libraryData.Configurations, config_name)
		end

		if libraryData.Headless ~= nil then
			matchesConfiguration = libraryData.Headless
		end

		local isDebug = config_name == "Debug"

		if matchesConfiguration then
			local continueLink = true

			-- Process Platform Scope
			if libraryData[target] ~= nil then
				continueLink = not LinkDependency(libraryData[target], isDebug, target)
				AddDependencyIncludes(libraryData[target])
			end

			-- Process Global Scope
			if continueLink then
				LinkDependency(libraryData, isDebug, target)
			end

			AddDependencyIncludes(libraryData)
		end

	end
end

function IncludeDependencies(config_name)
	local target = firstToUpper(os.target())

	for key, libraryData in orderedPairs(Dependencies) do

		-- Always match config_name if no Configurations list is specified
		local matchesConfiguration = true

		if config_name ~= nil and libraryData.Configurations ~= nil then
			matchesConfiguration = string.find(libraryData.Configurations, config_name)
		end

		if matchesConfiguration then
			-- Process Global Scope
			AddDependencyIncludes(libraryData)

			-- Process Platform Scope
			if libraryData[target] ~= nil then
				AddDependencyIncludes(libraryData[target])
			end
		end

	end
end

function IncludeDependenciesHeadless(config_name)
	local target = firstToUpper(os.target())

	for key, libraryData in orderedPairs(Dependencies) do

		-- Always match config_name if no Configurations list is specified
		local matchesConfiguration = true

		if config_name ~= nil and libraryData.Configurations ~= nil then
			matchesConfiguration = string.find(libraryData.Configurations, config_name)
		end

		if libraryData.Headless ~= nil then
			matchesConfiguration = libraryData.Headless
		end

		if matchesConfiguration then
			-- Process Global Scope
			AddDependencyIncludes(libraryData)

			-- Process Platform Scope
			if libraryData[target] ~= nil then
				AddDependencyIncludes(libraryData[target])
			end
		end

	end
end
