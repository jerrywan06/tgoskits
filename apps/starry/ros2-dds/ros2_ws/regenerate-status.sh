#!/usr/bin/env bash
# Regenerate the portable C++ sources used by the stand-alone Cyclone DDS build.
set -euo pipefail
workspace=$(cd "$(dirname "$0")" && pwd)
pkg="$workspace/src/starry_ros2_demo"
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
rosidl generate -o "$tmp" -t cpp -ts introspection_cpp starry_ros2_demo "$pkg:msg/DeviceStatus.msg"
out="$pkg/generated/starry_ros2_demo/msg/detail"
mkdir -p "$out"
cp "$tmp/cpp/msg/detail/device_status__struct.hpp" "$tmp/cpp/msg/detail/device_status__traits.hpp" "$out/"
cp "$tmp/introspection_cpp/msg/detail/device_status__type_support.cpp" "$out/"
