namespace SqlSchemaCompareTool;

public partial class Form1 : Form
{
    private readonly SqlSchemaReader schemaReader = new();
    private readonly SchemaComparer schemaComparer = new();
    private readonly DataGridView differencesGrid = new();
    private readonly RichTextBox sourceSqlBox = new();
    private readonly RichTextBox targetSqlBox = new();
    private readonly RichTextBox updateSqlBox = new();
    private readonly Label statusLabel = new();

    private readonly TextBox sourceServerBox = new() { Text = "192.168.10.3" };
    private readonly TextBox sourceDatabaseBox = new() { Text = "SmonlineTest" };
    private readonly TextBox sourceUserBox = new() { Text = "sa" };
    private readonly TextBox sourcePasswordBox = new() { UseSystemPasswordChar = true };
    private readonly CheckBox sourceSqlAuthBox = new() { Text = "SQL Auth", Checked = true, AutoSize = true };

    private readonly TextBox targetServerBox = new() { Text = "192.168.10.3" };
    private readonly TextBox targetDatabaseBox = new() { Text = "SMOnlineConcerdlast" };
    private readonly TextBox targetUserBox = new() { Text = "sa" };
    private readonly TextBox targetPasswordBox = new() { UseSystemPasswordChar = true };
    private readonly CheckBox targetSqlAuthBox = new() { Text = "SQL Auth", Checked = true, AutoSize = true };

    private List<SchemaDifference> differences = [];

    public Form1()
    {
        InitializeComponent();
        BuildLayout();
    }

    private void BuildLayout()
    {
        Text = "SQL Server Schema Compare";
        Width = 1280;
        Height = 820;
        MinimumSize = new Size(1050, 650);
        StartPosition = FormStartPosition.CenterScreen;

        var main = new TableLayoutPanel
        {
            Dock = DockStyle.Fill,
            ColumnCount = 1,
            RowCount = 4,
            Padding = new Padding(10)
        };
        main.RowStyles.Add(new RowStyle(SizeType.Absolute, 145));
        main.RowStyles.Add(new RowStyle(SizeType.Absolute, 45));
        main.RowStyles.Add(new RowStyle(SizeType.Percent, 55));
        main.RowStyles.Add(new RowStyle(SizeType.Percent, 45));

        main.Controls.Add(BuildConnectionPanel(), 0, 0);
        main.Controls.Add(BuildToolbar(), 0, 1);
        main.Controls.Add(BuildDifferencesGrid(), 0, 2);
        main.Controls.Add(BuildSqlPreview(), 0, 3);

        statusLabel.Dock = DockStyle.Bottom;
        statusLabel.Height = 24;
        statusLabel.Text = "Ready";
        statusLabel.BorderStyle = BorderStyle.Fixed3D;

        Controls.Add(main);
        Controls.Add(statusLabel);
    }

    private Control BuildConnectionPanel()
    {
        var panel = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 2 };
        panel.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50));
        panel.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50));
        panel.Controls.Add(BuildConnectionGroup("Source Database", sourceServerBox, sourceDatabaseBox, sourceUserBox, sourcePasswordBox, sourceSqlAuthBox), 0, 0);
        panel.Controls.Add(BuildConnectionGroup("Target Database", targetServerBox, targetDatabaseBox, targetUserBox, targetPasswordBox, targetSqlAuthBox), 1, 0);
        return panel;
    }

    private static Control BuildConnectionGroup(string title, TextBox server, TextBox database, TextBox user, TextBox password, CheckBox sqlAuth)
    {
        var group = new GroupBox { Text = title, Dock = DockStyle.Fill, Padding = new Padding(10) };
        var grid = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 4, RowCount = 3 };
        grid.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 90));
        grid.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50));
        grid.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 90));
        grid.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50));

        AddLabeledControl(grid, "Server", server, 0, 0);
        AddLabeledControl(grid, "Database", database, 2, 0);
        AddLabeledControl(grid, "User", user, 0, 1);
        AddLabeledControl(grid, "Password", password, 2, 1);
        grid.Controls.Add(sqlAuth, 1, 2);

        group.Controls.Add(grid);
        return group;
    }

    private static void AddLabeledControl(TableLayoutPanel grid, string label, Control control, int column, int row)
    {
        grid.Controls.Add(new Label { Text = label, Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft }, column, row);
        control.Dock = DockStyle.Fill;
        grid.Controls.Add(control, column + 1, row);
    }

    private Control BuildToolbar()
    {
        var toolbar = new FlowLayoutPanel { Dock = DockStyle.Fill, FlowDirection = FlowDirection.LeftToRight, Padding = new Padding(0, 6, 0, 0) };
        toolbar.Controls.Add(MakeButton("Test Source", async (_, _) => await TestConnectionAsync(GetSourceSettings())));
        toolbar.Controls.Add(MakeButton("Test Target", async (_, _) => await TestConnectionAsync(GetTargetSettings())));
        toolbar.Controls.Add(MakeButton("Compare", async (_, _) => await CompareAsync()));
        toolbar.Controls.Add(MakeButton("Copy Script", (_, _) => Clipboard.SetText(BuildSelectedScript())));
        toolbar.Controls.Add(MakeButton("Apply To Target", async (_, _) => await ApplySelectedAsync()));
        return toolbar;
    }

    private static Button MakeButton(string text, EventHandler onClick)
    {
        var button = new Button { Text = text, Width = 125, Height = 30, Margin = new Padding(0, 0, 8, 0) };
        button.Click += onClick;
        return button;
    }

    private Control BuildDifferencesGrid()
    {
        differencesGrid.Dock = DockStyle.Fill;
        differencesGrid.AllowUserToAddRows = false;
        differencesGrid.AllowUserToDeleteRows = false;
        differencesGrid.AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode.Fill;
        differencesGrid.SelectionMode = DataGridViewSelectionMode.FullRowSelect;
        differencesGrid.MultiSelect = false;
        differencesGrid.RowHeadersVisible = false;
        differencesGrid.Columns.Add(new DataGridViewCheckBoxColumn { HeaderText = "Include", FillWeight = 12 });
        differencesGrid.Columns.Add(new DataGridViewTextBoxColumn { HeaderText = "Action", ReadOnly = true, FillWeight = 18 });
        differencesGrid.Columns.Add(new DataGridViewTextBoxColumn { HeaderText = "Type", ReadOnly = true, FillWeight = 18 });
        differencesGrid.Columns.Add(new DataGridViewTextBoxColumn { HeaderText = "Object", ReadOnly = true, FillWeight = 52 });
        differencesGrid.CurrentCellDirtyStateChanged += (_, _) =>
        {
            if (differencesGrid.IsCurrentCellDirty)
            {
                differencesGrid.CommitEdit(DataGridViewDataErrorContexts.Commit);
            }
        };
        differencesGrid.CellValueChanged += (_, args) =>
        {
            if (args.RowIndex >= 0 && args.ColumnIndex == 0)
            {
                differences[args.RowIndex].Include = Convert.ToBoolean(differencesGrid.Rows[args.RowIndex].Cells[0].Value);
                RefreshPreview();
            }
        };
        differencesGrid.SelectionChanged += (_, _) => RefreshPreview();
        return differencesGrid;
    }

    private Control BuildSqlPreview()
    {
        var tabs = new TabControl { Dock = DockStyle.Fill };
        tabs.TabPages.Add(BuildSqlTab("Source Definition", sourceSqlBox));
        tabs.TabPages.Add(BuildSqlTab("Target Definition", targetSqlBox));
        tabs.TabPages.Add(BuildSqlTab("Update Script", updateSqlBox));
        return tabs;
    }

    private static TabPage BuildSqlTab(string title, RichTextBox box)
    {
        box.Dock = DockStyle.Fill;
        box.Font = new Font("Consolas", 10);
        box.WordWrap = false;
        return new TabPage(title) { Controls = { box } };
    }

    private DatabaseConnectionSettings GetSourceSettings() => new()
    {
        Server = sourceServerBox.Text,
        Database = sourceDatabaseBox.Text,
        UseSqlAuthentication = sourceSqlAuthBox.Checked,
        UserName = sourceUserBox.Text,
        Password = sourcePasswordBox.Text
    };

    private DatabaseConnectionSettings GetTargetSettings() => new()
    {
        Server = targetServerBox.Text,
        Database = targetDatabaseBox.Text,
        UseSqlAuthentication = targetSqlAuthBox.Checked,
        UserName = targetUserBox.Text,
        Password = targetPasswordBox.Text
    };

    private async Task TestConnectionAsync(DatabaseConnectionSettings settings)
    {
        try
        {
            statusLabel.Text = $"Testing {settings.DisplayName}...";
            using var cts = new CancellationTokenSource(TimeSpan.FromSeconds(20));
            await schemaReader.ReadSchemaAsync(settings.BuildConnectionString(), cts.Token);
            statusLabel.Text = $"Connection OK: {settings.DisplayName}";
        }
        catch (Exception ex)
        {
            statusLabel.Text = "Connection failed";
            MessageBox.Show(ex.Message, "Connection failed", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private async Task CompareAsync()
    {
        try
        {
            Enabled = false;
            statusLabel.Text = "Reading source schema...";
            using var cts = new CancellationTokenSource(TimeSpan.FromMinutes(3));
            var source = await schemaReader.ReadSchemaAsync(GetSourceSettings().BuildConnectionString(), cts.Token);

            statusLabel.Text = "Reading target schema...";
            var target = await schemaReader.ReadSchemaAsync(GetTargetSettings().BuildConnectionString(), cts.Token);

            differences = schemaComparer.Compare(source, target);
            PopulateGrid();
            statusLabel.Text = differences.Count == 0
                ? "Comparison complete. No differences found."
                : $"Comparison complete. {differences.Count} differences detected.";
        }
        catch (Exception ex)
        {
            statusLabel.Text = "Comparison failed";
            MessageBox.Show(ex.Message, "Compare failed", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
        finally
        {
            Enabled = true;
        }
    }

    private void PopulateGrid()
    {
        differencesGrid.Rows.Clear();
        foreach (var difference in differences)
        {
            differencesGrid.Rows.Add(difference.Include, difference.DifferenceKind, difference.Key.Kind, difference.Key.DisplayName);
        }

        RefreshPreview();
    }

    private void RefreshPreview()
    {
        if (differencesGrid.CurrentRow is null || differencesGrid.CurrentRow.Index < 0 || differencesGrid.CurrentRow.Index >= differences.Count)
        {
            sourceSqlBox.Text = "";
            targetSqlBox.Text = "";
            updateSqlBox.Text = BuildSelectedScript();
            return;
        }

        var difference = differences[differencesGrid.CurrentRow.Index];
        sourceSqlBox.Text = difference.Source?.DefinitionSql ?? "";
        targetSqlBox.Text = difference.Target?.DefinitionSql ?? "";
        updateSqlBox.Text = difference.UpdateSql;
    }

    private string BuildSelectedScript()
    {
        var selected = differences.Where(difference => difference.Include).ToList();
        var upserts = selected
            .Where(difference => difference.DifferenceKind != SchemaDifferenceKind.Delete)
            .OrderBy(difference => difference.Key.Kind)
            .ThenBy(difference => difference.Key.Schema)
            .ThenBy(difference => difference.Key.Name);

        var deletes = selected
            .Where(difference => difference.DifferenceKind == SchemaDifferenceKind.Delete)
            .OrderByDescending(difference => difference.Key.Kind)
            .ThenBy(difference => difference.Key.Schema)
            .ThenBy(difference => difference.Key.Name);

        return SqlBatchRunner.JoinBatches(upserts.Concat(deletes).Select(difference => difference.UpdateSql));
    }

    private async Task ApplySelectedAsync()
    {
        var script = BuildSelectedScript();
        if (string.IsNullOrWhiteSpace(script))
        {
            MessageBox.Show("No selected changes to apply.", "Apply", MessageBoxButtons.OK, MessageBoxIcon.Information);
            return;
        }

        var confirm = MessageBox.Show(
            "This will execute the selected update script on the TARGET database only. Continue?",
            "Apply to target",
            MessageBoxButtons.YesNo,
            MessageBoxIcon.Warning);

        if (confirm != DialogResult.Yes)
        {
            return;
        }

        try
        {
            Enabled = false;
            statusLabel.Text = "Applying selected changes to target...";
            using var cts = new CancellationTokenSource(TimeSpan.FromMinutes(5));
            await SqlBatchRunner.ExecuteScriptAsync(GetTargetSettings().BuildConnectionString(), script, cts.Token);
            statusLabel.Text = "Apply complete. Running comparison again...";
            await CompareAsync();
        }
        catch (Exception ex)
        {
            statusLabel.Text = "Apply failed";
            MessageBox.Show(ex.Message, "Apply failed", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
        finally
        {
            Enabled = true;
        }
    }

    private void InitializeComponent()
    {
        SuspendLayout();
        AutoScaleMode = AutoScaleMode.Font;
        ClientSize = new Size(800, 450);
        ResumeLayout(false);
    }
}
