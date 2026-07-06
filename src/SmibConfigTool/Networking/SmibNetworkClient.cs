using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Text.Json;
using SmibConfigTool.Models;

namespace SmibConfigTool.Networking;

public sealed class SmibNetworkClient
{
    public int UdpPort { get; set; } = 30624;
    public int TcpPort { get; set; } = 30625;

    public async Task<IReadOnlyList<SmibDevice>> BrowseAsync(IPAddress broadcastAddress, TimeSpan timeout, CancellationToken cancellationToken)
    {
        using var udp = new UdpClient(AddressFamily.InterNetwork);
        udp.EnableBroadcast = true;
        udp.Client.ReceiveTimeout = (int)timeout.TotalMilliseconds;

        var request = Encoding.UTF8.GetBytes("{\"cmd\":\"browse\"}\n\n");
        await udp.SendAsync(request, request.Length, new IPEndPoint(broadcastAddress, UdpPort));

        var found = new Dictionary<string, SmibDevice>(StringComparer.OrdinalIgnoreCase);
        using var cts = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
        cts.CancelAfter(timeout);

        while (!cts.IsCancellationRequested)
        {
            try
            {
                var result = await udp.ReceiveAsync(cts.Token);
                var text = Encoding.UTF8.GetString(result.Buffer);
                var device = TryParseDevice(text, result.RemoteEndPoint.Address.ToString());
                if (device is not null)
                {
                    var key = string.IsNullOrWhiteSpace(device.SmibId) ? device.Ip : device.SmibId;
                    found[key] = device;
                }
            }
            catch (OperationCanceledException)
            {
                break;
            }
            catch (SocketException)
            {
                break;
            }
        }

        return found.Values.ToList();
    }

    public async Task<string> SendTcpCommandAsync(SmibDevice device, string command, TimeSpan timeout, CancellationToken cancellationToken)
    {
        using var tcp = new TcpClient();
        using var cts = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
        cts.CancelAfter(timeout);

        var connectIp = string.IsNullOrWhiteSpace(device.TransportIp) ? device.Ip : device.TransportIp;
        await tcp.ConnectAsync(connectIp, TcpPort, cts.Token);
        await using var stream = tcp.GetStream();

        var bytes = Encoding.UTF8.GetBytes(command.EndsWith("\n", StringComparison.Ordinal) ? command : command + "\n");
        await stream.WriteAsync(bytes, cts.Token);
        await stream.FlushAsync(cts.Token);

        var buffer = new byte[8192];
        var read = await stream.ReadAsync(buffer, cts.Token);
        return Encoding.UTF8.GetString(buffer, 0, read);
    }

    public Task<string> SendNetworkSetupAsync(SmibDevice device, NetworkSetup setup, TimeSpan timeout, CancellationToken cancellationToken)
    {
        var command = new
        {
            cmd = "setup",
            cid0 = device.Cid0,
            cid1 = device.Cid1,
            cid2 = device.Cid2,
            name = setup.NodeName,
            asset = setup.AssetNumber,
            flags = device.Flags,
            mac = setup.Mac,
            net_ip = setup.Ip,
            net_mask = setup.Mask,
            net_gw = setup.Gateway,
            udp_port = setup.UdpPort,
            tcp_port = setup.TcpPort,
            server_ip = setup.RemoteIp,
            server_port = setup.RemotePort,
            sas_address = setup.SasAddress.ToString()
        };

        return SendUdpCommandAsync(device, command, timeout, cancellationToken);
    }

    public Task<string> SendDeviceCommandAsync(SmibDevice device, string command, TimeSpan timeout, CancellationToken cancellationToken)
    {
        var payload = new
        {
            cmd = command,
            cid0 = device.Cid0,
            cid1 = device.Cid1,
            cid2 = device.Cid2
        };

        return SendUdpCommandAsync(device, payload, timeout, cancellationToken);
    }

    private async Task<string> SendUdpCommandAsync(SmibDevice device, object payload, TimeSpan timeout, CancellationToken cancellationToken)
    {
        using var udp = new UdpClient(AddressFamily.InterNetwork);
        using var cts = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
        cts.CancelAfter(timeout);

        var targetIp = string.IsNullOrWhiteSpace(device.TransportIp) ? device.Ip : device.TransportIp;
        var targetPort = device.UdpPort > 0 ? device.UdpPort : UdpPort;
        var json = JsonSerializer.Serialize(payload) + "\n\n";
        var bytes = Encoding.UTF8.GetBytes(json);
        await udp.SendAsync(bytes, bytes.Length, new IPEndPoint(IPAddress.Parse(targetIp), targetPort));

        try
        {
            var result = await udp.ReceiveAsync(cts.Token);
            return Encoding.UTF8.GetString(result.Buffer);
        }
        catch (OperationCanceledException)
        {
            return "No UDP response";
        }
    }

    private static SmibDevice? TryParseDevice(string text, string fallbackIp)
    {
        try
        {
            using var doc = JsonDocument.Parse(text);
            var root = doc.RootElement;
            var isSimulatorDiscovery = TryGetString(root, "type", out var type) && type == "smib.discovery";
            var isRealBrowse = TryGetString(root, "cmd", out var command) && command == "browse";

            if (!isSimulatorDiscovery && !isRealBrowse)
            {
                return null;
            }

            if (isRealBrowse)
            {
                var cid0 = GetInt(root, "cid0");
                var cid1 = GetInt(root, "cid1");
                var cid2 = GetInt(root, "cid2");
                var verMajor = GetString(root, "ver_major");
                var verMinor = GetString(root, "ver_minor");
                return new SmibDevice
                {
                    SmibId = $"{cid0}:{cid1}:{cid2}",
                    Mac = GetString(root, "mac"),
                    Ip = GetString(root, "net_ip", fallbackIp),
                    Mask = GetString(root, "net_mask"),
                    Gateway = GetString(root, "net_gw"),
                    AppId = GetString(root, "app_id"),
                    Version = string.IsNullOrWhiteSpace(verMajor) ? GetString(root, "version") : $"{verMajor}.{verMinor}",
                    AssetNo = GetString(root, "asset"),
                    Name = GetString(root, "name"),
                    Card = GetString(root, "card", "no reader"),
                    TransportIp = fallbackIp,
                    Cid0 = cid0,
                    Cid1 = cid1,
                    Cid2 = cid2,
                    UdpPort = GetInt(root, "udp_port", 30624),
                    TcpPort = GetInt(root, "tcp_port", 30625),
                    Flags = GetInt(root, "flags", 1),
                    Info = "udp browse"
                };
            }

            return new SmibDevice
            {
                SmibId = GetString(root, "smib_id"),
                Mac = GetString(root, "mac"),
                Ip = GetString(root, "ip", fallbackIp),
                Mask = GetString(root, "mask"),
                Gateway = GetString(root, "gateway"),
                AppId = GetString(root, "app_id"),
                Version = GetString(root, "version"),
                AssetNo = GetString(root, "asset"),
                Name = GetString(root, "name"),
                Card = GetString(root, "card"),
                TransportIp = fallbackIp,
                UdpPort = GetInt(root, "udp_port", 30624),
                TcpPort = GetInt(root, "tcp_port", 30625),
                Info = "udp discovery"
            };
        }
        catch (JsonException)
        {
            return null;
        }
    }

    private static string GetString(JsonElement root, string name, string defaultValue = "")
    {
        return TryGetString(root, name, out var value) ? value : defaultValue;
    }

    private static int GetInt(JsonElement root, string name, int defaultValue = 0)
    {
        if (!root.TryGetProperty(name, out var property))
        {
            return defaultValue;
        }

        if (property.ValueKind == JsonValueKind.Number && property.TryGetInt32(out var number))
        {
            return number;
        }

        return int.TryParse(property.ToString(), out var parsed) ? parsed : defaultValue;
    }

    private static bool TryGetString(JsonElement root, string name, out string value)
    {
        if (root.TryGetProperty(name, out var property))
        {
            value = property.ValueKind == JsonValueKind.String ? property.GetString() ?? "" : property.ToString();
            return true;
        }

        value = "";
        return false;
    }
}

