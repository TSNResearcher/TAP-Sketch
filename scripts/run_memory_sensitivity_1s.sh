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
for width in 256 512 768 1024 1280; do
  for ((rep=0; rep<REPEAT_COUNT; rep++)); do
    tag="memory_w${width}_r${rep}"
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
      --\*.manager.anomalyThresholdUs=500 \
      --\*.manager.sketchDepth=3 \
      --\*.manager.sketchWidth="$width"
  done
done
python3 scripts/summarize_scalars.py "results/memory_*.sca" > results/memory_summary.csv
python3 scripts/aggregate_sensitivity_to_latex.py memory results/memory_summary.csv results/memory_table.tex results/memory_table.csv
