#!/bin/sh
set -eu

case "$1" in
    talker|listener) role="$1" ;;
    *) exit 2 ;;
esac
export STARRY_HOST_PORT="$4" STARRY_GUEST_PORT="$5"
export AMENT_PREFIX_PATH=/opt/ros/humble
export LD_LIBRARY_PATH=/opt/ros/humble/lib:/opt/ros/humble/lib/aarch64-linux-gnu:/lib/aarch64-linux-gnu:/usr/lib/aarch64-linux-gnu
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp CYCLONEDDS_URI=file:///opt/starry-demo/interop.xml
export ROS_HOME=/tmp/ros-interop ROS_LOG_DIR=/tmp/ros-interop RCUTILS_COLORIZED_OUTPUT=0 ROS_DOMAIN_ID=57
mkdir -p "$ROS_LOG_DIR"
printf 'ROS2_INTEROP_READY\n'
/opt/ros/humble/lib/starry_ros2_demo/"$role" "$2" "$3"
printf 'ROS2_INTEROP_GUEST_PASS\n'
