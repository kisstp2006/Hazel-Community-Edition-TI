#!/bin/sh

set -e

if [ -n "${BUILD_CONFIG+set}" ]
	then
		true
	else
		export BUILD_CONFIG_MANAGED=Debug
fi

premake5 vs2022
dotnet build -c $BUILD_CONFIG_MANAGED --property WarningLevel=0 Sandbox.sln