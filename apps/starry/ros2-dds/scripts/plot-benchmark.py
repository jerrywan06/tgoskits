#!/usr/bin/env python3
"""Plot the three measured message-size cases from scripts/benchmark.py."""
import csv
from pathlib import Path
import sys

import matplotlib
matplotlib.use("Agg")
from matplotlib import pyplot as plt
from matplotlib.lines import Line2D


def render(source):
    with source.open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    sizes = sorted({int(row["payload_bytes"]) for row in rows})
    qos_labels = {"reliable": "Reliable", "best_effort": "Best Effort"}
    colors = {"reliable": "#046c75", "best_effort": "#b74b22"}
    metadata = {(row["count"], row["period_ms"], row["subscribers"]) for row in rows}
    if len(metadata) != 1:
        raise ValueError("Expected a single count, period and subscriber configuration")
    count, period, subscribers = metadata.pop()
    metrics = [("mean_us", "Mean latency", "ms", 1000),
               ("p95_us", "P95 latency", "ms", 1000),
               ("p99_us", "P99 latency", "ms", 1000),
               ("messages_per_s", "Delivery rate", "messages/s", 1)]
    fig, axes = plt.subplots(2, 2, figsize=(11.8, 7.4))
    fig.subplots_adjust(left=0.09, right=0.97, top=0.77, bottom=0.12, wspace=0.24, hspace=0.53)
    fig.text(0.055, 0.92, "StarryOS    /    ROS 2 Humble", weight="bold", fontsize=21, color="#172536")
    fig.text(0.056, 0.86, f"Cyclone DDS over UDP   •   AArch64 QEMU   •   {count} messages per case   •   {period} ms configured interval",
             color="#44586a", fontsize=11)
    fig.text(0.056, 0.025, f"Each dot represents one of {subscribers} subscribers.  Latency covers publication to callback entry, measured in the guest.",
             fontsize=10, color="#44586a")
    for ax, (field, title, unit, divisor) in zip(axes.flat, metrics):
        ax.set_title(title, loc="left", weight="bold", color="#172536", pad=10)
        ax.set_ylabel(unit, color="#44586a")
        ax.set_axisbelow(True)
        ax.grid(axis="y", color="#dbe4eb", linewidth=0.7)
        ax.spines[["top", "right", "left"]].set_visible(False)
        ax.spines["bottom"].set_color("#c3cfd9")
        ax.tick_params(length=0, pad=7, colors="#44586a")
        ax.set_xticks(range(len(sizes)), [f"{size//1024} KiB" if size >= 1024 else f"{size} B" for size in sizes])
        ax.set_xlim(-0.45, len(sizes) - 0.55)
        for row in rows:
            x = sizes.index(int(row["payload_bytes"]))
            x += -0.105 if row["qos"] == "reliable" else 0.105
            x += 0.05 * (int(row["id"]) - (int(subscribers) + 1) / 2)
            ax.scatter(x, float(row[field]) / divisor, color=colors[row["qos"]], s=40,
                       linewidth=0.8, edgecolors="white", zorder=3)
        ax.set_ylim(0, ax.get_ylim()[1] * 1.07)
    legend = [Line2D([], [], marker="o", linestyle="", markersize=9, label=label,
                     color=colors[key]) for key, label in qos_labels.items()]
    fig.legend(handles=legend, loc="upper right", bbox_to_anchor=(0.97, 0.97), ncol=2, frameon=False)
    fig.savefig(source.with_suffix(".png"), dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    render(Path(sys.argv[1]))
