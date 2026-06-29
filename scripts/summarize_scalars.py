#!/usr/bin/env python3
"""Extract the scalar metrics emitted by ScenarioManager into CSV.

Usage:
    python3 scripts/summarize_scalars.py results/*.sca > results/summary.csv
"""
import csv
import glob
import os
import re
import sys
from collections import defaultdict

wanted = {
    "detectorCode", "flowCount", "multiLinkAnomaly", "configuredAnomalousLinks",
    "trueAnomalyFlows", "reportedFlows", "truePositives", "falsePositives", "falseNegatives",
    "precision", "recall", "f1", "relativeError", "avgDetectingTimeMs", "memoryKB",
    "sketchDepth", "sketchWidth", "anomalyThresholdUs", "scheduleSlotUs", "plannedPackets", "plannedSwitchEvents"
}

name_re = re.compile(r"(?P<det>[A-Za-z0-9]+)_f(?P<flows>\d+)_j(?P<jitter>true|false)_m(?P<multi>true|false)_r(?P<rep>\d+)\.sca$")
thr_re = re.compile(r"threshold_(?P<threshold>\d+)_r(?P<rep>\d+)\.sca$")
mem_re = re.compile(r"memory_w(?P<width>\d+)_r(?P<rep>\d+)\.sca$")

rows = []
input_paths = []
args = sys.argv[1:] or ["results"]
for arg in args:
    if os.path.isdir(arg):
        input_paths.extend(sorted(glob.glob(os.path.join(arg, "*.sca"))))
        continue
    matches = sorted(glob.glob(arg))
    if matches:
        input_paths.extend(matches)
    else:
        input_paths.append(arg)

for path in input_paths:
    row = {"file": os.path.basename(path)}
    m = name_re.search(os.path.basename(path))
    if m:
        row.update(m.groupdict())
    m = thr_re.search(os.path.basename(path))
    if m:
        row.update(m.groupdict())
        row.setdefault("det", "tap")
    m = mem_re.search(os.path.basename(path))
    if m:
        row.update(m.groupdict())
        row.setdefault("det", "tap")
    with open(path, "r", encoding="utf-8", errors="ignore") as f:
        for line in f:
            if not line.startswith("scalar "):
                continue
            parts = line.split()
            if len(parts) < 4:
                continue
            scalar_name = parts[2]
            if scalar_name in wanted:
                row[scalar_name] = parts[3]
            elif scalar_name == "jitter":
                row["jitterScalar"] = parts[3]
    rows.append(row)

fieldnames = [
    "file", "det", "flows", "jitter", "jitterScalar", "multi", "rep", "threshold", "width",
    "detectorCode", "flowCount", "multiLinkAnomaly", "configuredAnomalousLinks",
    "trueAnomalyFlows", "reportedFlows", "truePositives", "falsePositives", "falseNegatives",
    "precision", "recall", "f1", "relativeError", "avgDetectingTimeMs", "memoryKB",
    "sketchDepth", "sketchWidth", "anomalyThresholdUs", "scheduleSlotUs", "plannedPackets", "plannedSwitchEvents"
]
writer = csv.DictWriter(sys.stdout, fieldnames=fieldnames, extrasaction="ignore")
writer.writeheader()
for row in rows:
    writer.writerow(row)
