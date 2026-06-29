#ifndef SCENARIO_STATE_H_
#define SCENARIO_STATE_H_

#include <omnetpp.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

struct PacketSchedule
{
    double hostSendSec = 0.0;
    double destinationArrivalSec = 0.0;
    std::vector<double> switchArrivalSec;     // indexed by FlowInfo::route index
    std::vector<double> switchDepartureSec;   // indexed by FlowInfo::route index
};

struct FlowInfo
{
    int id = -1;
    int srcHost = -1;
    int dstHost = -1;
    int srcSwitch = -1;
    int dstSwitch = -1;
    std::vector<int> route;       // source switch ... destination switch
    double periodSec = 0.004;
    double deadlineSec = 100e-6;
    double firstSendSec = 0.0;
    bool affectedByConfiguredAnomaly = false;
    std::vector<PacketSchedule> schedule;

    int sequenceCount() const { return static_cast<int>(schedule.size()); }
};

struct ReportRecord
{
    std::string detector;
    int flowId = -1;
    int sourceId = -1;
    std::string sourceType;
    omnetpp::simtime_t reportTime;
    double scoreUs = 0.0;
};

class ScenarioState
{
  public:
    static ScenarioState& get();

    void reset();
    void configure(omnetpp::cSimpleModule *owner);

    const std::vector<FlowInfo>& getFlows() const { return flows; }
    const FlowInfo& getFlow(int flowId) const;
    int getHostSwitch(int hostId) const;

    bool isAnomalousSwitchLink(int a, int b) const;
    bool routeContainsConfiguredAnomaly(const FlowInfo& f) const;
    void markFlowAnomalyObservable(int flowId, omnetpp::simtime_t observableTime);
    void recordReport(const std::string& detector, int flowId, int sourceId,
                      const std::string& sourceType, omnetpp::simtime_t reportTime,
                      double scoreUs);

    // Offline TSN plan created before the simulation starts.
    const PacketSchedule& getPacketSchedule(int flowId, int seq) const;
    int routeIndexOfSwitch(const FlowInfo& f, int switchId) const;
    double expectedHostSendSec(int flowId, int seq) const;
    double expectedSwitchArrivalSec(int flowId, int seq, int switchId) const;
    double expectedSwitchDepartureSec(int flowId, int seq, int switchId) const;
    double expectedDestinationArrivalSec(int flowId, int seq) const;

    void emitScalars(omnetpp::cSimpleModule *owner) const;
    double estimateMemoryKB(const std::string& detector) const;
    int detectorCode(const std::string& detector) const;

    // Scenario parameters read from ScenarioManager.ned / omnetpp.ini.
    std::string detectorName = "tap";
    int flowCount = 1000;
    bool jitterEnabled = false;
    bool multiLinkAnomaly = false;
    int anomalyLinks = 1;
    double simDurationSec = 0.35;
    double anomalyStartSec = 0.10;
    double linkDelaySec = 4e-6;
    double anomalyThresholdUs = 500.0;
    double anomalyMinOffsetUs = 500.0;
    double maxAnomalyOffsetUs = 4000.0;
    double jitterStdUs = 50.0;
    double jitterClipUs = 250.0;
    int sketchDepth = 3;
    int sketchWidth = 1000;
    double dedupWindowSec = 0.0;
    double tapReportDelaySec = 0.0008;

    // A small reserved egress slot used by the offline planner to emulate TAS/GCL non-overlap.
    // This does not change the NED channel delay; switches wait until their planned departure time.
    double scheduleSlotSec = 0.5e-6;

    // Topology data, shared by all modules.
    std::vector<std::pair<int,int>> switchEdges;
    std::vector<int> hostToSwitch;

  private:
    ScenarioState() = default;

    void buildTopology();
    void buildSchedulePlan();
    std::vector<int> shortestSwitchPath(int srcSwitch, int dstSwitch) const;
    uint64_t edgeKey(int a, int b) const;
    uint64_t directedPortKey(int switchId, int nextNodeId) const;
    int uniformInt(omnetpp::cRNG *rng, int lo, int hi) const;
    double uniform01(omnetpp::cRNG *rng) const;

    std::vector<FlowInfo> flows;
    std::set<uint64_t> anomalousSwitchLinkKeys;
    std::unordered_set<int> groundTruthAnomalyFlows;
    std::unordered_map<int, omnetpp::simtime_t> firstObservableAnomalyTime;
    std::vector<ReportRecord> reports;
    long plannedPackets = 0;
    long plannedSwitchEvents = 0;
};

#endif
