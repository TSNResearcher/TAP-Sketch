#ifndef ANOMALY_DETECTORS_H_
#define ANOMALY_DETECTORS_H_

#include <omnetpp.h>
#include "CTMessages_m.h"
#include "ScenarioState.h"
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct AlarmDecision
{
    bool alarm = false;
    double scoreUs = 0.0;
    ::omnetpp::simtime_t reportDelay = SIMTIME_ZERO;
};

class BaseSwitchDetector
{
  public:
    BaseSwitchDetector(int switchId, const ScenarioState& state);
    virtual ~BaseSwitchDetector() = default;
    virtual AlarmDecision observe(const CtPacket *pkt, ::omnetpp::simtime_t arrivalTime) = 0;
    virtual std::string name() const = 0;

  protected:
    struct TimingState {
        bool seen = false;
        ::omnetpp::simtime_t lastArrival = SIMTIME_ZERO;
    };

    bool computeAbsDeviationUs(const CtPacket *pkt, ::omnetpp::simtime_t arrivalTime, double& devUs);
    bool hasAlerted(int flowId) const;
    AlarmDecision makeAlarm(int flowId, double scoreUs, ::omnetpp::simtime_t delay);

    int switchId;
    const ScenarioState& state;
    std::unordered_map<int, TimingState> timing;
    std::unordered_set<int> alerted;
};

class TAPSketchDetector : public BaseSwitchDetector
{
  public:
    TAPSketchDetector(int switchId, const ScenarioState& state, int rows, int width,
                      ::omnetpp::simtime_t reportDelay);
    AlarmDecision observe(const CtPacket *pkt, ::omnetpp::simtime_t arrivalTime) override;
    std::string name() const override { return "tap"; }

  private:
    uint64_t mix(uint64_t x) const;
    int bucket(int flowId, int row) const;
    void resetWindowIfNeeded(::omnetpp::simtime_t arrivalTime);

    int rows;
    int width;
    ::omnetpp::simtime_t delay;
    long currentWindow = -1;
    std::vector<std::vector<uint64_t>> counts;
    std::vector<std::vector<double>> totalDevUs;
    std::vector<uint64_t> seeds;
};

std::unique_ptr<BaseSwitchDetector> createSwitchDetector(const std::string& detector,
                                                         int switchId,
                                                         const ScenarioState& state);

#endif
