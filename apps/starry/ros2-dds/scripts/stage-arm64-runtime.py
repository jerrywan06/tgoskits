#!/usr/bin/env python3
"""Stage the ARM64 glibc loader, Humble C++ runtime, and project nodes for StarryOS."""
import argparse
from pathlib import Path
import shutil


def copy(source, sysroot, overlay):
    dest = overlay / source.relative_to(sysroot)
    dest.parent.mkdir(parents=True, exist_ok=True)
    if dest.is_symlink():
        dest.unlink()
    shutil.copy2(source, dest, follow_symlinks=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sysroot", type=Path)
    parser.add_argument("overlay", type=Path)
    args = parser.parse_args()
    sysroot = args.sysroot.resolve()
    overlay = args.overlay.resolve()
    ros = sysroot / "opt/ros/humble"
    nodes = [ros / "lib/starry_ros2_demo" / name for name in ("talker", "listener")]
    for path in nodes:
        if not path.is_file():
            parser.error(f"Cross-build the two project nodes before staging: {path}")

    loader = sysroot / "lib/ld-linux-aarch64.so.1"
    copy(loader, sysroot, overlay)
    for relative in ("lib/aarch64-linux-gnu", "usr/lib/aarch64-linux-gnu"):
        for library in (sysroot / relative).glob("*.so.*"):
            copy(library, sysroot, overlay)

    # The C++ typesupport and RMW plugins are opened at runtime.
    # Preserve their lookup names and the ament resource index.
    for relative in ("lib", "lib/aarch64-linux-gnu"):
        for library in (ros / relative).glob("*.so*"):
            if "__rosidl_generator_py." in library.name or library.name == "libwait_set_subscriber_library.so":
                continue
            copy(library, sysroot, overlay)
    index = ros / "share/ament_index"
    shutil.copytree(index, overlay / index.relative_to(sysroot), dirs_exist_ok=True)
    for path in nodes:
        copy(path, sysroot, overlay)
    print(f"Runtime and both ROS 2 nodes staged in {overlay}")


if __name__ == "__main__":
    main()
