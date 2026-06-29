#!/usr/bin/env python3
"""Aggregate summary.csv by detector, flow scale, jitter, and multi-link setting."""
import csv
import sys
from collections import defaultdict

if len(sys.argv) != 2:
    print("Usage: python3 scripts/aggregate_summary.py results/summary.csv", file=sys.stderr)
    sys.exit(2)

metrics = ["precision", "recall", "f1", "relativeError", "avgDetectingTimeMs", "memoryKB"]
groups = defaultdict(lambda: {m: [] for m in metrics})
with open(sys.argv[1], newline="") as f:
    reader = csv.DictReader(f)
    for r in reader:
        key = (r.get("det", ""), r.get("flowCount") or r.get("flows", ""), r.get("jitter", ""), r.get("multi", ""))
        for m in metrics:
            try:
                groups[key][m].append(float(r[m]))
            except (KeyError, ValueError):
                pass

out = csv.writer(sys.stdout)
out.writerow(["detector", "flowCount", "jitter", "multi", *[m + "_mean" for m in metrics]])
for key in sorted(groups.keys()):
    values = []
    for m in metrics:
        xs = groups[key][m]
        values.append(sum(xs) / len(xs) if xs else "")
    out.writerow([*key, *values])
