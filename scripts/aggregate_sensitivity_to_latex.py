#!/usr/bin/env python3
import csv
import sys
from collections import defaultdict

if len(sys.argv) != 5 or sys.argv[1] not in {"threshold", "memory"}:
    print("Usage: aggregate_sensitivity_to_latex.py threshold|memory summary.csv out.tex out.csv", file=sys.stderr)
    sys.exit(2)
mode, in_csv, out_tex, out_csv = sys.argv[1:]
metrics = ["avgDetectingTimeMs", "precision", "recall", "f1", "relativeError", "memoryKB"]
groups = defaultdict(lambda: {m: [] for m in metrics})
with open(in_csv, newline="") as f:
    for r in csv.DictReader(f):
        key = r.get("anomalyThresholdUs") if mode == "threshold" else r.get("sketchWidth")
        if not key:
            key = r.get("threshold") if mode == "threshold" else r.get("width")
        if not key:
            continue
        for m in metrics:
            try:
                groups[key][m].append(float(r[m]))
            except Exception:
                pass

def mean(xs):
    return sum(xs) / len(xs) if xs else 0.0

rows = []
for key in sorted(groups, key=lambda x: float(x)):
    g = groups[key]
    rows.append({
        "key": float(key),
        "dt": mean(g["avgDetectingTimeMs"]),
        "pr": 100 * mean(g["precision"]),
        "rr": 100 * mean(g["recall"]),
        "f1": 100 * mean(g["f1"]),
        "re": mean(g["relativeError"]),
        "mem": mean(g["memoryKB"]),
    })

with open(out_csv, "w", newline="") as f:
    w = csv.writer(f)
    if mode == "threshold":
        w.writerow(["threshold_ms", "dt_ms", "precision_percent", "recall_percent", "f1_percent", "relative_error"])
        for r in rows:
            w.writerow([r["key"] / 1000.0, r["dt"], r["pr"], r["rr"], r["f1"], r["re"]])
    else:
        w.writerow(["sketch_width", "memory_kb", "dt_ms", "precision_percent", "recall_percent", "f1_percent", "relative_error"])
        for r in rows:
            w.writerow([int(r["key"]), r["mem"], r["dt"], r["pr"], r["rr"], r["f1"], r["re"]])

with open(out_tex, "w") as f:
    if mode == "threshold":
        for r in rows:
            f.write(f"{r['key']/1000.0:.1f} & {r['dt']:.4f} & {r['pr']:.2f} & {r['rr']:.2f} & {r['f1']:.2f} & {r['re']:.4f} \\\\\n")
    else:
        for r in rows:
            f.write(f"{r['mem']:.2f} & {r['dt']:.4f} & {r['pr']:.2f} & {r['rr']:.2f} & {r['f1']:.2f} & {r['re']:.4f} \\\\\n")
print(f"Wrote {out_tex} and {out_csv}")
