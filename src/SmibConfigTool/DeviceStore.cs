using System.Text.Json;
using SmibConfigTool.Models;

namespace SmibConfigTool;

public sealed class DeviceStore
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        WriteIndented = true
    };

    public string StorePath { get; }

    public DeviceStore()
    {
        var appData = Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData);
        var directory = Path.Combine(appData, "SmibConfigTool");
        Directory.CreateDirectory(directory);
        StorePath = Path.Combine(directory, "devices.json");
    }

    public IReadOnlyList<SmibDevice> Load()
    {
        if (!File.Exists(StorePath))
        {
            return Array.Empty<SmibDevice>();
        }

        try
        {
            var json = File.ReadAllText(StorePath);
            return JsonSerializer.Deserialize<List<SmibDevice>>(json, JsonOptions) ?? new List<SmibDevice>();
        }
        catch
        {
            return Array.Empty<SmibDevice>();
        }
    }

    public void Save(IEnumerable<SmibDevice> devices)
    {
        var json = JsonSerializer.Serialize(devices.ToList(), JsonOptions);
        File.WriteAllText(StorePath, json);
    }
}

