using SmibConfigTool.Dialogs;
using SmibConfigTool.Models;
using SmibConfigTool.Networking;
using System.ComponentModel;
using System.Net;

namespace SmibConfigTool;

public sealed class MainForm : Form
{
    private readonly BindingList<SmibDevice> devices = new();
    private readonly DeviceStore store = new();
    private readonly SmibNetworkClient client = new();
    private readonly DataGridView grid = new();
    private readonly TextBox broadcastBox = new() { Text = "255.255.255.255" };
    private readonly NumericUpDown udpPortBox = new() { Minimum = 1, Maximum = 65535, Value = 30624 };
    private readonly NumericUpDown tcpPortBox = new() { Minimum = 1, Maximum = 65535, Value = 30625 };
    private readonly CheckBox sampleCheck = new() { Text = "Add test sample when no UDP response", Checked = false, AutoSize = true };
    private readonly TextBox logBox = new() { Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical };
    private readonly ToolStripStatusLabel statusLabel = new() { Text = "Ready", Spring = true, TextAlign = ContentAlignment.MiddleLeft };

    public MainForm()
    {
        Text = "SMIB Network Configuration Tool";
        Width = 1280;
        Height = 760;
        MinimumSize = new Size(980, 620);
        StartPosition = FormStartPosition.CenterScreen;

        BuildLayout();
        BuildGrid();
        BuildContextMenu();
        AppendLog("Ready. Press Search to discover live SMIB boards.");
    }

    private void BuildLayout()
    {
        var root = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            RowCount = 4,
            ColumnCount = 1,
            Padding = new Padding(8)
        };
        root.RowStyles.Add(new RowStyle(SizeType.Absolute, 44));
        root.RowStyles.Add(new RowStyle(SizeType.Percent, 62));
        root.RowStyles.Add(new RowStyle(SizeType.Absolute, 28));
        root.RowStyles.Add(new RowStyle(SizeType.Percent, 38));
        Controls.Add(root);

        var top = new FlowLayoutPanel { Dock = DockStyle.Fill, WrapContents = false, AutoScroll = true };
        var searchButton = new Button { Text = "Search", Width = 96, Height = 30 };
        searchButton.Click += async (_, _) => await SearchAsync();
        var addSampleButton = new Button { Text = "Add Test Board", Width = 120, Height = 30 };
        addSampleButton.Click += (_, _) =>
        {
            var sample = SmibDevice.BootloaderSample();
            if (!devices.Any(x => SameDevice(x, sample)))
            {
                AddOrUpdateDevice(sample);
                SaveDevices();
            }
        };

        top.Controls.Add(searchButton);
        top.Controls.Add(new Label { Text = "Broadcast IP", AutoSize = true, Padding = new Padding(12, 7, 0, 0) });
        top.Controls.Add(broadcastBox);
        top.Controls.Add(new Label { Text = "UDP", AutoSize = true, Padding = new Padding(12, 7, 0, 0) });
        top.Controls.Add(udpPortBox);
        top.Controls.Add(new Label { Text = "TCP", AutoSize = true, Padding = new Padding(12, 7, 0, 0) });
        top.Controls.Add(tcpPortBox);
        top.Controls.Add(addSampleButton);
        top.Controls.Add(sampleCheck);
        root.Controls.Add(top, 0, 0);

        grid.Dock = DockStyle.Fill;
        root.Controls.Add(grid, 0, 1);

        var logHeader = new Panel { Dock = DockStyle.Fill, BackColor = Color.FromArgb(0, 206, 206) };
        logHeader.Controls.Add(new Label { Text = "Log", Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleCenter, Font = new Font(Font, FontStyle.Bold) });
        root.Controls.Add(logHeader, 0, 2);

        logBox.Dock = DockStyle.Fill;
        root.Controls.Add(logBox, 0, 3);

        var strip = new StatusStrip();
        strip.Items.Add(statusLabel);
        Controls.Add(strip);
    }

    private void BuildGrid()
    {
        grid.AutoGenerateColumns = false;
        grid.AllowUserToAddRows = false;
        grid.AllowUserToDeleteRows = false;
        grid.ReadOnly = true;
        grid.SelectionMode = DataGridViewSelectionMode.FullRowSelect;
        grid.MultiSelect = false;
        grid.RowHeadersWidth = 42;
        grid.DataSource = devices;

        AddColumn("SmibId", "SMIB ID", 220);
        AddColumn("Mac", "MAC", 120);
        AddColumn("Ip", "IP", 120);
        AddColumn("Mask", "Mask", 120);
        AddColumn("Gateway", "Gateway", 120);
        AddColumn("AppId", "App.ID", 130);
        AddColumn("Version", "Version", 80);
        AddColumn("AssetNo", "Asset No", 90);
        AddColumn("Name", "Name", 140);
        AddColumn("Card", "Card", 110);
        AddColumn("Info", "Info", 220);
    }

    private void AddColumn(string property, string title, int width)
    {
        grid.Columns.Add(new DataGridViewTextBoxColumn
        {
            DataPropertyName = property,
            HeaderText = title,
            Width = width,
            SortMode = DataGridViewColumnSortMode.Automatic
        });
    }

    private void BuildContextMenu()
    {
        var menu = new ContextMenuStrip();
        menu.Items.Add("Network setup...", null, async (_, _) => await ShowNetworkSetupAsync());
        menu.Items.Add("Application setup...", null, (_, _) => ApplicationSetup());
        menu.Items.Add("Application test...", null, async (_, _) => await SendCommandAsync("appsetup"));
        menu.Items.Add(new ToolStripSeparator());
        menu.Items.Add("Identify blink", null, async (_, _) => await SendCommandAsync("identify"));
        menu.Items.Add("Ping", null, async (_, _) => await SendCommandAsync("ping"));
        menu.Items.Add("Firmware update...", null, (_, _) => FirmwareUpdate());
        menu.Items.Add("FW update with last", null, async (_, _) => await SendCommandAsync("fwupdate last"));
        menu.Items.Add("Copy SMIB ID", null, (_, _) => CopySmibId());
        menu.Items.Add("Reboot", null, async (_, _) => await SendCommandAsync("reboot"));
        menu.Items.Add("Bootloader", null, async (_, _) => await EnterBootloaderAsync());
        menu.Items.Add(new ToolStripSeparator());
        menu.Items.Add("Special", null, async (_, _) => await SendCommandAsync("special"));
        menu.Items.Add("SAS", null, async (_, _) => await SendCommandAsync("sas"));
        menu.Items.Add("Transfer...", null, async (_, _) => await SendCommandAsync("transfer"));
        menu.Items.Add("Cashout...", null, async (_, _) => await SendCommandAsync("cashout"));
        menu.Items.Add("Export...", null, (_, _) => ExportSelected());
        grid.ContextMenuStrip = menu;

        grid.MouseDown += (_, e) =>
        {
            if (e.Button != MouseButtons.Right) return;
            var hit = grid.HitTest(e.X, e.Y);
            if (hit.RowIndex >= 0)
            {
                grid.ClearSelection();
                grid.Rows[hit.RowIndex].Selected = true;
                grid.CurrentCell = grid.Rows[hit.RowIndex].Cells[0];
            }
        };
    }

    private async Task SearchAsync()
    {
        if (!IPAddress.TryParse(broadcastBox.Text.Trim(), out var broadcast))
        {
            MessageBox.Show(this, "Broadcast IP is not valid.", Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return;
        }

        client.UdpPort = (int)udpPortBox.Value;
        client.TcpPort = (int)tcpPortBox.Value;
        devices.Clear();
        SetStatus("Searching...");
        AppendLog($"=> broadcast {broadcast}:{client.UdpPort} cmd: browse");

        try
        {
            var found = await client.BrowseAsync(broadcast, TimeSpan.FromMilliseconds(1500), CancellationToken.None);
            foreach (var device in found)
            {
                AddOrUpdateDevice(device);
                SaveDevices();
                AppendLog($"<= [{device.Ip}] browse result: 0");
            }

                        if (found.Count == 0 && sampleCheck.Checked)
            {
                var sample = SmibDevice.BootloaderSample();
                if (devices.Any(x => SameDevice(x, sample)))
                {
                    AppendLog("No UDP response. Existing simulator config kept.");
                }
                else
                {
                    AddOrUpdateDevice(sample);
                    SaveDevices();
                    AppendLog("No UDP response. Added simulator sample row.");
                }
            }

            if (devices.Count == 0)
            {
                AppendLog("No live SMIB board responded.");
            }

            SetStatus($"Live devices found: {devices.Count}");
        }
        catch (Exception ex)
        {
            AppendLog("ERR search: " + ex.Message);
            SetStatus("Search failed");
        }
    }

        private void LoadSavedDevices()
    {
        foreach (var device in store.Load())
        {
            devices.Add(device);
        }

        if (devices.Count > 0)
        {
            AppendLog($"Loaded saved board config from {store.StorePath}");
        }
    }

    private void SaveDevices()
    {
        store.Save(devices);
    }

    private void AddOrUpdateDevice(SmibDevice device)
    {
        var existing = devices.FirstOrDefault(x => SameDevice(x, device));
        if (existing is null)
        {
            devices.Add(device);
            return;
        }

        var index = devices.IndexOf(existing);
        devices[index] = device;
    }

        private static bool SameDevice(SmibDevice left, SmibDevice right)
    {
        if (!string.IsNullOrWhiteSpace(left.SmibId) && !string.IsNullOrWhiteSpace(right.SmibId))
        {
            return string.Equals(left.SmibId, right.SmibId, StringComparison.OrdinalIgnoreCase);
        }

        return string.Equals(left.Mac, right.Mac, StringComparison.OrdinalIgnoreCase);
    }

    private SmibDevice? SelectedDevice()
    {
        return grid.CurrentRow?.DataBoundItem as SmibDevice;
    }

    private async Task ShowNetworkSetupAsync()
    {
        var device = SelectedDevice();
        if (device is null) return;

        using var dialog = new NetworkSetupDialog(SmibConfigTool.Models.NetworkSetup.FromDevice(device));
        if (dialog.ShowDialog(this) != DialogResult.OK) return;

        AppendLog($"=> [{device.Ip}] cmd: setup");
        try
        {
            var response = await client.SendNetworkSetupAsync(device, dialog.Value, TimeSpan.FromMilliseconds(2500), CancellationToken.None);
            AppendLog($"<= [{device.Ip}] {response.Trim()}");
        }
        catch (Exception ex)
        {
            AppendLog($"ERR [{device.Ip}] network setup failed: {ex.Message}");
            MessageBox.Show(this, "Network setup was not saved to the board.\r\n\r\n" + ex.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return;
        }

        device.Mac = dialog.Value.Mac;
        device.Ip = dialog.Value.Ip;
        device.Mask = dialog.Value.Mask;
        device.Gateway = dialog.Value.Gateway;
        device.Name = dialog.Value.NodeName;
        device.AssetNo = dialog.Value.AssetNumber;
        grid.Refresh();
        SaveDevices();
        device.UdpPort = dialog.Value.UdpPort;
        device.TcpPort = dialog.Value.TcpPort;
        AppendLog($"=> [{device.Ip}] network setup saved");
    }

    private void ApplicationSetup()
    {
        using var dialog = new ApplicationSetupDialog(new SmibConfigTool.Models.ApplicationSetup());
        if (dialog.ShowDialog(this) == DialogResult.OK)
        {
            AppendLog("=> cmd: application setup saved locally");
        }
    }

    private async Task EnterBootloaderAsync()
    {
        var device = SelectedDevice();
        if (device is null) return;

        await SendCommandAsync("bootloader");
        device.AppId = "E2SUF4_BOOT";
        device.Version = "1.3";
        device.Info = "ready for firmware update";
        grid.Refresh();
        SaveDevices();
    }

    private void FirmwareUpdate()
    {
        var device = SelectedDevice();
        if (device is null) return;

        using var open = new OpenFileDialog
        {
            Title = "Open firmware update",
            Filter = "Firmware files (*.fwu)|*.fwu|Binary files (*.bin)|*.bin|All files (*.*)|*.*"
        };

        if (open.ShowDialog(this) == DialogResult.OK)
        {
            AppendLog($"=> [{device.Ip}] selected firmware: {open.FileName}");
            AppendLog("Firmware transfer is planned for the final phase after command details are captured.");
        }
    }

    private async Task SendCommandAsync(string command)
    {
        var device = SelectedDevice();
        if (device is null) return;

        AppendLog($"=> [{device.Ip}] cmd: {command}");
        if (device.IsSimulated)
        {
            AppendLog($"<= [{device.Ip}] simulated result: 0");
            return;
        }

        try
        {
            var response = await client.SendDeviceCommandAsync(device, command, TimeSpan.FromMilliseconds(2500), CancellationToken.None);
            AppendLog($"<= [{device.Ip}] {response.Trim()}");
        }
        catch (Exception ex)
        {
            AppendLog($"ERR [{device.Ip}] {ex.Message}");
        }
    }

    private void CopySmibId()
    {
        var device = SelectedDevice();
        if (device is null) return;
        Clipboard.SetText(device.SmibId);
        AppendLog($"Copied SMIB ID: {device.SmibId}");
    }

    private void ExportSelected()
    {
        var device = SelectedDevice();
        if (device is null) return;
        using var save = new SaveFileDialog { Filter = "Text files (*.txt)|*.txt|All files (*.*)|*.*", FileName = $"{device.AssetNo}-{device.Name}.txt" };
        if (save.ShowDialog(this) != DialogResult.OK) return;
        File.WriteAllText(save.FileName, $"SMIB ID: {device.SmibId}\r\nMAC: {device.Mac}\r\nIP: {device.Ip}\r\nApp.ID: {device.AppId}\r\nVersion: {device.Version}\r\nAsset: {device.AssetNo}\r\nName: {device.Name}\r\n");
        AppendLog($"Exported: {save.FileName}");
    }

    private void AppendLog(string message)
    {
        logBox.AppendText($"{DateTime.Now:HH:mm:ss.fff}  {message}{Environment.NewLine}");
    }

    private void SetStatus(string text)
    {
        statusLabel.Text = text;
    }
}




