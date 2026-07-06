namespace SmibConfigTool.Models;

public sealed class NetworkSetup
{
    public string Mac { get; set; } = "";
    public string Ip { get; set; } = "";
    public string Mask { get; set; } = "";
    public string Gateway { get; set; } = "";
    public string Dns { get; set; } = "0.0.0.0";
    public string NodeName { get; set; } = "";
    public string AssetNumber { get; set; } = "";
    public int SasAddress { get; set; } = 1;
    public bool AftEnabled { get; set; } = true;
    public bool EftEnabled { get; set; } = true;
    public int UdpPort { get; set; } = 30624;
    public int TcpPort { get; set; } = 30625;
    public string RemoteIp { get; set; } = "0.0.0.0";
    public string RemoteName { get; set; } = "";
    public int RemotePort { get; set; } = 1;
    public string RemotePath { get; set; } = "";
    public string RemoteMode { get; set; } = "Client";
    public string RemoteProtocol { get; set; } = "TCP";

    public static NetworkSetup FromDevice(SmibDevice device) => new()
    {
        Mac = device.Mac,
        Ip = device.Ip,
        Mask = device.Mask,
        Gateway = device.Gateway,
        NodeName = device.Name,
        AssetNumber = device.AssetNo,
        UdpPort = device.UdpPort,
        TcpPort = device.TcpPort
    };
}
