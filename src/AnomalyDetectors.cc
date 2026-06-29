#include "AnomalyDetectors.h"

#include <algorithm>
#include <cmath>

namespace {
inline ::omnetpp::simtime_t secondsToSimTime(double seconds)
{
    return ::omnetpp::SimTime(seconds);
}

inline long monitorWindowIndex(::omnetpp::simtime_t t)
{
    constexpr double windowSec = 0.004; // minimum CT period: 4 ms
    return static_cast<long>(std::floor(t.dbl() / windowSec));
}
}

using namespace omnetpp;

BaseSwitchDetector::BaseSwitchDetector(int switchId, const ScenarioState& state)
    : switchId(switchId), state(state)
{
}

bool BaseSwitchDetector::computeAbsDeviationUs(const CtPacket *pkt, simtime_t arrivalTime, double& devUs)
{
    const int flowId = pkt->getFlowId();
    const double expectedArrivalSec = state.expectedSwitchArrivalSec(flowId, pkt->getSeq(), switchId);

    if (std::isfinite(expectedArrivalSec)) {
        devUs = std::fabs((arrivalTime.dbl() - expectedArrivalSec) * 1e6);
        return true;
    }

    // Robust fallback for malformed/out-of-range packets. Normal runs use the offline plan above.
    auto& st = timing[flowId];
    if (!st.seen) {
        st.seen = true;
        st.lastArrival = arrivalTime;
        return false;
    }

    simtime_t delta = arrivalTime - st.lastArrival;
    if (state.dedupWindowSec > 0.0 && delta < secondsToSimTime(state.dedupWindowSec))
        return false;

    simtime_t expected = st.lastArrival + secondsToSimTime(pkt->getPeriodSec());
    devUs = std::fabs((arrivalTime - expected).dbl() * 1e6);
    st.lastArrival = arrivalTime;
    return true;
}

bool BaseSwitchDetector::hasAlerted(int flowId) const
{
    return alerted.find(flowId) != alerted.end();
}

AlarmDecision BaseSwitchDetector::makeAlarm(int flowId, double scoreUs, simtime_t delay)
{
    AlarmDecision decision;
    if (hasAlerted(flowId))
        return decision;
    alerted.insert(flowId);
    decision.alarm = true;
    decision.scoreUs = scoreUs;
    decision.reportDelay = delay;
    return decision;
}

TAPSketchDetector::TAPSketchDetector(int switchId, const ScenarioState& state, int rows, int width,
                                     simtime_t reportDelay)
    : BaseSwitchDetector(switchId, state),
      rows(std::max(1, rows)),
      width(std::max(1, width)),
      delay(reportDelay)
{
    counts.assign(this->rows, std::vector<uint64_t>(this->width, 0));
    totalDevUs.assign(this->rows, std::vector<double>(this->width, 0.0));
    seeds.resize(this->rows);
    for (int r = 0; r < this->rows; ++r)
        seeds[r] = 0x9e3779b97f4a7c15ULL ^ (static_cast<uint64_t>(r + 1) * 0xbf58476d1ce4e5b9ULL);
}

uint64_t TAPSketchDetector::mix(uint64_t x) const
{
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

int TAPSketchDetector::bucket(int flowId, int row) const
{
    uint64_t x = static_cast<uint64_t>(static_cast<uint32_t>(flowId)) ^ seeds[row];
    return static_cast<int>(mix(x) % static_cast<uint64_t>(width));
}

void TAPSketchDetector::resetWindowIfNeeded(simtime_t arrivalTime)
{
    long w = monitorWindowIndex(arrivalTime);
    if (w == currentWindow)
        return;
    currentWindow = w;
    for (auto& row : counts)
        std::fill(row.begin(), row.end(), 0);
    for (auto& row : totalDevUs)
        std::fill(row.begin(), row.end(), 0.0);
}

AlarmDecision TAPSketchDetector::observe(const CtPacket *pkt, simtime_t arrivalTime)
{
    double devUs = 0.0;
    int flowId = pkt->getFlowId();
    if (!computeAbsDeviationUs(pkt, arrivalTime, devUs))
        return AlarmDecision();

    resetWindowIfNeeded(arrivalTime);

    uint64_t minCount = std::numeric_limits<uint64_t>::max();
    double minTotal = std::numeric_limits<double>::infinity();

    for (int r = 0; r < rows; ++r) {
        int k = bucket(flowId, r);
        counts[r][k] += 1;
        totalDevUs[r][k] += devUs;
        minCount = std::min(minCount, counts[r][k]);
        minTotal = std::min(minTotal, totalDevUs[r][k]);
    }

    if (minCount == 0)
        return AlarmDecision();
    double avgDevUs = minTotal / static_cast<double>(minCount);
    if (avgDevUs > state.anomalyThresholdUs)
        return makeAlarm(flowId, avgDevUs, delay);
    return AlarmDecision();
}

std::unique_ptr<BaseSwitchDetector> createSwitchDetector(const std::string& detector,
                                                         int switchId,
                                                         const ScenarioState& state)
{
    if (detector == "tap") {
        return std::unique_ptr<BaseSwitchDetector>(
            new TAPSketchDetector(switchId, state, state.sketchDepth, state.sketchWidth,
                                  secondsToSimTime(state.tapReportDelaySec)));
    }
    throw cRuntimeError("Unsupported detector '%s' in this TAP-Sketch-only release", detector.c_str());
}
