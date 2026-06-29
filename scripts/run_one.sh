#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
BIN="./src/tapsketchsim"
if [[ ! -x "$BIN" && -x "./src/tapsketchsim.exe" ]]; then BIN="./src/tapsketchsim.exe"; fi
if [[ ! -x "$BIN" ]]; then
  echo "Simulator binary not found; building first..."
  ./scripts/build.sh
  if [[ ! -x "$BIN" && -x "./src/tapsketchsim.exe" ]]; then BIN="./src/tapsketchsim.exe"; fi
fi
CONFIG="${CONFIG:-Base}"
FLOWS="${FLOWS:-1000}"
JITTER="${JITTER:-false}"
MULTI="${MULTI:-false}"
ANOMALY_LINKS="${ANOMALY_LINKS:-1}"
SIM_DURATION="${SIM_DURATION:-1s}"
SIM_TIME_LIMIT="${SIM_TIME_LIMIT:-1.08s}"
ANOMALY_START="${ANOMALY_START:-0.25s}"
REPETITION="${REPETITION:-0}"
OUTTAG="tap_f${FLOWS}_j${JITTER}_m${MULTI}_r${REPETITION}"
mkdir -p results
"$BIN" -u Cmdenv -n ned -f omnetpp.ini -c "$CONFIG" -r "$REPETITION" \
  --sim-time-limit="$SIM_TIME_LIMIT" \
  --\*.manager.simDuration="$SIM_DURATION" \
  --\*.manager.anomalyStart="$ANOMALY_START" \
  --output-scalar-file="results/${OUTTAG}.sca" \
  --output-vector-file="results/${OUTTAG}.vec" \
  --\*.manager.flowCount="$FLOWS" \
  --\*.manager.jitter="$JITTER" \
  --\*.manager.multiLinkAnomaly="$MULTI" \
  --\*.manager.anomalyLinks="$ANOMALY_LINKS"
