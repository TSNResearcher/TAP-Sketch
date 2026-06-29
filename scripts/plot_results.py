#!/usr/bin/env python3
import csv
import os
import sys

import matplotlib.pyplot as plt
from matplotlib.ticker import FormatStrFormatter

if len(sys.argv) != 2:
    print("Usage: python3 scripts/plot_results.py results/summary_agg.csv", file=sys.stderr)
    sys.exit(2)

path = sys.argv[1]
outdir = os.path.dirname(path) or "."
figdir = os.path.join(outdir, "figures")
os.makedirs(figdir, exist_ok=True)

rows = []
with open(path, newline="") as f:
    rows.extend(csv.DictReader(f))

plt.rcParams.update({
    "font.family": "serif",
    "font.serif": ["Times New Roman", "Times", "DejaVu Serif"],
    "font.size": 8,
    "axes.labelsize": 8,
    "xtick.labelsize": 7,
    "ytick.labelsize": 7,
    "legend.fontsize": 6.8,
    "lines.linewidth": 1.25,
    "lines.markersize": 4.6,
    "axes.linewidth": 0.75,
    "grid.linewidth": 0.35,
    "pdf.fonttype": 42,
    "ps.fonttype": 42,
})

SCENARIOS = [
    ("false", "false", "jitter_free_single", "Jitter-free, single-link anomaly"),
    ("false", "true", "jitter_free_multi", "Jitter-free, multi-link anomaly"),
    ("true", "false", "jitter_present_single", "Jitter-present, single-link anomaly"),
    ("true", "true", "jitter_present_multi", "Jitter-present, multi-link anomaly"),
]

METRICS = [
    ("precision_mean", "Precision (%)", "precision", 100.0),
    ("recall_mean", "Recall (%)", "recall", 100.0),
    ("f1_mean", "F1 Score (%)", "f1", 100.0),
    ("relativeError_mean", "Relative Error", "relative_error", 1.0),
    ("avgDetectingTimeMs_mean", "Detection Time (ms)", "detection_time", 1.0),
]

def norm_bool(v):
    s = str(v).strip().lower()
    if s in {"1", "1.0", "true", "yes"}:
        return "true"
    if s in {"0", "0.0", "false", "no"}:
        return "false"
    return s

def get_multi_value(row):
    return row.get("multi", row.get("multiLinkAnomaly", ""))

def set_reasonable_ylim(ax, values, metric_key):
    if not values:
        return
    ymin = min(values)
    ymax = max(values)
    if metric_key in {"precision_mean", "recall_mean", "f1_mean"}:
        upper = max(100.8, ymax + 0.8)
        lower = max(0.0, min(97.5, ymin - 2.5)) if ymin >= 90.0 else max(0.0, ymin - 5.0)
        ax.set_ylim(lower, upper)
    elif metric_key == "relativeError_mean":
        ax.set_ylim(bottom=0.0, top=max(0.02, ymax * 1.15))
    elif metric_key == "avgDetectingTimeMs_mean":
        ax.set_ylim(bottom=0.0, top=max(0.1, ymax * 1.15))

def save_plot(scenario_key, title, metric_key, ylabel, filename, scale):
    selected = []
    for r in rows:
        det = (r.get("detector") or r.get("det") or "tap").strip().lower()
        if det != "tap":
            continue
        if norm_bool(r.get("jitter", "")) != scenario_key[0]:
            continue
        if norm_bool(get_multi_value(r)) != scenario_key[1]:
            continue
        try:
            flow = int(float(r.get("flowCount") or r.get("flows") or 0))
            value = float(r[metric_key]) * scale
        except (KeyError, TypeError, ValueError):
            continue
        selected.append((flow, value))

    if not selected:
        return

    selected.sort()
    xs = [x for x, _ in selected]
    ys = [y for _, y in selected]

    fig, ax = plt.subplots(figsize=(3.35, 2.35))
    ax.plot(xs, ys, marker="o", linestyle="-", label="TAP-Sketch")
    ax.set_title(title, pad=5)
    ax.set_xlabel("Number of CT flows")
    ax.set_ylabel(ylabel)
    ax.set_xticks(sorted(set(xs)))
    ax.grid(True, linestyle=":", alpha=0.55)
    ax.legend(frameon=False, loc="best")
    if metric_key == "relativeError_mean":
        ax.yaxis.set_major_formatter(FormatStrFormatter("%.3f"))
    elif metric_key == "avgDetectingTimeMs_mean":
        ax.yaxis.set_major_formatter(FormatStrFormatter("%.2f"))
    else:
        ax.yaxis.set_major_formatter(FormatStrFormatter("%.1f"))
    set_reasonable_ylim(ax, ys, metric_key)
    fig.tight_layout(pad=0.2)
    base = os.path.join(figdir, f"{scenario_key[2]}_{filename}")
    fig.savefig(base + ".pdf", bbox_inches="tight")
    fig.savefig(base + ".png", dpi=300, bbox_inches="tight")
    plt.close(fig)

for jitter, multi, prefix, title in SCENARIOS:
    for metric_key, ylabel, filename, scale in METRICS:
        save_plot((jitter, multi, prefix), title, metric_key, ylabel, filename, scale)

print(f"Wrote figures to {figdir}")
