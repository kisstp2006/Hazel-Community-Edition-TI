#!/bin/sh

set -x
set -e

# Thanks to https://stackoverflow.com/a/11114547/13771204
SCRIPT=$(realpath "$0")
SCRIPTPATH=$(dirname "$SCRIPT")

if [ -n "${HAZEL_DIR+set}" ]
	then
		true
	else
		export HAZEL_DIR=$(realpath $SCRIPTPATH/..)
fi

if [ -n "${BUILD_CONFIG+set}" ]
	then
		true
	else
		export BUILD_CONFIG=Release
fi

if [ -n "${VULKAN_SDK+set}" ]
	then
		true
	else
		export VULKAN_SDK=$(realpath $HAZEL_DIR/Hazel/vendor/VulkanSDK/x86_64)
fi

if [ -n "${PREMAKE+set}" ]
	then
		true
	else
		export PREMAKE=premake5
fi

if [ -n "${DOTNET+set}" ]
	then
		true
	else
		export DOTNET=dotnet
fi

# Build Coral.Managed and Script Core
	$PREMAKE vs2022 --file=$HAZEL_DIR/Hazel-ScriptCore/premake5-dotnet.lua
	$DOTNET build -c $BUILD_CONFIG $HAZEL_DIR/Hazel-ScriptCore/Hazel-ScriptCore.sln

# Copy Coral Files
	CORAL_DIR=$HAZEL_DIR/Hazel/vendor/Coral
	HAZELNUT_DIR=$HAZEL_DIR/Hazelnut
	DOTNET_DIR=$HAZELNUT_DIR/DotNet

	mkdir -p $DOTNET_DIR

# Build Sandbox
	$PREMAKE vs2022 --file=$HAZEL_DIR/Hazelnut/SandboxProject/premake5.lua
	$DOTNET build -c $BUILD_CONFIG --property WarningLevel=0 $HAZEL_DIR/Hazelnut/SandboxProject/Sandbox.sln

# Build Hazel
	$PREMAKE gmake2 --cc=clang --verbose --file=$HAZEL_DIR/premake5.lua
	make -j 8 -C $HAZEL_DIR config=$(echo "$BUILD_CONFIG" | tr '[:upper:]' '[:lower:]') "$@"
