package tapsketch;

simple ScenarioManager
{
    parameters:
        @class(ScenarioManager);
        int flowCount = default(1000);
        bool jitter = default(false);
        bool multiLinkAnomaly = default(false);
        int anomalyLinks = default(4);
        double simDuration @unit(s) = default(0.35s);
        double anomalyStart @unit(s) = default(0.10s);
        double linkDelay @unit(s) = default(4us);
        double anomalyThresholdUs = default(500);
        double anomalyMinOffsetUs = default(500);
        double maxAnomalyOffsetUs = default(4000);
        double jitterStdUs = default(50);
        double jitterClipUs = default(250);
        int sketchDepth = default(3);
        int sketchWidth = default(1000);
        double dedupWindow @unit(s) = default(0s);
        double tapReportDelay @unit(s) = default(0.8ms);
        double scheduleSlot @unit(s) = default(0.5us);
}
