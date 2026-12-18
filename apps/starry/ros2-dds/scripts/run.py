#!/usr/bin/env python3
"""Run the ROS 2 workload in TGOSKits and verify actual guest messages and receipts."""
import argparse
import math
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from ros2_app import WORKSPACE, load_config, render_config, xtask


def validate_round(args, round_no, output):
    text = output.decode("utf-8", errors="replace")
    lines = set(text.splitlines())
    count = args.count

    def require(line):
        if line not in lines:
            raise RuntimeError(f"round {round_no}: missing {line}")

    require("SERVICE_READY success=0 received=0")
    require(f"SERVICE_REPLY success=1 received={count}")
    require(f"SERVICE_RESPONSE success=1 received={count}")
    require("talker_exit=0 listener_exit=0")
    require(f"STARRY_ROS2_PASS count={count}")
    if not args.payload_bytes:
        expected = list(range(1, count + 1))
        for direction in ("SENT", "RECEIVED"):
            samples = re.findall(rf"^{direction} (\d+)$", text, re.M)
            if [int(value) for value in samples] != expected:
                raise RuntimeError(f"round {round_no}: incomplete or unordered {direction} sequence")
    for index in range(1, args.subscribers + 1):
        node = "starry_listener" if index == 1 else f"starry_listener_{index}"
        require(f"SUBSCRIBER_RECEIPT id={index} success=1 received={count}")
        require(f"SUBSCRIBER_PASS id={index} node={node} count={count}")
        if args.sensor != "none":
            kind = {"imu": "sensor_msgs/msg/Imu", "image": "sensor_msgs/msg/Image",
                    "status": "starry_ros2_demo/msg/DeviceStatus"}[args.sensor]
            require(f"SENSOR_PASS id={index} type={kind} count={count}")
        if args.payload_bytes:
            prefix = (f"BENCHMARK id={index} subscribers={args.subscribers} qos={args.qos} "
                      f"payload_bytes={args.payload_bytes} count={count} ")
            entries = [line for line in text.splitlines() if line.startswith(prefix)]
            if len(entries) != 1:
                raise RuntimeError(f"round {round_no}: expected one benchmark for subscriber {index}")
            fields = dict(pair.split("=", 1) for pair in entries[0].split()[1:])
            values = [float(fields[name]) for name in
                      ("elapsed_ms", "messages_per_s", "bytes_per_s", "mean_us", "p95_us", "p99_us")]
            if not all(math.isfinite(value) and value >= 0 for value in values) or values[-1] < values[-2]:
                raise RuntimeError(f"round {round_no}: invalid statistics for subscriber {index}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--count", type=int, default=32)
    parser.add_argument("--node-timeout", type=int, default=75)
    parser.add_argument("--rounds", type=int, default=1)
    parser.add_argument("--subscribers", type=int, choices=[1, 3], default=1)
    parser.add_argument("--qos", choices=["reliable", "best_effort"], default="reliable")
    parser.add_argument("--period-ms", type=int, default=20, help="interval between sends")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--payload-bytes", type=int, default=0,
                      help="16..16384 bytes, including sequence and monotonic timestamp")
    mode.add_argument("--sensor", choices=["image", "imu", "status"], default="none")
    parser.add_argument("--log", type=Path, default=WORKSPACE / "target/ros2-dds/logs/run.log")
    args = parser.parse_args()
    if args.payload_bytes and not 16 <= args.payload_bytes <= 16384:
        parser.error("payload size must be 16..16384 bytes")
    if not 0 <= args.period_ms <= 3600000:
        parser.error("period must be between 0 and 3600000 ms")
    if args.rounds < 1 or not 1 <= args.count <= 100000 or not 1 <= args.node_timeout <= 3600:
        parser.error("rounds must be positive, count within 1..100000 and node timeout within 1..3600")
    if (args.count - 1) * args.period_ms >= args.node_timeout * 1000:
        parser.error("increase --node-timeout to cover the requested send interval")

    config = load_config()
    config["timeout"] = 90 + args.rounds * (args.node_timeout + 5)
    config["shell_check_steps"][0]["shell_cmd"] = (
        f"sh /opt/starry-demo/run.sh {args.count} {args.rounds} {args.subscribers} "
        f"{args.payload_bytes} {args.qos} {args.period_ms} {args.sensor} {args.node_timeout}"
    )
    args.log.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as directory, args.log.open("wb") as log:
        profile = Path(directory) / "qemu-aarch64-demo.toml"
        profile.write_text(render_config(config))
        print(f"Starting StarryOS. Build and UART log: {args.log}", flush=True)
        result = subprocess.run(xtask(profile), cwd=WORKSPACE, stdout=log, stderr=subprocess.STDOUT)
        if result.returncode:
            raise RuntimeError(f"xtask failed ({result.returncode}), see {args.log}")
    data = re.sub(rb"\x1b\[[0-9;]*[A-Za-z]", b"", args.log.read_bytes()).replace(b"\r", b"")
    rounds = re.split(rb"(?m)^ROS2_START round=", data)[1:]
    if len(rounds) != args.rounds:
        raise RuntimeError(f"expected {args.rounds} UART rounds, found {len(rounds)} in {args.log}")
    for number, output in enumerate(rounds, 1):
        validate_round(args, number, output)
    print(f"PASS {args.rounds} rounds, {args.count} samples, {args.subscribers} subscribers: {args.log}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError, KeyError) as error:
        sys.exit(str(error))
