# TAP-Sketch OMNeT++ Experiment Project

This repository contains an OMNeT++ implementation of TAP-Sketch for flow-level anomaly detection in Time-Sensitive Networking (TSN). The public version keeps only the TAP-Sketch detector and removes historical logs, result files, compiled binaries, and build intermediates.

## Implemented components

- **TAP-Sketch detector**: each switch maintains a `d × w` sketch. Each bucket stores the CT-packet count `C` and accumulated absolute timing deviation `T`; the detector estimates each flow's average timing deviation with multi-hash minimum selection over `T/C`.
- **TSN CEV-scale topology**: 31 hosts, 13 switches, and 44 bidirectional links. The switch graph is a 13-switch ring backbone.
- **CT traffic generator**: configurable flow count, packet periods, deadlines, source jitter, single-link or multi-link anomaly injection, and repeat count.
- **Offline schedule planner**: `ScenarioState::buildSchedulePlan()` generates per-flow, per-sequence, per-hop planned arrivals and departures before simulation starts.
- **Metric output**: detection time, precision, recall, F1, relative error, and estimated per-switch memory usage.

## Project structure

```text
tap_sketch_omnetpp/
├── Makefile
├── README.md
├── VERSION.txt
├── omnetpp.ini
├── ned/
│   ├── package.ned
│   ├── CEVNetwork.ned
│   ├── Controller.ned
│   ├── ScenarioManager.ned
│   ├── TsnHost.ned
│   └── TsnSwitch.ned
├── src/
│   ├── AnomalyDetectors.cc/.h
│   ├── CTMessages.msg
│   ├── Controller.cc
│   ├── ScenarioManager.cc
│   ├── ScenarioState.cc/.h
│   ├── TsnHost.cc
│   └── TsnSwitch.cc
└── scripts/
    ├── build.sh
    ├── run_one.sh
    ├── run_all.sh
    ├── run_threshold_sensitivity.sh
    ├── run_memory_sensitivity.sh
    ├── summarize_scalars.py
    ├── aggregate_summary.py
    ├── aggregate_sensitivity_to_latex.py
    ├── plot_results.py
    └── Windows .cmd wrappers
```

Build outputs such as `src/*_m.cc`, `src/*_m.h`, `src/Makefile`, simulator binaries, `src/out/`, `results/`, and `logs/` are intentionally not included.

## Requirements

- OMNeT++ 6.x with command-line tools available in `PATH`, or `OMNETPP_ROOT` set to the OMNeT++ installation directory.
- Python 3 for result summarization and plotting.
- `matplotlib` for figure generation.

The simulator does not link against INET classes.

## Build

Linux/macOS/OMNeT++ Bash:

```bash
source /path/to/omnetpp/setenv
./scripts/build.sh
```

Windows command shell:

```bat
set OMNETPP_ROOT=C:\path\to\omnetpp
scripts\build_windows.cmd
```

When using an OMNeT++ command shell where `opp_makemake` and `make` are already available, setting `OMNETPP_ROOT` is optional.

## Run one TAP-Sketch experiment

Bash:

```bash
./scripts/run_one.sh
```

Windows:

```bat
scripts\run_one_windows.cmd
```

Useful overrides:

```bash
FLOWS=4000 JITTER=true MULTI=true ANOMALY_LINKS=4 REPETITION=0 ./scripts/run_one.sh
```

The output files are written under `results/` with names such as:

```text
results/tap_f4000_jtrue_mtrue_r0.sca
results/tap_f4000_jtrue_mtrue_r0.vec
```

## Run scenario sweeps

Bash:

```bash
REPEAT_COUNT=100 ./scripts/run_all.sh
```

Windows:

```bat
set REPEAT_COUNT=100
scripts\run_all_windows.cmd
```

The sweep covers flow counts `1000, 2000, 3000, 4000`, jitter-free/jitter-present settings, and single-link/multi-link anomaly settings. It then writes:

```text
results/summary.csv
results/summary_agg.csv
```

## Sensitivity experiments

Threshold sensitivity:

```bash
./scripts/run_threshold_sensitivity.sh
```

Memory sensitivity:

```bash
./scripts/run_memory_sensitivity.sh
```

Windows wrappers are also available:

```bat
scripts\run_threshold_sensitivity_windows.cmd
scripts\run_memory_sensitivity_windows.cmd
```

## Plot figures

After generating `results/summary_agg.csv`:

```bash
python3 scripts/plot_results.py results/summary_agg.csv
```

Figures are written to `results/figures/` in PDF and PNG formats.

## Main TAP-Sketch parameters

| Parameter | Default | Meaning |
|---|---:|---|
| `flowCount` | `1000` | Number of CT flows. |
| `jitter` | `false` | Enable or disable source-time jitter. |
| `multiLinkAnomaly` | `false` | Select one anomalous link or multiple anomalous links. |
| `anomalyLinks` | `1` | Number of anomalous links when multi-link mode is enabled. |
| `anomalyThresholdUs` | `500` | Timing-deviation threshold in microseconds. |
| `sketchDepth` | `3` | Number of TAP-Sketch hash rows. |
| `sketchWidth` | `1000` | Bucket width per hash row. |
| `tapReportDelay` | `0.8ms` | Reporting delay after TAP-Sketch raises an alarm. |
| `scheduleSlot` | `0.5us` | Reserved egress slot used by the offline planner. |

## Clean build outputs

Bash:

```bash
make clean
```

Windows:

```bat
scripts\clean_windows.cmd
```
