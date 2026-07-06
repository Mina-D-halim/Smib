using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Text.Json;

const int udpPort = 30624;
const int tcpPort = 30625;
var config = BoardConfig.Load();

var cts = new CancellationTokenSource();
Console.CancelKeyPress += (_, e) =>
{
    e.Cancel = true;
    cts.Cancel();
};

Console.WriteLine("SMIB Board Network Simulator");
Console.WriteLine($"UDP browse: 0.0.0.0:{udpPort}");
Console.WriteLine($"TCP commands: 0.0.0.0:{tcpPort}");
Console.WriteLine($"Config: {BoardConfig.StorePath}");
Console.WriteLine("Open SmibConfigTool and press Search.");
Console.WriteLine("Press Ctrl+C to stop.");

await Task.WhenAll(
    RunUdpBrowseAsync(cts.Token),
    RunTcpCommandsAsync(cts.Token));

async Task RunUdpBrowseAsync(CancellationToken cancellationToken)
{
    using var udp = new UdpClient(new IPEndPoint(IPAddress.Any, udpPort));

    while (!cancellationToken.IsCancellationRequested)
    {
        try
        {
            var request = await udp.ReceiveAsync(cancellationToken);
            var command = Encoding.ASCII.GetString(request.Buffer).Trim();
            Console.WriteLine($"UDP <= {request.RemoteEndPoint} {command}");

            if (!IsCommand(command, "browse"))
            {
                continue;
            }

            var response = Encoding.UTF8.GetBytes(DiscoveryJson(config));
            await udp.SendAsync(response, response.Length, request.RemoteEndPoint);
            Console.WriteLine($"UDP => {request.RemoteEndPoint} discovery");
        }
        catch (OperationCanceledException)
        {
            break;
        }
    }
}

async Task RunTcpCommandsAsync(CancellationToken cancellationToken)
{
    var listener = new TcpListener(IPAddress.Any, tcpPort);
    listener.Start();

    try
    {
        while (!cancellationToken.IsCancellationRequested)
        {
            using var client = await listener.AcceptTcpClientAsync(cancellationToken);
            var remote = client.Client.RemoteEndPoint;
            await using var stream = client.GetStream();

            var buffer = new byte[1024];
            var read = await stream.ReadAsync(buffer, cancellationToken);
            var command = Encoding.UTF8.GetString(buffer, 0, read).Trim();
            Console.WriteLine($"TCP <= {remote} {command}");

            var responseText = ResponseForCommand(command, config);
            var response = Encoding.UTF8.GetBytes(responseText);
            await stream.WriteAsync(response, cancellationToken);
            Console.WriteLine($"TCP => {remote} {responseText.Split('\n')[0]}");
        }
    }
    catch (OperationCanceledException)
    {
    }
    finally
    {
        listener.Stop();
    }
}

static string DiscoveryJson(BoardConfig cfg) => JsonSerializer.Serialize(new
{
    type = "smib.discovery",
    smib_id = cfg.SmibId,
    mac = cfg.Mac,
    ip = cfg.Ip,
    mask = cfg.Mask,
    gateway = cfg.Gateway,
    app_id = "E2SUF4_BOOT",
    version = "1.3",
    asset = cfg.Asset,
    name = cfg.NodeName,
    card = "STM32F407VET6"
}, BoardConfig.JsonOptions);

static string BrowseResponseJson(BoardConfig cfg) => JsonSerializer.Serialize(new
{
    cid0 = cfg.Cid0,
    cid1 = cfg.Cid1,
    cid2 = cfg.Cid2,
    seq = 1,
    tts = Environment.TickCount,
    cmd = "browse",
    port = 0,
    name = cfg.NodeName,
    asset = cfg.Asset,
    tcp_port = tcpPort,
    udp_port = udpPort,
    net_ip = cfg.Ip,
    net_mask = cfg.Mask,
    net_gw = cfg.Gateway,
    flags = cfg.Flags,
    mac = cfg.Mac,
    app_id = "E2SUF4_BOOT",
    app_type = 21,
    ver_major = 1,
    ver_minor = 3,
    uptime = Environment.TickCount / 1000,
    in_machine_balance = 0,
    result = 0
}, BoardConfig.JsonOptions);

static string NetworkJson(BoardConfig cfg) => JsonSerializer.Serialize(new
{
    type = "smib.network_setup",
    mac = cfg.Mac,
    ip = cfg.Ip,
    mask = cfg.Mask,
    gateway = cfg.Gateway,
    dns = cfg.Dns,
    node_name = cfg.NodeName,
    asset = cfg.Asset,
    sas_address = cfg.SasAddress,
    aft_enabled = cfg.AftEnabled,
    eft_enabled = cfg.EftEnabled,
    udp_port = udpPort,
    tcp_port = tcpPort,
    remote_ip = cfg.RemoteIp,
    remote_name = cfg.RemoteName,
    remote_port = cfg.RemotePort,
    remote_path = cfg.RemotePath,
    remote_mode = cfg.RemoteMode,
    remote_protocol = cfg.RemoteProtocol
}, BoardConfig.JsonOptions);

static string ResponseForCommand(string command, BoardConfig cfg)
{
    if (command.StartsWith("network set ", StringComparison.OrdinalIgnoreCase))
    {
        try
        {
            cfg.ApplyJson(command["network set ".Length..]);
            cfg.Save();
            return "OK network setup saved\n";
        }
        catch (Exception ex)
        {
            return "ERR network setup " + ex.Message + "\n";
        }
    }

    if (TryReadCommandName(command, out var commandName) && commandName == "setup")
    {
        try
        {
            cfg.ApplyJson(command);
            cfg.Save();
            return BrowseResponseJson(cfg) + "\n";
        }
        catch (Exception ex)
        {
            return "{\"cmd\":\"setup\",\"result\":1,\"error\":\"" + ex.Message.Replace("\"", "'") + "\"}\n";
        }
    }

    return (TryReadCommandName(command, out commandName) ? commandName : command.ToLowerInvariant()) switch
    {
        "browse" => DiscoveryJson(cfg) + "\n",
        "network" => NetworkJson(cfg) + "\n",
        "appsetup" => """
            {
              "type": "smib.application_setup",
              "mode": "SAS client"
            }
            """,
        "bootloader" => "OK bootloader\nReady for new Firmware update.\n",
        "fwupdate" or "fwupdate last" => """
            {
              "type": "smib.firmware_update",
              "status": "planned",
              "file_type": ".fwu"
            }
            """,
        "ping" => "OK ping\n",
        "identify" => "OK identify blink\n",
        _ => "ERR unknown command\n"
    };
}

static bool IsCommand(string text, string expected)
{
    if (text.Equals(expected, StringComparison.OrdinalIgnoreCase))
    {
        return true;
    }

    return TryReadCommandName(text, out var command) && command == expected;
}

static bool TryReadCommandName(string text, out string command)
{
    command = "";
    if (!text.TrimStart().StartsWith("{", StringComparison.Ordinal))
    {
        return false;
    }

    try
    {
        using var doc = JsonDocument.Parse(text);
        if (!doc.RootElement.TryGetProperty("cmd", out var value))
        {
            return false;
        }

        command = value.GetString()?.ToLowerInvariant() ?? "";
        return command.Length > 0;
    }
    catch (JsonException)
    {
        return false;
    }
}

public sealed class BoardConfig
{
    public static readonly JsonSerializerOptions JsonOptions = new() { WriteIndented = true };
    public static string StorePath { get; } = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
        "SmibBoardSimulator",
        "network-config.json");

    public string SmibId { get; set; } = "002A004B:3233510D:32353233";
    public int Cid0 { get; set; } = 2752587;
    public int Cid1 { get; set; } = 842223885;
    public int Cid2 { get; set; } = 842347059;
    public string Mac { get; set; } = "10:20:30:2C:63:75";
    public string Ip { get; set; } = "192.168.0.12";
    public string Mask { get; set; } = "255.255.255.0";
    public string Gateway { get; set; } = "192.168.0.1";
    public string Dns { get; set; } = "0.0.0.0";
    public string NodeName { get; set; } = "infopeak";
    public string Asset { get; set; } = "1016";
    public int SasAddress { get; set; } = 1;
    public bool AftEnabled { get; set; } = true;
    public bool EftEnabled { get; set; } = true;
    public string RemoteIp { get; set; } = "0.0.0.0";
    public string RemoteName { get; set; } = "";
    public int RemotePort { get; set; } = 1;
    public string RemotePath { get; set; } = "";
    public string RemoteMode { get; set; } = "Client";
    public string RemoteProtocol { get; set; } = "TCP";
    public int Flags { get; set; } = 1;

    public static BoardConfig Load()
    {
        if (!File.Exists(StorePath))
        {
            return new BoardConfig();
        }

        try
        {
            var json = File.ReadAllText(StorePath);
            return JsonSerializer.Deserialize<BoardConfig>(json, JsonOptions) ?? new BoardConfig();
        }
        catch
        {
            return new BoardConfig();
        }
    }

    public void Save()
    {
        var directory = Path.GetDirectoryName(StorePath);
        if (!string.IsNullOrWhiteSpace(directory))
        {
            Directory.CreateDirectory(directory);
        }

        File.WriteAllText(StorePath, JsonSerializer.Serialize(this, JsonOptions));
    }

    public void ApplyJson(string json)
    {
        using var doc = JsonDocument.Parse(json);
        var root = doc.RootElement;

        Mac = GetString(root, "mac", Mac);
        Ip = GetString(root, "net_ip", GetString(root, "ip", Ip));
        Mask = GetString(root, "net_mask", GetString(root, "mask", Mask));
        Gateway = GetString(root, "net_gw", GetString(root, "gateway", Gateway));
        Dns = GetString(root, "dns", Dns);
        NodeName = GetString(root, "name", GetString(root, "node_name", NodeName));
        Asset = GetString(root, "asset", Asset);
        Flags = GetInt(root, "flags", Flags);
        SasAddress = GetInt(root, "sas_address", SasAddress);
        AftEnabled = GetBool(root, "aft_enabled", AftEnabled);
        EftEnabled = GetBool(root, "eft_enabled", EftEnabled);
        RemoteIp = GetString(root, "server_ip", GetString(root, "remote_ip", RemoteIp));
        RemoteName = GetString(root, "remote_name", RemoteName);
        RemotePort = GetInt(root, "server_port", GetInt(root, "remote_port", RemotePort));
        RemotePath = GetString(root, "remote_path", RemotePath);
        RemoteMode = GetString(root, "remote_mode", RemoteMode);
        RemoteProtocol = GetString(root, "remote_protocol", RemoteProtocol);
    }

    private static string GetString(JsonElement root, string name, string fallback)
    {
        return root.TryGetProperty(name, out var property) ? property.ToString() : fallback;
    }

    private static int GetInt(JsonElement root, string name, int fallback)
    {
        return root.TryGetProperty(name, out var property) && property.TryGetInt32(out var value) ? value : fallback;
    }

    private static bool GetBool(JsonElement root, string name, bool fallback)
    {
        return root.TryGetProperty(name, out var property) && property.ValueKind is JsonValueKind.True or JsonValueKind.False
            ? property.GetBoolean()
            : fallback;
    }
}
