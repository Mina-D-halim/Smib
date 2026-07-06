namespace LawSystem.Desktop.Forms;

public sealed class CaseProceduresForm : FormTemplateBase
{
    public CaseProceduresForm() : base("Case Procedures") { }
    protected override Control BuildEditorPanel()
    {
        var t = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 4, Padding = new Padding(10) };
        for (int i = 0; i < 4; i++) t.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, i % 2 == 0 ? 15 : 35));
        t.Controls.Add(new Label { Text = "Case" }, 0, 0); t.Controls.Add(new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList }, 1, 0);
        t.Controls.Add(new Label { Text = "Procedure Date" }, 2, 0); t.Controls.Add(new DateTimePicker(), 3, 0);
        t.Controls.Add(new Label { Text = "Procedure Type" }, 0, 1); t.Controls.Add(new TextBox(), 1, 1);
        t.Controls.Add(new Label { Text = "Next Action" }, 2, 1); t.Controls.Add(new DateTimePicker(), 3, 1);
        t.Controls.Add(new Label { Text = "Description" }, 0, 2); var d = new TextBox { Multiline = true, Dock = DockStyle.Fill }; t.Controls.Add(d, 1, 2); t.SetColumnSpan(d, 3);
        return t;
    }
}
