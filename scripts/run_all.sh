#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
BIN="./src/tapsketchsim"
if [[ ! -x "$BIN" && -x "./src/tapsketchsim.exe" ]]; then BIN="./src/tapsketchsim.exe"; fi
if [[ ! -x "$BIN" ]]; then
  ./scripts/build.sh
  if [[ ! -x "$BIN" && -x "./src/tapsketchsim.exe" ]]; then BIN="./src/tapsketchsim.exe"; fi
fi
mkdir -p results
if [[ -n "${FLOWS_LIST:-}" ]]; then
  read -r -a FLOWS <<< "$FLOWS_LIST"
else
  FLOWS=(1000 2000 3000 4000)
fi
REPEAT_COUNT="${REPEAT_COUNT:-100}"
SIM_DURATION="${SIM_DURATION:-1s}"
SIM_TIME_LIMIT="${SIM_TIME_LIMIT:-1.08s}"
ANOMALY_START="${ANOMALY_START:-0.25s}"
for flows in "${FLOWS[@]}"; do
  for jitter in false true; do
    for multi in false true; do
      links=1
      if [[ "$multi" == "true" ]]; then links=4; fi
      for ((rep=0; rep<REPEAT_COUNT; rep++)); do
        tag="tap_f${flows}_j${jitter}_m${multi}_r${rep}"
        sca="results/${tag}.sca"
        vec="results/${tag}.vec"
        if [[ -s "$sca" ]]; then
          echo "==> $tag [skip existing]"
          continue
        fi
        echo "==> $tag"
        "$BIN" -u Cmdenv -n ned -f omnetpp.ini -c Base -r "$rep" \
          --sim-time-limit="$SIM_TIME_LIMIT" \
          --\*.manager.simDuration="$SIM_DURATION" \
          --\*.manager.anomalyStart="$ANOMALY_START" \
          --output-scalar-file="$sca" \
          --output-vector-file="$vec" \
          --\*.manager.flowCount="$flows" \
          --\*.manager.jitter="$jitter" \
          --\*.manager.multiLinkAnomaly="$multi" \
          --\*.manager.anomalyLinks="$links"
      done
    done
  done
done
python3 scripts/summarize_scalars.py results > results/summary.csv
python3 scripts/aggregate_summary.py results/summary.csv > results/summary_agg.csv
echo "Wrote results/summary.csv and results/summary_agg.csv"
