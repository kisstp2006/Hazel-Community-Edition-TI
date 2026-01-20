#!/bin/sh

export HAZEL_DIR=`realpath .`
export VULKAN_SDK=`realpath Hazel/vendor/VulkanSDK/x86_64`
export LD_LIBRARY_PATH="$VULKAN_SDK/lib:$HAZEL_DIR/Hazel/vendor/assimp/bin/linux:$HAZEL_DIR/Hazel/vendor/NvidiaAftermath/lib/x64/linux"

echo $HAZEL_DIR
cd Net/Hazel-Server
$_EXEC $HAZEL_DIR/bin/Debug-linux-x86_64/Hazel-Server/Hazel-Server $@
