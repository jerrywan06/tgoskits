#!/usr/bin/env python3
"""Run an amd64 Linux ROS node against the AArch64 TGOSKits StarryOS app."""
import argparse
import os
from pathlib import Path
import re
import selectors
import signal
import socket
import subprocess
import sys
import tempfile
import time

from ros2_app import APP, WORKSPACE, load_config, render_config, xtask as xtask_command

BUILD = WORKSPACE / "target/ros2-dds/host-interop"
ANSI = re.compile(rb"\x1b\[[0-?]*[ -/]*[@-~]")


def free_ports():
    with socket.socket() as host, socket.socket() as guest:
        host.bind(("127.0.0.1", 0))
        guest.bind(("127.0.0.1", 0))
        return host.getsockname()[1], guest.getsockname()[1]


def config_for(role, count, timeout, host_port, guest_port):
    config = load_config()
    args = config["args"]
    netdev = args.index("-netdev") + 1
    if not args[netdev].startswith("user,"):
        raise ValueError("the ROS interop app requires a QEMU user networking backend")
    args[netdev] += f",hostfwd=tcp:127.0.0.1:{guest_port}-10.0.2.15:{guest_port}"
    check = config["shell_check_steps"][0]
    command = f"sh /opt/starry-demo/interop.sh {role} {count} {timeout} {host_port} {guest_port}"
    config["shell_check_steps"] = [{
        "shell_prefix": check["shell_prefix"],
        "shell_cmd": command + " || printf '\\nROS2_INTEROP_%s\\n' FAILED",
        "success_regex": [r"(?m)^ROS2_INTEROP_GUEST_PASS\s*$"],
    }]
    config["fail_regex"] = [*config.get("fail_regex", []), r"(?m)^ROS2_INTEROP_FAILED\s*$"]
    config["timeout"] = max(config.get("timeout", 0), timeout + 45)
    return render_config(config)


def host_env(args, host_port, guest_port):
    env = {k: v for k, v in os.environ.items() if not k.startswith("STARRY_")}
    env.pop("LD_PRELOAD", None)
    env.pop("ROS_LOCALHOST_ONLY", None)
    root = args.host_build / "sysroot"
    prefix = root / "opt/ros/humble"
    library_dirs = [prefix / "lib", prefix / "lib/x86_64-linux-gnu",
                    root / "usr/lib/x86_64-linux-gnu", root / "lib/x86_64-linux-gnu"]
    env.update(ROS_DOMAIN_ID="57", RMW_IMPLEMENTATION="rmw_cyclonedds_cpp",
               AMENT_PREFIX_PATH=str(prefix), LD_LIBRARY_PATH=":".join(map(str, library_dirs)),
               STARRY_HOST_PORT=str(host_port), STARRY_GUEST_PORT=str(guest_port),
               CYCLONEDDS_URI=(APP / "scripts/host-interop.xml").as_uri(),
               ROS_LOG_DIR=str(args.output / "linux-ros"), RCUTILS_COLORIZED_OUTPUT="0")
    return env


def check_output(path, role, count):
    data = ANSI.sub(b"", path.read_bytes()).replace(b"\r", b"")
    direction = b"SENT" if role == "talker" else b"RECEIVED"
    samples = [int(n) for n in re.findall(rb"^" + direction + rb" (\d+)$", data, re.M)]
    if samples != list(range(1, count + 1)):
        raise RuntimeError(f"{path}: missing, duplicate or unordered {direction.decode()} samples")
    receipt = "SERVICE_RESPONSE" if role == "talker" else "SERVICE_REPLY"
    for marker in [f"{receipt} success=1 received={count}", f"{role.upper()}_PASS count={count}"]:
        if marker.encode() not in data.splitlines():
            raise RuntimeError(f"{path}: missing {marker}")


def run_pair(args, role):
    native_role = "talker" if role == "listener" else "listener"
    native_node = args.host_build / "bin" / native_role
    if not native_node.is_file():
        raise RuntimeError(f"build the native nodes with scripts/build-host-interop.sh: {native_node} missing")
    host_port, guest_port = free_ports()
    host_path = args.output / f"host-{native_role}.log"
    guest_path = args.output / f"guest-{role}.log"
    print(f"AArch64 guest {role} / x86_64 host {native_role}, logs in {args.output}", flush=True)
    with tempfile.TemporaryDirectory() as directory, guest_path.open("wb") as guest_log, host_path.open("wb") as host_log:
        config = Path(directory) / "qemu-aarch64-interop.toml"
        config.write_text(config_for(role, args.count, args.timeout, host_port, guest_port))
        command = xtask_command(config)
        with subprocess.Popen(command, cwd=WORKSPACE, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, start_new_session=True) as xtask:
            native = None
            try:
                deadline = time.monotonic() + args.boot_timeout
                pending = b""
                with selectors.DefaultSelector() as selector:
                    selector.register(xtask.stdout, selectors.EVENT_READ)
                    while time.monotonic() < deadline:
                        if not selector.select(max(0, deadline - time.monotonic())):
                            raise TimeoutError(f"xtask timed out; see {guest_path}")
                        chunk = os.read(xtask.stdout.fileno(), 65536)
                        if not chunk:
                            break
                        guest_log.write(chunk)
                        guest_log.flush()
                        # Wait for the first standalone UART readiness line, after kernel build and boot.
                        pending = (pending + chunk)[-131072:]
                        if native is None and re.search(rb"(?m)^ROS2_INTEROP_READY\r?$", ANSI.sub(b"", pending)):
                            native = subprocess.Popen([native_node, str(args.count), str(args.timeout)],
                                                      stdout=host_log, stderr=subprocess.STDOUT,
                                                      env=host_env(args, host_port, guest_port))
                            deadline = time.monotonic() + args.timeout + 45
                    else:
                        raise TimeoutError(f"xtask timed out; see {guest_path}")
                guest_rc = xtask.wait(timeout=10)
                if guest_rc or native is None:
                    raise RuntimeError(f"xtask exited {guest_rc}; see {guest_path}")
                native_rc = native.wait(timeout=10)
                if native_rc:
                    raise RuntimeError(f"native node exited {native_rc}; see {host_path}")
            finally:
                if native is not None and native.poll() is None:
                    native.kill()
                    native.wait()
                if xtask.poll() is None:
                    os.killpg(xtask.pid, signal.SIGTERM)
                    try:
                        xtask.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        os.killpg(xtask.pid, signal.SIGKILL)
                        xtask.wait()
    check_output(host_path, native_role, args.count)
    check_output(guest_path, role, args.count)
    print(f"PASS guest={role} host={native_role} samples={args.count} receipt={args.count}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--guest-role", choices=("listener", "talker", "both"), default="both")
    parser.add_argument("--host-build", type=Path, default=BUILD)
    parser.add_argument("--output", type=Path, default=BUILD / "logs")
    parser.add_argument("--count", type=int, default=16)
    parser.add_argument("--timeout", type=int, default=40, help="per-node runtime in seconds")
    parser.add_argument("--boot-timeout", type=int, default=1800, help="rootfs, kernel build and boot time in seconds")
    args = parser.parse_args()
    if not (1 <= args.count <= 100000 and 1 <= args.timeout <= 3600 and args.boot_timeout > 0):
        parser.error("expected count 1..100000, timeout 1..3600, positive boot timeout")
    args.host_build = args.host_build.resolve()
    args.output = args.output.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    roles = ("listener", "talker") if args.guest_role == "both" else (args.guest_role,)
    for role in roles:
        run_pair(args, role)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired) as error:
        sys.exit(str(error))
