#include <omnetpp.h>

using namespace omnetpp;

class Controller : public cSimpleModule
{
  protected:
    void initialize() override {}
    void handleMessage(cMessage *msg) override { delete msg; }
};

Define_Module(Controller);
