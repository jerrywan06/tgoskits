"""Create a one-run Starry app configuration using the checked-in machine profile."""
import json
from pathlib import Path

try:
    import tomllib
except ModuleNotFoundError:
    import toml as tomllib

APP = Path(__file__).resolve().parents[1]
WORKSPACE = APP.parents[2]


def toml_value(value):
    if isinstance(value, dict):
        return "{ " + ", ".join(f"{key} = {toml_value(item)}" for key, item in value.items()) + " }"
    if isinstance(value, list):
        return "[" + ", ".join(map(toml_value, value)) + "]"
    return json.dumps(value, ensure_ascii=False)


def load_config():
    return tomllib.loads((APP / "qemu-aarch64.toml").read_text())


def render_config(config):
    return "".join(f"{key} = {toml_value(value)}\n" for key, value in config.items())


def xtask(config):
    return ["cargo", "xtask", "starry", "app", "qemu", "-t", "ros2-dds", "--arch",
            "aarch64", "--qemu-config", str(config)]
