#!/usr/bin/env bash
# Build native Linux peers using the project's node sources and pinned amd64 ROS packages.
set -eu
project=$(cd "$(dirname "$0")/.." && pwd)
work=$(realpath -m "${1:-$project/../../../target/ros2-dds/host-interop}")
python3 "$project/scripts/fetch-arm64-sdk.py" --native-humble "$work"
prefix="$work/sysroot/opt/ros/humble"
export LD_LIBRARY_PATH="$prefix/lib:$prefix/lib/x86_64-linux-gnu:$work/sysroot/usr/lib/x86_64-linux-gnu:$work/sysroot/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export CROSS_CXX="${CXX:-g++}"
unset CROSS_GCC_SYSROOT
"$project/ros2_ws/cross-build.sh" "$work/sysroot" "$work/bin"
