#!/bin/sh
# Run two ROS 2 processes in the current OS and preserve their complete stdout.
set -eu
if [ "$#" -lt 1 ] || [ "$#" -gt 3 ]; then
  echo "usage: $0 BINARY_DIR [count [timeout_seconds]]" >&2
  exit 2
fi
bin_dir=$1
count=${2:-10}
timeout_seconds=${3:-30}
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
log_dir=${NODE_LOG_DIR:-$(mktemp -d)}
mkdir -p "$log_dir"
export ROS_DOMAIN_ID=${ROS_DOMAIN_ID:-74}
export RMW_IMPLEMENTATION=${RMW_IMPLEMENTATION:-rmw_fastrtps_cpp}
export FASTRTPS_DEFAULT_PROFILES_FILE=${FASTRTPS_DEFAULT_PROFILES_FILE:-$script_dir/../ros2_ws/src/starry_ros2_demo/udp-loopback.xml}
export ROS_LOG_DIR=${ROS_LOG_DIR:-$log_dir/ros}
mkdir -p "$ROS_LOG_DIR"
[ -r "$FASTRTPS_DEFAULT_PROFILES_FILE" ] || { echo "missing Fast DDS profile" >&2; exit 2; }
[ -x "$bin_dir/listener" ] && [ -x "$bin_dir/talker" ] || { echo "missing ROS node binaries" >&2; exit 2; }

listener_pid=
cleanup() {
  if [ -n "$listener_pid" ]; then
    kill "$listener_pid" 2>/dev/null || :
    wait "$listener_pid" 2>/dev/null || :
  fi
}
trap cleanup EXIT
trap 'exit 130' INT TERM
echo "arch=$(uname -m) kernel=$(uname -s) distro=${ROS_DISTRO:-unknown} rmw=$RMW_IMPLEMENTATION domain=$ROS_DOMAIN_ID"
echo "count=$count timeout_seconds=$timeout_seconds"
"$bin_dir/listener" "$count" "$timeout_seconds" >"$log_dir/listener.log" 2>&1 &
listener_pid=$!
talker_status=0
"$bin_dir/talker" "$count" "$timeout_seconds" >"$log_dir/talker.log" 2>&1 || talker_status=$?
if [ "$talker_status" -ne 0 ]; then
  kill "$listener_pid" 2>/dev/null || :
fi
listener_status=0
wait "$listener_pid" || listener_status=$?
listener_pid=
cat "$log_dir/listener.log" "$log_dir/talker.log"
echo "listener_exit=$listener_status talker_exit=$talker_status"
[ "$listener_status" -eq 0 ] && [ "$talker_status" -eq 0 ] || exit 1
grep -Fxq "LISTENER_PASS count=$count" "$log_dir/listener.log"
grep -Fxq "TALKER_PASS count=$count" "$log_dir/talker.log"
grep -Fxq "SERVICE_RESPONSE success=1 received=$count" "$log_dir/talker.log"
echo "TOPIC_AND_SERVICE_PASS count=$count"
