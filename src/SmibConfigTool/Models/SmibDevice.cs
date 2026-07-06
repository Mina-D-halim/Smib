namespace SmibConfigTool.Models;

public sealed class SmibDevice
{
    public string SmibId { get; set; } = "";
    public string Mac { get; set; } = "";
    public string Ip { get; set; } = "";
    public string Mask { get; set; } = "";
    public string Gateway { get; set; } = "";
    public string AppId { get; set; } = "";
    public string Version { get; set; } = "";
    public string AssetNo { get; set; } = "";
    public string Name { get; set; } = "";
    public string Card { get; set; } = "";
    public string Info { get; set; } = "";
    public string TransportIp { get; set; } = "";
    public int Cid0 { get; set; }
    public int Cid1 { get; set; }
    public int Cid2 { get; set; }
    public int UdpPort { get; set; } = 30624;
    public int TcpPort { get; set; } = 30625;
    public int Flags { get; set; } = 1;
    public bool IsSimulated { get; set; }

    public static SmibDevice BootloaderSample() => new()
    {
        SmibId = "002A004B:3233510D:32353233",
        Mac = "10:20:30:2C:63:75",
        Ip = "192.168.10.116",
        Mask = "255.255.255.0",
        Gateway = "192.168.10.1",
        AppId = "E2SUF4_BOOT",
        Version = "1.3",
        AssetNo = "1016",
        Name = "bootloadertest",
        Card = "no reader",
        Info = "local simulator sample",
        Cid0 = 2752587,
        Cid1 = 842223885,
        Cid2 = 842347059,
        IsSimulated = true
    };
}
