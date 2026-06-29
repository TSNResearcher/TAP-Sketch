#include "CTMessages_m.h"
#include "ScenarioState.h"

#include <omnetpp.h>
#include <algorithm>

namespace {
inline ::omnetpp::simtime_t secondsToSimTime(double seconds)
{
    return ::omnetpp::SimTime(seconds);
}
}

using namespace omnetpp;

class TsnHost : public cSimpleModule
{
  public:
    int numInitStages() const override { return 2; }

  protected:
    int hostId = -1;

    void initialize(int stage) override;
    void handleMessage(cMessage *msg) override;
    void scheduleTraffic();
    void generatePacket(GenerateEvent *ev);
    void handleReceivedPacket(CtPacket *pkt);
};

void TsnHost::initialize(int stage)
{
    if (stage == 0) {
        hostId = par("hostId").intValue();
    }
    else if (stage == 1) {
        scheduleTraffic();
    }
}

void TsnHost::scheduleTraffic()
{
    const ScenarioState& state = ScenarioState::get();
    for (const auto& f : state.getFlows()) {
        if (f.srcHost != hostId)
            continue;
        for (int seq = 0; seq < f.sequenceCount(); ++seq) {
            const double ideal = state.expectedHostSendSec(f.id, seq);
            double jitterSec = 0.0;
            if (state.jitterEnabled) {
                double jitterUs = normal(0.0, state.jitterStdUs);
                jitterUs = std::max(-state.jitterClipUs, std::min(state.jitterClipUs, jitterUs));
                jitterSec = jitterUs * 1e-6;
            }
            double actual = std::max(0.0, ideal + jitterSec);
            GenerateEvent *ev = new GenerateEvent("generate");
            ev->setFlowId(f.id);
            ev->setSeq(seq);
            ev->setIdealSendTimeSec(ideal);
            ev->setActualSendTimeSec(actual);
            ev->setSourceJitterSec(jitterSec);
            scheduleAt(secondsToSimTime(actual), ev);
        }
    }
}

void TsnHost::generatePacket(GenerateEvent *ev)
{
    const ScenarioState& state = ScenarioState::get();
    const FlowInfo& f = state.getFlow(ev->getFlowId());

    CtPacket *pkt = new CtPacket("ct");
    pkt->setByteLength(128);
    pkt->setFlowId(f.id);
    pkt->setSeq(ev->getSeq());
    pkt->setSrcHost(f.srcHost);
    pkt->setDstHost(f.dstHost);
    pkt->setRouteArraySize(f.route.size());
    for (size_t i = 0; i < f.route.size(); ++i)
        pkt->setRoute(i, f.route[i]);
    pkt->setRouteIndex(0);
    pkt->setPeriodSec(f.periodSec);
    pkt->setDeadlineSec(f.deadlineSec);
    pkt->setIdealSendTimeSec(ev->getIdealSendTimeSec());
    pkt->setActualSendTimeSec(ev->getActualSendTimeSec());
    pkt->setSourceJitterSec(ev->getSourceJitterSec());
    pkt->setGroundTruthAnomaly(false);

    send(pkt, "port$o");
    delete ev;
}

void TsnHost::handleReceivedPacket(CtPacket *pkt)
{
    delete pkt;
}

void TsnHost::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage()) {
        GenerateEvent *ev = check_and_cast<GenerateEvent *>(msg);
        generatePacket(ev);
    }
    else {
        CtPacket *pkt = check_and_cast<CtPacket *>(msg);
        handleReceivedPacket(pkt);
    }
}

Define_Module(TsnHost);
