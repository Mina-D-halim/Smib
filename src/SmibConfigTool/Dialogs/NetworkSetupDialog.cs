using SmibConfigTool.Models;

namespace SmibConfigTool.Dialogs;

public sealed class NetworkSetupDialog : Form
{
    private readonly TextBox macBox = new();
    private readonly TextBox ipBox = new();
    private readonly TextBox maskBox = new();
    private readonly TextBox gatewayBox = new();
    private readonly TextBox dnsBox = new();
    private readonly TextBox nodeNameBox = new();
    private readonly TextBox assetBox = new();
    private readonly NumericUpDown sasAddressBox = new() { Minimum = 1, Maximum = 255 };
    private readonly CheckBox aftBox = new() { Text = "Enable AFT use", AutoSize = true };
    private readonly CheckBox eftBox = new() { Text = "Enable EFT use", AutoSize = true };
    private readonly NumericUpDown udpPortBox = new() { Minimum = 1, Maximum = 65535 };
    private readonly NumericUpDown tcpPortBox = new() { Minimum = 1, Maximum = 65535 };
    private readonly TextBox remoteIpBox = new();
    private readonly TextBox remoteNameBox = new();
    private readonly NumericUpDown remotePortBox = new() { Minimum = 1, Maximum = 65535 };
    private readonly TextBox remotePathBox = new();
    private readonly ComboBox modeBox = new() { DropDownStyle = ComboBoxStyle.DropDownList };
    private readonly ComboBox protocolBox = new() { DropDownStyle = ComboBoxStyle.DropDownList };

    public NetworkSetup Value { get; private set; }

    public NetworkSetupDialog(NetworkSetup value)
    {
        Value = value;
        Text = "Network setup";
        Width = 660;
        Height = 520;
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        MinimizeBox = false;
        StartPosition = FormStartPosition.CenterParent;

        modeBox.Items.AddRange(new object[] { "Client", "Server" });
        protocolBox.Items.AddRange(new object[] { "TCP", "UDP" });

        BuildLayout();
        LoadValue(value);
    }

    private void BuildLayout()
    {
        var root = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 2, RowCount = 2, Padding = new Padding(12) };
        root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50));
        root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50));
        root.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        root.RowStyles.Add(new RowStyle(SizeType.Absolute, 48));
        Controls.Add(root);

        var left = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 3 };
        left.RowStyles.Add(new RowStyle(SizeType.Percent, 48));
        left.RowStyles.Add(new RowStyle(SizeType.Percent, 26));
        left.RowStyles.Add(new RowStyle(SizeType.Percent, 26));
        root.Controls.Add(left, 0, 0);

        var right = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 3 };
        right.RowStyles.Add(new RowStyle(SizeType.Percent, 28));
        right.RowStyles.Add(new RowStyle(SizeType.Percent, 26));
        right.RowStyles.Add(new RowStyle(SizeType.Percent, 46));
        root.Controls.Add(right, 1, 0);

        left.Controls.Add(Group("Network settings", new (string, Control)[]
        {
            ("MAC address", macBox),
            ("IP address", ipBox),
            ("Netmask", maskBox),
            ("Gateway", gatewayBox),
            ("DNS server", dnsBox)
        }), 0, 0);

        left.Controls.Add(Group("Identification", new (string, Control)[]
        {
            ("Node name", nodeNameBox),
            ("Asset number", assetBox)
        }), 0, 1);

        right.Controls.Add(Group("SAS settings", new (string, Control)[]
        {
            ("Preset SAS address", sasAddressBox),
            ("", aftBox),
            ("", eftBox)
        }), 0, 0);

        right.Controls.Add(Group("Local services", new (string, Control)[]
        {
            ("UDP port", udpPortBox),
            ("TCP port", tcpPortBox)
        }), 0, 1);

        right.Controls.Add(Group("Remote server", new (string, Control)[]
        {
            ("IP address", remoteIpBox),
            ("Name", remoteNameBox),
            ("Port", remotePortBox),
            ("Path", remotePathBox),
            ("Mode", modeBox),
            ("Protocol", protocolBox)
        }), 0, 2);

        var buttons = new FlowLayoutPanel { Dock = DockStyle.Fill, FlowDirection = FlowDirection.RightToLeft };
        var ok = new Button { Text = "OK", DialogResult = DialogResult.OK, Width = 92 };
        var cancel = new Button { Text = "Cancel", DialogResult = DialogResult.Cancel, Width = 92 };
        ok.Click += (_, _) => SaveValue();
        buttons.Controls.Add(cancel);
        buttons.Controls.Add(ok);
        root.SetColumnSpan(buttons, 2);
        root.Controls.Add(buttons, 0, 1);
        AcceptButton = ok;
        CancelButton = cancel;
    }

    private static GroupBox Group(string title, IEnumerable<(string Label, Control Control)> rows)
    {
        var group = new GroupBox { Text = title, Dock = DockStyle.Fill, Padding = new Padding(10) };
        var table = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 2, AutoScroll = true };
        table.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 130));
        table.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        group.Controls.Add(table);

        var row = 0;
        foreach (var item in rows)
        {
            table.RowStyles.Add(new RowStyle(SizeType.Absolute, 30));
            table.Controls.Add(new Label { Text = item.Label, Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft }, 0, row);
            item.Control.Dock = DockStyle.Fill;
            table.Controls.Add(item.Control, 1, row);
            row++;
        }

        return group;
    }

    private void LoadValue(NetworkSetup value)
    {
        macBox.Text = value.Mac;
        ipBox.Text = value.Ip;
        maskBox.Text = value.Mask;
        gatewayBox.Text = value.Gateway;
        dnsBox.Text = value.Dns;
        nodeNameBox.Text = value.NodeName;
        assetBox.Text = value.AssetNumber;
        sasAddressBox.Value = value.SasAddress;
        aftBox.Checked = value.AftEnabled;
        eftBox.Checked = value.EftEnabled;
        udpPortBox.Value = value.UdpPort;
        tcpPortBox.Value = value.TcpPort;
        remoteIpBox.Text = value.RemoteIp;
        remoteNameBox.Text = value.RemoteName;
        remotePortBox.Value = value.RemotePort;
        remotePathBox.Text = value.RemotePath;
        modeBox.SelectedItem = value.RemoteMode;
        protocolBox.SelectedItem = value.RemoteProtocol;
    }

    private void SaveValue()
    {
        Value = new NetworkSetup
        {
            Mac = macBox.Text.Trim(),
            Ip = ipBox.Text.Trim(),
            Mask = maskBox.Text.Trim(),
            Gateway = gatewayBox.Text.Trim(),
            Dns = dnsBox.Text.Trim(),
            NodeName = nodeNameBox.Text.Trim(),
            AssetNumber = assetBox.Text.Trim(),
            SasAddress = (int)sasAddressBox.Value,
            AftEnabled = aftBox.Checked,
            EftEnabled = eftBox.Checked,
            UdpPort = (int)udpPortBox.Value,
            TcpPort = (int)tcpPortBox.Value,
            RemoteIp = remoteIpBox.Text.Trim(),
            RemoteName = remoteNameBox.Text.Trim(),
            RemotePort = (int)remotePortBox.Value,
            RemotePath = remotePathBox.Text.Trim(),
            RemoteMode = modeBox.SelectedItem?.ToString() ?? "Client",
            RemoteProtocol = protocolBox.SelectedItem?.ToString() ?? "TCP"
        };
    }
}
