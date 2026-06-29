#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
BIN="./src/tapsketchsim"
if [[ ! -x "$BIN" && -x "./src/tapsketchsim.exe" ]]; then BIN="./src/tapsketchsim.exe"; fi
if [[ ! -x "$BIN" ]]; then ./scripts/build.sh; if [[ ! -x "$BIN" && -x "./src/tapsketchsim.exe" ]]; then BIN="./src/tapsketchsim.exe"; fi; fi
mkdir -p results
REPEAT_COUNT="${REPEAT_COUNT:-100}"
SIM_DURATION="${SIM_DURATION:-1s}"
SIM_TIME_LIMIT="${SIM_TIME_LIMIT:-1.08s}"
ANOMALY_START="${ANOMALY_START:-0.25s}"
FLOW_COUNT="${FLOW_COUNT:-4000}"
for thr in 500 1000 1500 2000 2500 3000 3500 4000 4500 5000; do
  for ((rep=0; rep<REPEAT_COUNT; rep++)); do
    tag="threshold_${thr}_r${rep}"
    sca="results/${tag}.sca"
    vec="results/${tag}.vec"
    if [[ -s "$sca" ]]; then echo "==> $tag [skip existing]"; continue; fi
    echo "==> $tag"
    "$BIN" -u Cmdenv -n ned -f omnetpp.ini -c Base -r "$rep" \
      --sim-time-limit="$SIM_TIME_LIMIT" \
      --output-scalar-file="$sca" \
      --output-vector-file="$vec" \
      --\*.manager.flowCount="$FLOW_COUNT" \
      --\*.manager.jitter=true \
      --\*.manager.multiLinkAnomaly=true \
      --\*.manager.anomalyLinks=4 \
      --\*.manager.simDuration="$SIM_DURATION" \
      --\*.manager.anomalyStart="$ANOMALY_START" \
      --\*.manager.anomalyThresholdUs="$thr"
  done
done
python3 scripts/summarize_scalars.py "results/threshold_*.sca" > results/threshold_summary.csv
python3 scripts/aggregate_sensitivity_to_latex.py threshold results/threshold_summary.csv results/threshold_table.tex results/threshold_table.csv
