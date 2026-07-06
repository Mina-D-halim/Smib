namespace LawSystem.Desktop.Forms;

public sealed class EmployeesForm : FormTemplateBase
{
    public EmployeesForm() : base("Employees") { }
    protected override Control BuildEditorPanel()
    {
        var t = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 4, Padding = new Padding(10) };
        for (int i = 0; i < 4; i++) t.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, i % 2 == 0 ? 15 : 35));
        t.Controls.Add(new Label { Text = "Name" }, 0, 0); t.Controls.Add(new TextBox(), 1, 0);
        t.Controls.Add(new Label { Text = "Phone 1" }, 2, 0); t.Controls.Add(new TextBox(), 3, 0);
        t.Controls.Add(new Label { Text = "Phone 2" }, 0, 1); t.Controls.Add(new TextBox(), 1, 1);
        t.Controls.Add(new Label { Text = "National ID" }, 2, 1); t.Controls.Add(new TextBox(), 3, 1);
        t.Controls.Add(new Label { Text = "Area" }, 0, 2); t.Controls.Add(new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList }, 1, 2);
        return t;
    }
}
