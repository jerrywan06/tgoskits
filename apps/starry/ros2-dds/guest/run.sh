#!/bin/sh
# Parameters: samples, rounds, subscribers, payload bytes, QoS, period, sensor, timeout.
set -eu
trap 'echo STARRY_ROS2_FAILED' EXIT
count=${1:-32}
rounds=${2:-1}
export STARRY_SUBSCRIBERS=${3:-1} STARRY_PAYLOAD_BYTES=${4:-0}
export STARRY_QOS=${5:-reliable} STARRY_PERIOD_MS=${6:-20}
if [ "${7:-none}" != none ]; then export STARRY_SENSOR="$7"; fi
timeout=${8:-45}
export AMENT_PREFIX_PATH=/opt/ros/humble
export LD_LIBRARY_PATH=/opt/ros/humble/lib:/opt/ros/humble/lib/aarch64-linux-gnu:/lib/aarch64-linux-gnu:/usr/lib/aarch64-linux-gnu
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
export RCUTILS_COLORIZED_OUTPUT=0
nodes=/opt/ros/humble/lib/starry_ros2_demo
round=1
while [ "$round" -le "$rounds" ]; do
    export ROS_DOMAIN_ID=$((6 + round % 30))
    export STARRY_LISTENER_PORT=$((10000 + 2 * (round % 8000)))
    export STARRY_TALKER_PORT=$((STARRY_LISTENER_PORT + 1))
    logdir="/tmp/ros2-$$-$round"
    mkdir "$logdir"
    export ROS_HOME="$logdir" ROS_LOG_DIR="$logdir"
    echo "ROS2_START round=$round count=$count subscribers=$STARRY_SUBSCRIBERS"
    CYCLONEDDS_URI=file:///opt/starry-demo/listener.xml "$nodes/listener" "$count" "$timeout" >"$logdir/listener" 2>&1 &
    listener=$!
    CYCLONEDDS_URI=file:///opt/starry-demo/talker.xml "$nodes/talker" "$count" "$timeout" >"$logdir/talker" 2>&1 &
    talker=$!
    tx=0
    rx=0
    wait "$talker" || tx=$?
    wait "$listener" || rx=$?
    cat "$logdir/talker" "$logdir/listener"
    echo "talker_exit=$tx listener_exit=$rx"
    test "$tx" = 0 && test "$rx" = 0 || exit 1
    grep -Fxq "SERVICE_RESPONSE success=1 received=$count" "$logdir/talker"
    grep -Fxq "TALKER_PASS count=$count" "$logdir/talker"
    grep -Fxq "LISTENER_PASS count=$count" "$logdir/listener"
    echo "STARRY_ROS2_PASS count=$count"
    round=$((round + 1))
done
trap - EXIT
echo STARRY_ROS2_PASSED
