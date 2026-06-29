package tapsketch;

simple TsnSwitch
{
    parameters:
        @class(TsnSwitch);
        int switchId;
        @display("i=device/switch");
    gates:
        inout port[];
}
