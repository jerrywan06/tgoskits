#!/usr/bin/env bash
# Compile against the Jammy/Humble AArch64 SDK extracted by fetch-arm64-sdk.py.
set -euo pipefail
if (( $# != 1 && $# != 2 )); then
  echo "usage: $0 ARM64_SYSROOT [OUTPUT_DIR]" >&2
  exit 2
fi
sysroot=$(realpath "$1")
output_dir=${2:-$sysroot/opt/ros/humble/lib/starry_ros2_demo}
src=$(cd "$(dirname "$0")"/src/starry_ros2_demo/src && pwd)
prefix="$sysroot/opt/ros/humble"
compiler=${CROSS_CXX:-aarch64-linux-gnu-g++}
compiler_args=(-std=c++17 -O2 -pthread -DSTARRY_STATIC_INTROSPECTION -I"$src/../generated")
if [[ -n ${CROSS_GCC_SYSROOT:-} ]]; then
  compiler_args+=("--sysroot=$CROSS_GCC_SYSROOT")
fi
compiler_args+=(-isystem "$prefix/include")
# Humble packages place their exported headers in include/<pkg>/<pkg>.
for path in "$prefix"/include/*; do
  if [[ -d "$path/${path##*/}" ]]; then compiler_args+=(-isystem "$path"); fi
done
if [[ ! -f "$prefix/include/rclcpp/rclcpp/rclcpp.hpp" ]]; then
  echo "ROS 2 AArch64 headers are missing under $prefix" >&2
  exit 2
fi
link_args=(-L"$prefix/lib")
for path in "$prefix/lib" "$prefix/lib/aarch64-linux-gnu" "$sysroot/usr/lib/aarch64-linux-gnu" "$sysroot/lib/aarch64-linux-gnu"; do
  link_args+=("-Wl,-rpath-link,$path")
done
link_args+=(-lrclcpp -lrosidl_typesupport_introspection_cpp -lrosidl_runtime_c -lsensor_msgs__rosidl_typesupport_cpp -lstd_msgs__rosidl_typesupport_cpp -lstd_srvs__rosidl_typesupport_cpp
            -llibstatistics_collector -lstatistics_msgs__rosidl_typesupport_cpp
            -lrcl -lrmw -ltracetools -lrcutils)
status_source="$src/../generated/starry_ros2_demo/msg/detail/device_status__type_support.cpp"
mkdir -p "$output_dir"
for node in listener talker; do
  "$compiler" "${compiler_args[@]}" "$src/$node.cpp" "$status_source" "${link_args[@]}" -o "$output_dir/$node"
done
file "$output_dir/listener" "$output_dir/talker"
