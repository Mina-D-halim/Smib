using SmibConfigTool.Models;

namespace SmibConfigTool.Dialogs;

public sealed class ApplicationSetupDialog : Form
{
    private readonly ComboBox modeBox = new() { DropDownStyle = ComboBoxStyle.DropDownList };
    private readonly CheckBox coinInvertPulseBox = new() { Text = "Invert pulse", AutoSize = true };
    private readonly CheckBox coinInvertInhibitBox = new() { Text = "Invert inhibit", AutoSize = true };
    private readonly NumericUpDown coinPulseBox = NumberBox();
    private readonly NumericUpDown coinPauseBox = NumberBox();
    private readonly NumericUpDown coinCostBox = NumberBox();
    private readonly CheckBox hopperInvertPulseBox = new() { Text = "Invert pulse", AutoSize = true };
    private readonly CheckBox hopperInvertInhibitBox = new() { Text = "Invert inhibit", AutoSize = true };
    private readonly NumericUpDown hopperPulseBox = NumberBox();
    private readonly NumericUpDown hopperPauseBox = NumberBox();
    private readonly NumericUpDown hopperCostBox = NumberBox();

    public ApplicationSetup Value { get; private set; }

    public ApplicationSetupDialog(ApplicationSetup value)
    {
        Value = value;
        Text = "Application setup";
        Width = 560;
        Height = 380;
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        MinimizeBox = false;
        StartPosition = FormStartPosition.CenterParent;
        modeBox.Items.Add("SAS client");
        BuildLayout();
        LoadValue(value);
    }

    private static NumericUpDown NumberBox() => new() { Minimum = 0, Maximum = 60000, Increment = 100 };

    private void BuildLayout()
    {
        var root = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 3, ColumnCount = 2, Padding = new Padding(12) };
        root.RowStyles.Add(new RowStyle(SizeType.Absolute, 74));
        root.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        root.RowStyles.Add(new RowStyle(SizeType.Absolute, 48));
        root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50));
        root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50));
        Controls.Add(root);

        var general = Group("General", new (string, Control)[] { ("Mode", modeBox) });
        root.SetColumnSpan(general, 2);
        root.Controls.Add(general, 0, 0);

        root.Controls.Add(Group("Coin acceptor emulation", new (string, Control)[]
        {
            ("", coinInvertPulseBox),
            ("", coinInvertInhibitBox),
            ("Pulse time, ms", coinPulseBox),
            ("Pause time, ms", coinPauseBox),
            ("Pause cost", coinCostBox)
        }), 0, 1);

        root.Controls.Add(Group("Hopper emulation", new (string, Control)[]
        {
            ("", hopperInvertPulseBox),
            ("", hopperInvertInhibitBox),
            ("Pulse time, ms", hopperPulseBox),
            ("Pause time, ms", hopperPauseBox),
            ("Pause cost", hopperCostBox)
        }), 1, 1);

        var buttons = new FlowLayoutPanel { Dock = DockStyle.Fill, FlowDirection = FlowDirection.RightToLeft };
        var ok = new Button { Text = "OK", DialogResult = DialogResult.OK, Width = 92 };
        var cancel = new Button { Text = "Cancel", DialogResult = DialogResult.Cancel, Width = 92 };
        ok.Click += (_, _) => SaveValue();
        buttons.Controls.Add(cancel);
        buttons.Controls.Add(ok);
        root.SetColumnSpan(buttons, 2);
        root.Controls.Add(buttons, 0, 2);
        AcceptButton = ok;
        CancelButton = cancel;
    }

    private static GroupBox Group(string title, IEnumerable<(string Label, Control Control)> rows)
    {
        var group = new GroupBox { Text = title, Dock = DockStyle.Fill, Padding = new Padding(10) };
        var table = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 2 };
        table.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 120));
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

    private void LoadValue(ApplicationSetup value)
    {
        modeBox.SelectedItem = value.Mode;
        coinInvertPulseBox.Checked = value.CoinInvertPulse;
        coinInvertInhibitBox.Checked = value.CoinInvertInhibit;
        coinPulseBox.Value = value.CoinPulseTimeMs;
        coinPauseBox.Value = value.CoinPauseTimeMs;
        coinCostBox.Value = value.CoinPauseCost;
        hopperInvertPulseBox.Checked = value.HopperInvertPulse;
        hopperInvertInhibitBox.Checked = value.HopperInvertInhibit;
        hopperPulseBox.Value = value.HopperPulseTimeMs;
        hopperPauseBox.Value = value.HopperPauseTimeMs;
        hopperCostBox.Value = value.HopperPauseCost;
    }

    private void SaveValue()
    {
        Value = new ApplicationSetup
        {
            Mode = modeBox.SelectedItem?.ToString() ?? "SAS client",
            CoinInvertPulse = coinInvertPulseBox.Checked,
            CoinInvertInhibit = coinInvertInhibitBox.Checked,
            CoinPulseTimeMs = (int)coinPulseBox.Value,
            CoinPauseTimeMs = (int)coinPauseBox.Value,
            CoinPauseCost = (int)coinCostBox.Value,
            HopperInvertPulse = hopperInvertPulseBox.Checked,
            HopperInvertInhibit = hopperInvertInhibitBox.Checked,
            HopperPulseTimeMs = (int)hopperPulseBox.Value,
            HopperPauseTimeMs = (int)hopperPauseBox.Value,
            HopperPauseCost = (int)hopperCostBox.Value
        };
    }
}
