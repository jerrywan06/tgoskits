#!/usr/bin/env python3
"""Unpack a SHA-256 pinned Jammy/ROS Humble SDK without root."""
import argparse
import concurrent.futures
import hashlib
from pathlib import Path
import subprocess
from urllib.parse import quote


def checksum(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def download(package, cache, mirror):
    name, version, expected, location = package
    archive = cache / Path(location).name
    if archive.is_file() and checksum(archive) == expected:
        return archive
    print(f"Fetching {name} {version}", flush=True)
    temp = archive.with_suffix(".part")
    url = mirror.rstrip("/") + "/" + quote(location, safe="/+~")
    subprocess.run(["curl", "--fail", "--location", "--silent", "--show-error",
                    "--retry", "2", "--max-time", "120", "--output", temp, url], check=True)
    if checksum(temp) != expected:
        raise ValueError(f"SHA-256 mismatch for {name}")
    temp.replace(archive)
    return archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("workdir", type=Path, help="writes sysroot/ and debs/ here")
    parser.add_argument("--mirror", default="https://mirrors.tuna.tsinghua.edu.cn",
                        help="base of a mirror containing ros2/ubuntu and ubuntu-ports")
    parser.add_argument("--cross-toolchain", action="store_true",
                        help="fetch the optional Ubuntu Jammy x86_64 cross compiler into cross/ instead")
    parser.add_argument("--native-humble", action="store_true",
                        help="extract native x86_64 Humble libraries and headers instead")
    args = parser.parse_args()
    if args.cross_toolchain and args.native_humble:
        parser.error("--native-humble and --cross-toolchain select different archives")
    cache = args.workdir / "debs"
    sysroot = args.workdir / ("cross" if args.cross_toolchain else "sysroot")
    cache.mkdir(parents=True, exist_ok=True)
    sysroot.mkdir(parents=True, exist_ok=True)
    lock_name = "arm64-packages.lock"
    if args.native_humble:
        lock_name = "jammy-humble-amd64.lock"
    elif args.cross_toolchain:
        lock_name = "jammy-cross-amd64.lock"
    lock = Path(__file__).with_name(lock_name)
    packages = [line.split("\t") for line in lock.read_text().splitlines()
                if line and not line.startswith("#")]
    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as pool:
        archives = pool.map(lambda p: download(p, cache, args.mirror), packages)
        for archive in archives:
            subprocess.run(["dpkg-deb", "--extract", archive, sysroot], check=True)
    print(f"Unpacked {len(packages)} verified packages in {sysroot}")


if __name__ == "__main__":
    main()
