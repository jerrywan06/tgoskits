#!/usr/bin/env bash
# Supply an AArch64 ROS 2 overlay for the Starry app runner.
set -euo pipefail
app=${STARRY_APP_DIR:?}
work=${STARRY_WORKSPACE:?}/target/ros2-dds
overlay=${STARRY_OVERLAY_DIR:?}
[[ ${STARRY_ARCH:?} == aarch64 ]] || { echo "ros2-dds needs an AArch64 guest" >&2; exit 2; }

cd "$app"
mkdir -p "$work" "$overlay/opt/starry-demo"
# The SDK and cross compiler are private to this app. Never source host ROS.
exec 9>"$work/build.lock"
flock 9
inputs=(
    scripts/arm64-packages.lock scripts/jammy-cross-amd64.lock
    scripts/fetch-arm64-sdk.py scripts/stage-arm64-runtime.py
    prebuild.sh ros2_ws/cross-build.sh
)
# Cache only a fully assembled runtime, keyed by the node and SDK inputs.
fingerprint=$(
    { sha256sum "${inputs[@]}"; find ros2_ws/src -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum; } |
        sha256sum | cut -d ' ' -f1
)
runtime="$work/runtime-$fingerprint"
if [[ ! -d "$runtime" ]]; then
    stage=$(mktemp -d "$work/build.XXXXXXXX")
    trap 'rm -rf -- "$stage"' EXIT
    python3 scripts/fetch-arm64-sdk.py "$work"
    python3 scripts/fetch-arm64-sdk.py --cross-toolchain "$work"
    export CROSS_GCC_SYSROOT="$work/cross"
    export CROSS_CXX="$work/cross/usr/bin/aarch64-linux-gnu-g++"
    export LD_LIBRARY_PATH="$work/cross/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    ros2_ws/cross-build.sh "$work/sysroot"
    python3 scripts/stage-arm64-runtime.py "$work/sysroot" "$stage/runtime"
    mv "$stage/runtime" "$runtime"
fi
cp -a "$runtime/." "$overlay/"
install -m 0644 "$app"/guest/*.xml "$app"/guest/*.sh "$overlay/opt/starry-demo/"
