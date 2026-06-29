#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

if ! command -v opp_makemake >/dev/null 2>&1; then
  if [[ -n "${OMNETPP_ROOT:-}" && -f "${OMNETPP_ROOT}/setenv" ]]; then
    # shellcheck source=/dev/null
    source "${OMNETPP_ROOT}/setenv"
  fi
fi

if ! command -v opp_makemake >/dev/null 2>&1; then
  echo "ERROR: opp_makemake not found. Source the OMNeT++ environment first or set OMNETPP_ROOT." >&2
  exit 1
fi

cd src
rm -f *_m.cc *_m.h
rm -rf out
opp_makemake -f -o tapsketchsim
JOBS="${JOBS:-}"
if [[ -z "$JOBS" ]]; then
  if command -v nproc >/dev/null 2>&1; then JOBS="$(nproc)"; else JOBS="2"; fi
fi
if command -v make >/dev/null 2>&1; then
  make MODE=release -j"$JOBS"
elif command -v mingw32-make >/dev/null 2>&1; then
  mingw32-make MODE=release -j"$JOBS"
else
  echo "ERROR: make/mingw32-make not found" >&2
  exit 1
fi
