package tapsketch;

channel TsnLink extends ned.DelayChannel
{
    delay = 4us;
}

network CEVNetwork
{
    parameters:
        @display("bgb=1300,780");
    submodules:
        manager: ScenarioManager {
            @display("p=80,60;i=block/cogwheel");
        }
        controller: Controller {
            @display("p=650,55");
        }
        s[13]: TsnSwitch {
            parameters:
                switchId = index;
            @display("p=650,380,r=310");
        }
        h[31]: TsnHost {
            parameters:
                hostId = index;
            @display("p=650,380,r=360");
        }
    connections allowunconnected:
        // Host access links: 31 host links.
        h[0].port <--> TsnLink <--> s[0].port++;
        h[1].port <--> TsnLink <--> s[0].port++;
        h[2].port <--> TsnLink <--> s[0].port++;
        h[3].port <--> TsnLink <--> s[1].port++;
        h[4].port <--> TsnLink <--> s[1].port++;
        h[5].port <--> TsnLink <--> s[2].port++;
        h[6].port <--> TsnLink <--> s[2].port++;
        h[7].port <--> TsnLink <--> s[2].port++;
        h[8].port <--> TsnLink <--> s[3].port++;
        h[9].port <--> TsnLink <--> s[3].port++;
        h[10].port <--> TsnLink <--> s[4].port++;
        h[11].port <--> TsnLink <--> s[4].port++;
        h[12].port <--> TsnLink <--> s[4].port++;
        h[13].port <--> TsnLink <--> s[5].port++;
        h[14].port <--> TsnLink <--> s[5].port++;
        h[15].port <--> TsnLink <--> s[6].port++;
        h[16].port <--> TsnLink <--> s[6].port++;
        h[17].port <--> TsnLink <--> s[6].port++;
        h[18].port <--> TsnLink <--> s[7].port++;
        h[19].port <--> TsnLink <--> s[7].port++;
        h[20].port <--> TsnLink <--> s[8].port++;
        h[21].port <--> TsnLink <--> s[8].port++;
        h[22].port <--> TsnLink <--> s[8].port++;
        h[23].port <--> TsnLink <--> s[9].port++;
        h[24].port <--> TsnLink <--> s[9].port++;
        h[25].port <--> TsnLink <--> s[10].port++;
        h[26].port <--> TsnLink <--> s[10].port++;
        h[27].port <--> TsnLink <--> s[11].port++;
        h[28].port <--> TsnLink <--> s[11].port++;
        h[29].port <--> TsnLink <--> s[12].port++;
        h[30].port <--> TsnLink <--> s[12].port++;

        // Switch ring: 13 switch-switch links. Total links = 31 + 13 = 44.
        s[0].port++ <--> TsnLink <--> s[1].port++;
        s[1].port++ <--> TsnLink <--> s[2].port++;
        s[2].port++ <--> TsnLink <--> s[3].port++;
        s[3].port++ <--> TsnLink <--> s[4].port++;
        s[4].port++ <--> TsnLink <--> s[5].port++;
        s[5].port++ <--> TsnLink <--> s[6].port++;
        s[6].port++ <--> TsnLink <--> s[7].port++;
        s[7].port++ <--> TsnLink <--> s[8].port++;
        s[8].port++ <--> TsnLink <--> s[9].port++;
        s[9].port++ <--> TsnLink <--> s[10].port++;
        s[10].port++ <--> TsnLink <--> s[11].port++;
        s[11].port++ <--> TsnLink <--> s[12].port++;
        s[12].port++ <--> TsnLink <--> s[0].port++;
}
