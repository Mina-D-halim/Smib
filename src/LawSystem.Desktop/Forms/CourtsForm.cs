namespace LawSystem.Desktop.Forms;

public sealed class CourtsForm : FormTemplateBase
{
    public CourtsForm() : base("Courts") { }
    protected override Control BuildEditorPanel()
    {
        var t = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 4, Padding = new Padding(10) };
        for (int i = 0; i < 4; i++) t.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, i % 2 == 0 ? 15 : 35));
        t.Controls.Add(new Label { Text = "Court Name" }, 0, 0); t.Controls.Add(new TextBox(), 1, 0);
        t.Controls.Add(new Label { Text = "Court Type" }, 2, 0); t.Controls.Add(new TextBox(), 3, 0);
        t.Controls.Add(new Label { Text = "Area" }, 0, 1); t.Controls.Add(new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList }, 1, 1);
        return t;
    }
}
