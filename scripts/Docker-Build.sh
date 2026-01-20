#!/bin/sh

# TODO(Emily): This file does not respect `HAZEL_DIR` atm.

set -e

NAME=hazel:latest

if [ -n "${BUILD_CONFIG+set}" ]
	then
		true
	else
		export BUILD_CONFIG=Debug
fi

if [ -n "${ARCH+set}" ]
	then
		true
	else
		export ARCH=$(uname -m)
fi

if [ -n "${VULKAN_VER+set}" ]
	then
		true
	else
		export VULKAN_VER=1.3.283.0
fi

docker build --build-arg BUILD_CONFIG=$BUILD_CONFIG --build-arg VULKAN_VER=$VULKAN_VER -t $NAME "$@" .

# Copy out the artifacts we want to keep
mkdir -p bin/$ARCH/bin
mkdir -p Hazelnut/Resources/Scripts
mkdir -p Hazelnut/SandboxProject/Assets/Scripts/Binaries
IMG=$(docker create $NAME)
WKS=$IMG:/workspace
	docker cp $WKS/bin/$BUILD_CONFIG-linux-$ARCH/Hazelnut/Hazelnut bin/Hazelnut
	docker cp $WKS/bin/$BUILD_CONFIG-linux-$ARCH/Hazel-Launcher/Hazel-Launcher bin/Hazel-Launcher
	docker cp $WKS/bin/$BUILD_CONFIG-linux-$ARCH/Hazel-Runtime/Hazel-Runtime bin/Hazel-Runtime

	docker cp $WKS/$VULKAN_VER/$ARCH/lib/libdxcompiler.so bin/
	docker cp $WKS/$VULKAN_VER/$ARCH/bin/dxc bin/$ARCH/bin/
	docker cp $WKS/$VULKAN_VER/$ARCH/bin/dxc-3.7 bin/$ARCH/bin/
	docker cp $WKS/Hazel/vendor/NvidiaAftermath/lib/x64/linux/libGFSDK_Aftermath_Lib.so bin/
	docker cp $WKS/Hazel/vendor/NvidiaAftermath/lib/x64/linux/libGFSDK_Aftermath_Lib.x64.so bin/
	docker cp $WKS/Hazel/vendor/assimp/bin/linux/libassimp.so bin/
	docker cp $WKS/Hazel/vendor/assimp/bin/linux/libassimp.so.5 bin/

	docker cp $WKS/Hazelnut/DotNet Hazelnut/DotNet
	docker cp $WKS/Hazelnut/Resources/Scripts/Hazel-ScriptCore.dll Hazelnut/Resources/Scripts/Hazel-ScriptCore.dll

	docker cp $WKS/Hazelnut/SandboxProject/Assets/Scripts/Binaries/Sandbox.dll Hazelnut/SandboxProject/Assets/Scripts/Binaries/Sandbox.dll
docker rm $IMG
