#!/bin/sh

set -e

if [ -n "${HAZEL_DIR+set}" ]
	then
		true
	else
		export HAZEL_DIR=$(realpath .)
fi

if [ -n "${BUILD_CONFIG+set}" ]
	then
		true
	else
		export BUILD_CONFIG=Debug
		export BUILD_CONFIG_MANAGED=Debug
fi

# Build Coral.Managed, Hazel-ScriptCore, and SandboxProject
	CORAL_DIR=$HAZEL_DIR/Hazel/vendor/Coral
	HAZELNUT_DIR=$HAZEL_DIR/Hazelnut
	DOTNET_DIR=$HAZELNUT_DIR/DotNet
	
	premake5 vs2022 --file=$CORAL_DIR/premake5-managed-external.lua
	dotnet build -c $BUILD_CONFIG_MANAGED --property WarningLevel=0 $CORAL_DIR/CoralManaged.sln

	premake5 vs2022 --file=Hazel-ScriptCore/premake5-dotnet.lua
	dotnet build -c $BUILD_CONFIG_MANAGED --property WarningLevel=0 Hazel-ScriptCore/Hazel-ScriptCore.sln

	premake5 vs2022 --file=Hazelnut/SandboxProject/premake5.lua
	dotnet build -c $BUILD_CONFIG --property WarningLevel=0 Hazelnut/SandboxProject/Sandbox.sln

# Copy Coral Files
	mkdir -p $DOTNET_DIR

	cp $CORAL_DIR/Coral.Managed/Coral.Managed.runtimeconfig.json $DOTNET_DIR/Coral.Managed.runtimeconfig.json
	cp $CORAL_DIR/Build/$BUILD_CONFIG_MANAGED/Coral.Managed.dll $DOTNET_DIR/Coral.Managed.dll
	cp $CORAL_DIR/Build/$BUILD_CONFIG_MANAGED/Coral.Managed.pdb $DOTNET_DIR/Coral.Managed.pdb
	cp $CORAL_DIR/Build/$BUILD_CONFIG_MANAGED/Coral.Managed.deps.json $DOTNET_DIR/Coral.Managed.deps.json

