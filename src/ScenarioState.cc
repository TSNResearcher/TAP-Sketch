#include "ScenarioState.h"

#include <cmath>
#include <limits>
#include <queue>
#include <sstream>
#include <unordered_map>

using namespace omnetpp;

namespace {
inline double nanTime()
{
    return std::numeric_limits<double>::quiet_NaN();
}
}

ScenarioState& ScenarioState::get()
{
    static ScenarioState instance;
    return instance;
}

void ScenarioState::reset()
{
    flows.clear();
    switchEdges.clear();
    hostToSwitch.clear();
    anomalousSwitchLinkKeys.clear();
    groundTruthAnomalyFlows.clear();
    firstObservableAnomalyTime.clear();
    reports.clear();
    plannedPackets = 0;
    plannedSwitchEvents = 0;
}

int ScenarioState::uniformInt(cRNG *rng, int lo, int hi) const
{
    if (hi < lo)
        return lo;
    uint32_t span = static_cast<uint32_t>(hi - lo + 1);
    return lo + static_cast<int>(rng->intRand() % span);
}

double ScenarioState::uniform01(cRNG *rng) const
{
    return rng->doubleRand();
}

uint64_t ScenarioState::edgeKey(int a, int b) const
{
    if (a > b)
        std::swap(a, b);
    return (static_cast<uint64_t>(static_cast<uint32_t>(a)) << 32) |
           static_cast<uint32_t>(b);
}

uint64_t ScenarioState::directedPortKey(int switchId, int nextNodeId) const
{
    // nextNodeId >= 0 means a switch id; nextNodeId < 0 encodes a destination host as -(hostId+1).
    return (static_cast<uint64_t>(static_cast<uint32_t>(switchId)) << 32) |
           static_cast<uint32_t>(nextNodeId);
}

void ScenarioState::buildTopology()
{
    // 31 hosts attached to 13 switches; switch graph has 13 links.
    // Together these form 44 bidirectional Ethernet links, matching the scale used by the paper.
    hostToSwitch = {
        0,0,0, 1,1, 2,2,2, 3,3, 4,4,4,
        5,5, 6,6,6, 7,7, 8,8,8, 9,9,
        10,10, 11,11, 12,12
    };

    switchEdges = {
        {0,1}, {1,2}, {2,3}, {3,4}, {4,5}, {5,6},
        {6,7}, {7,8}, {8,9}, {9,10}, {10,11}, {11,12}, {12,0}
    };
}

std::vector<int> ScenarioState::shortestSwitchPath(int srcSwitch, int dstSwitch) const
{
    const int n = 13;
    std::vector<std::vector<int>> adj(n);
    for (auto e : switchEdges) {
        adj[e.first].push_back(e.second);
        adj[e.second].push_back(e.first);
    }
    std::vector<int> prev(n, -1);
    std::queue<int> q;
    q.push(srcSwitch);
    prev[srcSwitch] = srcSwitch;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        if (u == dstSwitch)
            break;
        for (int v : adj[u]) {
            if (prev[v] == -1) {
                prev[v] = u;
                q.push(v);
            }
        }
    }

    std::vector<int> path;
    if (prev[dstSwitch] == -1) {
        path.push_back(srcSwitch);
        return path;
    }
    for (int cur = dstSwitch; cur != srcSwitch; cur = prev[cur])
        path.push_back(cur);
    path.push_back(srcSwitch);
    std::reverse(path.begin(), path.end());
    return path;
}

void ScenarioState::buildSchedulePlan()
{
    struct PlanEvent {
        double timeSec = 0.0;
        int flowId = -1;
        int seq = -1;
        int routeIndex = -1;
        uint64_t order = 0;
    };
    struct LaterEvent {
        bool operator()(const PlanEvent& a, const PlanEvent& b) const
        {
            if (a.timeSec != b.timeSec)
                return a.timeSec > b.timeSec;
            return a.order > b.order;
        }
    };

    std::priority_queue<PlanEvent, std::vector<PlanEvent>, LaterEvent> events;
    uint64_t order = 0;
    plannedPackets = 0;
    plannedSwitchEvents = 0;

    for (auto& f : flows) {
        f.schedule.clear();
        if (f.route.empty())
            continue;

        int seq = 0;
        for (double t = f.firstSendSec; t <= simDurationSec + 1e-12; t += f.periodSec, ++seq) {
            PacketSchedule ps;
            ps.hostSendSec = t;
            ps.destinationArrivalSec = nanTime();
            ps.switchArrivalSec.assign(f.route.size(), nanTime());
            ps.switchDepartureSec.assign(f.route.size(), nanTime());
            f.schedule.push_back(ps);

            events.push(PlanEvent{t + linkDelaySec, f.id, seq, 0, order++});
        }
        plannedPackets += static_cast<long>(f.schedule.size());
    }

    std::unordered_map<uint64_t, double> portNextAvailable;
    const double slot = std::max(0.0, scheduleSlotSec);

    while (!events.empty()) {
        PlanEvent ev = events.top();
        events.pop();

        if (ev.flowId < 0 || ev.flowId >= static_cast<int>(flows.size()))
            continue;
        FlowInfo& f = flows[ev.flowId];
        if (ev.seq < 0 || ev.seq >= static_cast<int>(f.schedule.size()))
            continue;
        if (ev.routeIndex < 0 || ev.routeIndex >= static_cast<int>(f.route.size()))
            continue;

        PacketSchedule& ps = f.schedule[ev.seq];
        const int currentSwitch = f.route[ev.routeIndex];
        const bool hasNextSwitch = (ev.routeIndex + 1 < static_cast<int>(f.route.size()));
        const int nextNodeId = hasNextSwitch ? f.route[ev.routeIndex + 1] : -1 - f.dstHost;
        const uint64_t portKey = directedPortKey(currentSwitch, nextNodeId);

        double portReady = 0.0;
        auto it = portNextAvailable.find(portKey);
        if (it != portNextAvailable.end())
            portReady = it->second;

        const double arrival = ev.timeSec;
        const double departure = std::max(arrival, portReady);
        ps.switchArrivalSec[ev.routeIndex] = arrival;
        ps.switchDepartureSec[ev.routeIndex] = departure;
        portNextAvailable[portKey] = departure + slot;
        plannedSwitchEvents++;

        const double nextArrival = departure + linkDelaySec;
        if (hasNextSwitch) {
            events.push(PlanEvent{nextArrival, ev.flowId, ev.seq, ev.routeIndex + 1, order++});
        }
        else {
            ps.destinationArrivalSec = nextArrival;
        }
    }
}

void ScenarioState::configure(cSimpleModule *owner)
{
    reset();
    buildTopology();

    detectorName = "tap";
    flowCount = owner->par("flowCount").intValue();
    jitterEnabled = owner->par("jitter").boolValue();
    multiLinkAnomaly = owner->par("multiLinkAnomaly").boolValue();
    anomalyLinks = owner->par("anomalyLinks").intValue();
    simDurationSec = owner->par("simDuration").doubleValue();
    anomalyStartSec = owner->par("anomalyStart").doubleValue();
    linkDelaySec = owner->par("linkDelay").doubleValue();
    anomalyThresholdUs = owner->par("anomalyThresholdUs").doubleValue();
    anomalyMinOffsetUs = owner->par("anomalyMinOffsetUs").doubleValue();
    maxAnomalyOffsetUs = owner->par("maxAnomalyOffsetUs").doubleValue();
    jitterStdUs = owner->par("jitterStdUs").doubleValue();
    jitterClipUs = owner->par("jitterClipUs").doubleValue();
    sketchDepth = owner->par("sketchDepth").intValue();
    sketchWidth = owner->par("sketchWidth").intValue();
    dedupWindowSec = owner->par("dedupWindow").doubleValue();
    tapReportDelaySec = owner->par("tapReportDelay").doubleValue();
    scheduleSlotSec = owner->par("scheduleSlot").doubleValue();

    cRNG *rng = owner->getRNG(0);
    const double periods[] = {0.004, 0.008, 0.016, 0.032};
    const double deadlines[] = {10e-6, 100e-6, 1000e-6};

    flows.reserve(flowCount);
    std::map<uint64_t, int> edgeUsage;

    for (int i = 0; i < flowCount; ++i) {
        FlowInfo f;
        f.id = i;
        f.srcHost = uniformInt(rng, 0, 30);
        do {
            f.dstHost = uniformInt(rng, 0, 30);
        } while (f.dstHost == f.srcHost);
        f.srcSwitch = getHostSwitch(f.srcHost);
        f.dstSwitch = getHostSwitch(f.dstHost);
        f.route = shortestSwitchPath(f.srcSwitch, f.dstSwitch);
        f.periodSec = periods[uniformInt(rng, 0, 3)];
        f.deadlineSec = deadlines[uniformInt(rng, 0, 2)];
        f.firstSendSec = uniform01(rng) * f.periodSec;
        flows.push_back(f);

        for (size_t k = 1; k < f.route.size(); ++k)
            edgeUsage[edgeKey(f.route[k-1], f.route[k])]++;
    }

    std::vector<std::pair<uint64_t,int>> candidates;
    for (auto e : switchEdges) {
        uint64_t key = edgeKey(e.first, e.second);
        int usage = edgeUsage[key];
        if (usage > 0)
            candidates.push_back({key, usage});
    }
    // Prefer used links so that every run has meaningful ground-truth anomalies. The order is still randomized.
    for (size_t i = 0; i < candidates.size(); ++i) {
        size_t j = i + static_cast<size_t>(uniformInt(rng, 0, static_cast<int>(candidates.size() - i - 1)));
        std::swap(candidates[i], candidates[j]);
    }

    int selectedLinks = multiLinkAnomaly ? std::max(2, anomalyLinks) : 1;
    selectedLinks = std::min(selectedLinks, static_cast<int>(candidates.size()));
    for (int i = 0; i < selectedLinks; ++i)
        anomalousSwitchLinkKeys.insert(candidates[i].first);

    for (auto& f : flows)
        f.affectedByConfiguredAnomaly = routeContainsConfiguredAnomaly(f);

    buildSchedulePlan();

    EV_INFO << "Configured scenario: detector=" << detectorName
            << " flows=" << flowCount
            << " jitter=" << jitterEnabled
            << " multiLinkAnomaly=" << multiLinkAnomaly
            << " anomalousLinks=" << anomalousSwitchLinkKeys.size()
            << " plannedPackets=" << plannedPackets
            << " plannedSwitchEvents=" << plannedSwitchEvents
            << " scheduleSlotSec=" << scheduleSlotSec << "\n";
}

const FlowInfo& ScenarioState::getFlow(int flowId) const
{
    if (flowId < 0 || flowId >= static_cast<int>(flows.size()))
        throw cRuntimeError("Unknown flow id %d", flowId);
    return flows[flowId];
}

int ScenarioState::getHostSwitch(int hostId) const
{
    if (hostId < 0 || hostId >= static_cast<int>(hostToSwitch.size()))
        throw cRuntimeError("Unknown host id %d", hostId);
    return hostToSwitch[hostId];
}

const PacketSchedule& ScenarioState::getPacketSchedule(int flowId, int seq) const
{
    const FlowInfo& f = getFlow(flowId);
    if (seq < 0 || seq >= static_cast<int>(f.schedule.size()))
        throw cRuntimeError("Unknown packet schedule: flow=%d seq=%d", flowId, seq);
    return f.schedule[seq];
}

int ScenarioState::routeIndexOfSwitch(const FlowInfo& f, int switchId) const
{
    for (size_t i = 0; i < f.route.size(); ++i) {
        if (f.route[i] == switchId)
            return static_cast<int>(i);
    }
    return -1;
}

double ScenarioState::expectedHostSendSec(int flowId, int seq) const
{
    return getPacketSchedule(flowId, seq).hostSendSec;
}

double ScenarioState::expectedSwitchArrivalSec(int flowId, int seq, int switchId) const
{
    const FlowInfo& f = getFlow(flowId);
    if (seq < 0 || seq >= static_cast<int>(f.schedule.size()))
        return nanTime();
    int idx = routeIndexOfSwitch(f, switchId);
    if (idx < 0 || idx >= static_cast<int>(f.schedule[seq].switchArrivalSec.size()))
        return nanTime();
    return f.schedule[seq].switchArrivalSec[idx];
}

double ScenarioState::expectedSwitchDepartureSec(int flowId, int seq, int switchId) const
{
    const FlowInfo& f = getFlow(flowId);
    if (seq < 0 || seq >= static_cast<int>(f.schedule.size()))
        return nanTime();
    int idx = routeIndexOfSwitch(f, switchId);
    if (idx < 0 || idx >= static_cast<int>(f.schedule[seq].switchDepartureSec.size()))
        return nanTime();
    return f.schedule[seq].switchDepartureSec[idx];
}

double ScenarioState::expectedDestinationArrivalSec(int flowId, int seq) const
{
    const FlowInfo& f = getFlow(flowId);
    if (seq < 0 || seq >= static_cast<int>(f.schedule.size()))
        return nanTime();
    return f.schedule[seq].destinationArrivalSec;
}

bool ScenarioState::isAnomalousSwitchLink(int a, int b) const
{
    return anomalousSwitchLinkKeys.count(edgeKey(a, b)) != 0;
}

bool ScenarioState::routeContainsConfiguredAnomaly(const FlowInfo& f) const
{
    for (size_t k = 1; k < f.route.size(); ++k) {
        if (isAnomalousSwitchLink(f.route[k-1], f.route[k]))
            return true;
    }
    return false;
}

void ScenarioState::markFlowAnomalyObservable(int flowId, simtime_t observableTime)
{
    groundTruthAnomalyFlows.insert(flowId);
    auto it = firstObservableAnomalyTime.find(flowId);
    if (it == firstObservableAnomalyTime.end() || observableTime < it->second)
        firstObservableAnomalyTime[flowId] = observableTime;
}

void ScenarioState::recordReport(const std::string& detector, int flowId, int sourceId,
                                 const std::string& sourceType, simtime_t reportTime,
                                 double scoreUs)
{
    ReportRecord r;
    r.detector = detector;
    r.flowId = flowId;
    r.sourceId = sourceId;
    r.sourceType = sourceType;
    r.reportTime = reportTime;
    r.scoreUs = scoreUs;
    reports.push_back(r);
}

int ScenarioState::detectorCode(const std::string& detector) const
{
    return detector == "tap" ? 1 : 0;
}

double ScenarioState::estimateMemoryKB(const std::string& detector) const
{
    if (detector != "tap")
        return 0.0;

    double sketchBytes = 12.0 * sketchDepth * sketchWidth;
    double stateBytes = 16.0 * flowCount;
    return (sketchBytes + stateBytes) / 1024.0;
}

void ScenarioState::emitScalars(cSimpleModule *owner) const
{
    std::map<int, ReportRecord> firstReportByFlow;
    for (const auto& r : reports) {
        auto it = firstReportByFlow.find(r.flowId);
        if (it == firstReportByFlow.end() || r.reportTime < it->second.reportTime)
            firstReportByFlow[r.flowId] = r;
    }

    int trueAnomalies = static_cast<int>(groundTruthAnomalyFlows.size());
    int reported = static_cast<int>(firstReportByFlow.size());
    int tp = 0;
    int fp = 0;
    double dtSumMs = 0.0;
    int dtCount = 0;

    for (const auto& kv : firstReportByFlow) {
        int flowId = kv.first;
        const ReportRecord& r = kv.second;
        auto gtIt = firstObservableAnomalyTime.find(flowId);
        if (gtIt != firstObservableAnomalyTime.end() && r.reportTime >= gtIt->second) {
            tp++;
            dtSumMs += (r.reportTime - gtIt->second).dbl() * 1000.0;
            dtCount++;
        }
        else {
            fp++;
        }
    }
    int fn = std::max(0, trueAnomalies - tp);

    double precision = reported > 0 ? static_cast<double>(tp) / reported : 1.0;
    double recall = trueAnomalies > 0 ? static_cast<double>(tp) / trueAnomalies : 1.0;
    double f1 = (precision + recall) > 0.0 ? 2.0 * precision * recall / (precision + recall) : 0.0;
    double re = trueAnomalies > 0 ? std::fabs(static_cast<double>(trueAnomalies - reported)) / trueAnomalies : 0.0;
    double avgDtMs = dtCount > 0 ? dtSumMs / dtCount : 0.0;

    owner->recordScalar("detectorCode", detectorCode(detectorName));
    owner->recordScalar("flowCount", flowCount);
    owner->recordScalar("jitter", jitterEnabled ? 1 : 0);
    owner->recordScalar("multiLinkAnomaly", multiLinkAnomaly ? 1 : 0);
    owner->recordScalar("configuredAnomalousLinks", static_cast<long>(anomalousSwitchLinkKeys.size()));
    owner->recordScalar("trueAnomalyFlows", trueAnomalies);
    owner->recordScalar("reportedFlows", reported);
    owner->recordScalar("truePositives", tp);
    owner->recordScalar("falsePositives", fp);
    owner->recordScalar("falseNegatives", fn);
    owner->recordScalar("precision", precision);
    owner->recordScalar("recall", recall);
    owner->recordScalar("f1", f1);
    owner->recordScalar("relativeError", re);
    owner->recordScalar("avgDetectingTimeMs", avgDtMs);
    owner->recordScalar("memoryKB", estimateMemoryKB(detectorName));
    owner->recordScalar("sketchDepth", sketchDepth);
    owner->recordScalar("sketchWidth", sketchWidth);
    owner->recordScalar("anomalyThresholdUs", anomalyThresholdUs);
    owner->recordScalar("anomalyMinOffsetUs", anomalyMinOffsetUs);
    owner->recordScalar("maxAnomalyOffsetUs", maxAnomalyOffsetUs);
    owner->recordScalar("scheduleSlotUs", scheduleSlotSec * 1e6);
    owner->recordScalar("plannedPackets", plannedPackets);
    owner->recordScalar("plannedSwitchEvents", plannedSwitchEvents);
}
