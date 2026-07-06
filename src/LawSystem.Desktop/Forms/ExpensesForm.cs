namespace LawSystem.Desktop.Forms;

public sealed class ExpensesForm : FormTemplateBase
{
    public ExpensesForm() : base("Expenses") { }
    protected override Control BuildEditorPanel()
    {
        var t = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 4, Padding = new Padding(10) };
        for (int i = 0; i < 4; i++) t.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, i % 2 == 0 ? 15 : 35));
        t.Controls.Add(new Label { Text = "Case" }, 0, 0); t.Controls.Add(new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList }, 1, 0);
        t.Controls.Add(new Label { Text = "Expense Date" }, 2, 0); t.Controls.Add(new DateTimePicker(), 3, 0);
        t.Controls.Add(new Label { Text = "Type" }, 0, 1); t.Controls.Add(new TextBox(), 1, 1);
        t.Controls.Add(new Label { Text = "Amount" }, 2, 1); t.Controls.Add(new NumericUpDown { DecimalPlaces = 2, Maximum = 100000000 }, 3, 1);
        t.Controls.Add(new Label { Text = "Notes" }, 0, 2); var n = new TextBox { Multiline = true, Dock = DockStyle.Fill }; t.Controls.Add(n, 1, 2); t.SetColumnSpan(n, 3);
        return t;
    }
}
