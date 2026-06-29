package tapsketch;

simple TsnHost
{
    parameters:
        @class(TsnHost);
        int hostId;
        @display("i=device/pc");
    gates:
        inout port;
}
