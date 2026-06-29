// CTMessages.msg
// Message definitions for the TAP-Sketch TSN anomaly-detection simulator.

packet CtPacket
{
    int flowId;
    int seq;
    int srcHost;
    int dstHost;
    int route[];                 // switch ids from source access switch to destination access switch
    int routeIndex;              // index of the switch currently processing the packet
    double periodSec;
    double deadlineSec;
    double idealSendTimeSec;
    double actualSendTimeSec;
    double sourceJitterSec;
    bool groundTruthAnomaly;     // set after the packet traverses an anomalous link
}

message GenerateEvent
{
    int flowId;
    int seq;
    double idealSendTimeSec;
    double actualSendTimeSec;
    double sourceJitterSec;
}
