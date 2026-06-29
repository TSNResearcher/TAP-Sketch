#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
BIN="./src/tapsketchsim"
if [[ ! -x "$BIN" && -x "./src/tapsketchsim.exe" ]]; then BIN="./src/tapsketchsim.exe"; fi
if [[ ! -x "$BIN" ]]; then ./scripts/build.sh; if [[ ! -x "$BIN" && -x "./src/tapsketchsim.exe" ]]; then BIN="./src/tapsketchsim.exe"; fi; fi
mkdir -p results
REPEAT_COUNT="${REPEAT_COUNT:-100}"
for thr in 500 1000 1500 2000 2500 3000 3500 4000 4500 5000; do
  for ((rep=0; rep<REPEAT_COUNT; rep++)); do
    tag="threshold_${thr}_r${rep}"
    "$BIN" -u Cmdenv -n ned -f omnetpp.ini -c Base -r "$rep" \
      --output-scalar-file="results/${tag}.sca" \
      --output-vector-file="results/${tag}.vec" \
      --\*.manager.flowCount=4000 \
      --\*.manager.jitter=true \
      --\*.manager.multiLinkAnomaly=true \
      --\*.manager.anomalyLinks=4 \
      --\*.manager.anomalyThresholdUs="$thr"
  done
done
python3 scripts/summarize_scalars.py results/threshold_*.sca > results/threshold_summary.csv
echo "Wrote results/threshold_summary.csv"
