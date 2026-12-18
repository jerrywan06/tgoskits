#!/usr/bin/env python3
"""Run a repeatable same-guest DDS benchmark, retaining one row per subscriber."""
import argparse
import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def collect(project, output, size, qos, count, period, subscribers):
    log = output / f"{qos}-{size}.log"
    command = [
        sys.executable, project / "scripts/run.py", "--rounds", "1",
        "--count", str(count), "--subscribers", str(subscribers),
        "--period-ms", str(period), "--qos", qos, "--payload-bytes", str(size),
        "--node-timeout", str(min(3600, 60 + count * (period + 20) // 1000)),
        "--log", log,
    ]
    print(f"{qos}  {size} B  {subscribers} subscribers  {count} samples", flush=True)
    subprocess.run(command, stdout=subprocess.DEVNULL, check=True)
    rows = []
    for line in log.read_text(errors="replace").splitlines():
        if line.startswith("BENCHMARK "):
            row = dict(item.split("=", 1) for item in line.split()[1:])
            row["period_ms"] = str(period)
            rows.append(row)
    if sorted(int(row["id"]) for row in rows) != list(range(1, subscribers + 1)):
        raise ValueError(f"incomplete or duplicate subscriber statistics in {log}")
    return rows


def main():
    project = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=project.parents[2] / "target/ros2-dds/benchmark")
    parser.add_argument("--count", type=int, default=100)
    parser.add_argument("--period-ms", type=int, default=20)
    parser.add_argument("--subscribers", choices=[1, 3], type=int, default=3)
    parser.add_argument("--plot", action="store_true", help="also render a PNG using Matplotlib")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    rows = []
    for size in (16, 1024, 16384):
        for qos in ("reliable", "best_effort"):
            rows.extend(collect(project, output, size, qos, args.count,
                                args.period_ms, args.subscribers))
    csv_file = output / "results.csv"
    with tempfile.NamedTemporaryFile(dir=output, mode="w", newline="", delete=False) as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)
    os.replace(stream.name, csv_file)
    print(f"Wrote {csv_file}")
    if args.plot:
        subprocess.run([sys.executable, project / "scripts/plot-benchmark.py", csv_file], check=True)


if __name__ == "__main__":
    main()
