#include "ScenarioState.h"

#include <omnetpp.h>

using namespace omnetpp;

class ScenarioManager : public cSimpleModule
{
  public:
    int numInitStages() const override { return 2; }

  protected:
    void initialize(int stage) override
    {
        if (stage == 0)
            ScenarioState::get().configure(this);
    }

    void handleMessage(cMessage *msg) override
    {
        delete msg;
    }

    void finish() override
    {
        ScenarioState::get().emitScalars(this);
    }
};

Define_Module(ScenarioManager);
