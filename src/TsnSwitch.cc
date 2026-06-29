#include "AnomalyDetectors.h"
#include "CTMessages_m.h"
#include "ScenarioState.h"

#include <omnetpp.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {
inline ::omnetpp::simtime_t secondsToSimTime(double seconds)
{
    return ::omnetpp::SimTime(seconds);
}
}

using namespace omnetpp;

class TsnSwitch : public cSimpleModule
{
  public:
    int numInitStages() const override { return 2; }

  protected:
    int switchId = -1;
    std::unique_ptr<BaseSwitchDetector> detector;

    void initialize(int stage) override;
    void handleMessage(cMessage *msg) override;
    int findGateTo(const char *moduleBaseName, int moduleIndex) const;
    simtime_t plannedWaitFor(CtPacket *pkt) const;
    void forwardPacket(CtPacket *pkt);
};

void TsnSwitch::initialize(int stage)
{
    if (stage == 0) {
        switchId = par("switchId").intValue();
    }
    else if (stage == 1) {
        ScenarioState& state = ScenarioState::get();
        detector = createSwitchDetector(state.detectorName, switchId, state);
    }
}

int TsnSwitch::findGateTo(const char *moduleBaseName, int moduleIndex) const
{
    int n = gateSize("port");
    for (int i = 0; i < n; ++i) {
        const cGate *out = gate("port$o", i);
        if (!out->isConnected())
            continue;
        const cGate *end = out->getPathEndGate();
        const cModule *peer = end->getOwnerModule();
        if (std::string(peer->getName()) == moduleBaseName && peer->getIndex() == moduleIndex)
            return i;
    }
    throw cRuntimeError("Switch %d has no gate to %s[%d]", switchId, moduleBaseName, moduleIndex);
}

simtime_t TsnSwitch::plannedWaitFor(CtPacket *pkt) const
{
    const ScenarioState& state = ScenarioState::get();
    const double plannedDeparture = state.expectedSwitchDepartureSec(pkt->getFlowId(), pkt->getSeq(), switchId);
    if (!std::isfinite(plannedDeparture))
        return SIMTIME_ZERO;
    const double waitSec = plannedDeparture - simTime().dbl();
    if (waitSec <= 0.0)
        return SIMTIME_ZERO;
    return secondsToSimTime(waitSec);
}

void TsnSwitch::handleMessage(cMessage *msg)
{
    CtPacket *pkt = check_and_cast<CtPacket *>(msg);
    ScenarioState& state = ScenarioState::get();

    if (pkt->getGroundTruthAnomaly())
        state.markFlowAnomalyObservable(pkt->getFlowId(), simTime());

    if (detector) {
        AlarmDecision decision = detector->observe(pkt, simTime());
        if (decision.alarm) {
            state.recordReport(detector->name(), pkt->getFlowId(), switchId, "switch",
                               simTime() + decision.reportDelay, decision.scoreUs);
        }
    }

    forwardPacket(pkt);
}

void TsnSwitch::forwardPacket(CtPacket *pkt)
{
    ScenarioState& state = ScenarioState::get();
    int routeSize = pkt->getRouteArraySize();
    int routeIndex = pkt->getRouteIndex();

    if (routeIndex < 0 || routeIndex >= routeSize || pkt->getRoute(routeIndex) != switchId) {
        // Be tolerant of unusual arrivals and recover the current route index.
        for (int i = 0; i < routeSize; ++i) {
            if (pkt->getRoute(i) == switchId) {
                routeIndex = i;
                pkt->setRouteIndex(i);
                break;
            }
        }
    }

    simtime_t plannedWait = plannedWaitFor(pkt);
    simtime_t departureTime = simTime() + plannedWait;

    if (routeIndex + 1 < routeSize) {
        int nextSwitch = pkt->getRoute(routeIndex + 1);
        int gateIndex = findGateTo("s", nextSwitch);
        pkt->setRouteIndex(routeIndex + 1);

        simtime_t extraDelay = SIMTIME_ZERO;
        if (state.isAnomalousSwitchLink(switchId, nextSwitch) && departureTime.dbl() >= state.anomalyStartSec) {
            double lo = std::min(state.anomalyMinOffsetUs, state.maxAnomalyOffsetUs);
            double hi = std::max(state.anomalyMinOffsetUs, state.maxAnomalyOffsetUs);
            double extraUs = (hi > lo) ? uniform(lo, hi) : lo;
            extraDelay = secondsToSimTime(extraUs * 1e-6);
            pkt->setGroundTruthAnomaly(true);
        }
        sendDelayed(pkt, plannedWait + extraDelay, "port$o", gateIndex);
    }
    else {
        int gateIndex = findGateTo("h", pkt->getDstHost());
        sendDelayed(pkt, plannedWait, "port$o", gateIndex);
    }
}

Define_Module(TsnSwitch);
