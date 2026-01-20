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

echo $HAZEL_DIR

if [ -n "${BUILD_CONFIG+set}" ]
	then
		true
	else
		export BUILD_CONFIG=Debug
fi

if [ -n "${VULKAN_SDK+set}" ]
	then
		true
	else
		export VULKAN_SDK=$(realpath $HAZEL_DIR/Hazel/vendor/VulkanSDK/x86_64)
fi

export LD_LIBRARY_PATH="$LD_LIBRARY_PATH:$VULKAN_SDK/lib:$HAZEL_DIR/Hazel/vendor/assimp/bin/linux:$HAZEL_DIR/Hazel/vendor/NvidiaAftermath/lib/x64/linux"

cd $HAZEL_DIR/Hazelnut
$_EXEC $HAZEL_DIR/bin/$BUILD_CONFIG-linux-x86_64/Hazelnut/Hazelnut $@
