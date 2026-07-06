namespace LawSystem.Desktop.Forms;

public sealed class CasesForm : FormTemplateBase
{
    public CasesForm() : base("Cases") { }

    protected override Control BuildEditorPanel()
    {
        var tabs = new TabControl { Dock = DockStyle.Fill };

        var info = new TabPage("Case Info");
        var t = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 4, Padding = new Padding(10) };
        for (int i = 0; i < 4; i++) t.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, i % 2 == 0 ? 15 : 35));
        t.Controls.Add(new Label { Text = "Customer" }, 0, 0); t.Controls.Add(new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList }, 1, 0);
        t.Controls.Add(new Label { Text = "Case Type" }, 2, 0); t.Controls.Add(new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList }, 3, 0);
        t.Controls.Add(new Label { Text = "Court" }, 0, 1); t.Controls.Add(new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList }, 1, 1);
        t.Controls.Add(new Label { Text = "Case Number" }, 2, 1); t.Controls.Add(new TextBox(), 3, 1);
        t.Controls.Add(new Label { Text = "Open Date" }, 0, 2); t.Controls.Add(new DateTimePicker(), 1, 2);
        t.Controls.Add(new Label { Text = "Status" }, 2, 2); t.Controls.Add(new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Items = { "Open", "In Progress", "Closed" } }, 3, 2);
        t.Controls.Add(new Label { Text = "Title" }, 0, 3); var title = new TextBox(); t.Controls.Add(title, 1, 3); t.SetColumnSpan(title, 3);
        t.Controls.Add(new Label { Text = "Notes" }, 0, 4); var notes = new TextBox { Multiline = true, Dock = DockStyle.Fill }; t.Controls.Add(notes, 1, 4); t.SetColumnSpan(notes, 3);
        info.Controls.Add(t);

        var docs = new TabPage("Documents/Scans");
        var docsPanel = new Panel { Dock = DockStyle.Fill, Padding = new Padding(8) };
        var uploadBar = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 40 };
        uploadBar.Controls.Add(new Button { Text = "Attach File" });
        uploadBar.Controls.Add(new Button { Text = "Scan" });
        uploadBar.Controls.Add(new Button { Text = "Delete Attachment" });
        var docsGrid = new DataGridView { Dock = DockStyle.Fill, AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode.Fill };
        docsGrid.Columns.Add("fileName", "File Name"); docsGrid.Columns.Add("uploadedAt", "Uploaded At"); docsGrid.Columns.Add("note", "Note");
        docsPanel.Controls.Add(docsGrid); docsPanel.Controls.Add(uploadBar);
        docs.Controls.Add(docsPanel);

        tabs.TabPages.Add(info);
        tabs.TabPages.Add(docs);
        return tabs;
    }
}
