#!/bin/sh

export HAZEL_DIR=`realpath .`

echo $HAZEL_DIR
cd Net/Hazel-Server
$_EXEC $HAZEL_DIR/bin/Debug-linux-x86_64/Hazel-Server-Headless/Hazel-Server-Headless /home/studiocherno-qa/Dev/HazelProjects/Genesis3D $@
