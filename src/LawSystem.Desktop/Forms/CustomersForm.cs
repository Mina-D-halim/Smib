namespace LawSystem.Desktop.Forms;

public sealed class CustomersForm : FormTemplateBase
{
    public CustomersForm() : base("Customers") { }

    protected override Control BuildEditorPanel()
    {
        var tabs = new TabControl { Dock = DockStyle.Fill };

        var customerPage = new TabPage("Customer Data");
        var t = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 4, Padding = new Padding(10) };
        for (int i = 0; i < 4; i++) t.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, i % 2 == 0 ? 15 : 35));
        t.Controls.Add(new Label { Text = "Customer Name", AutoSize = true }, 0, 0); t.Controls.Add(new TextBox(), 1, 0);
        t.Controls.Add(new Label { Text = "National ID", AutoSize = true }, 2, 0); t.Controls.Add(new TextBox(), 3, 0);
        t.Controls.Add(new Label { Text = "POA Number", AutoSize = true }, 0, 1); t.Controls.Add(new TextBox(), 1, 1);
        t.Controls.Add(new Label { Text = "Phone 1", AutoSize = true }, 2, 1); t.Controls.Add(new TextBox(), 3, 1);
        t.Controls.Add(new Label { Text = "Phone 2", AutoSize = true }, 0, 2); t.Controls.Add(new TextBox(), 1, 2);
        t.Controls.Add(new Label { Text = "Address", AutoSize = true }, 2, 2); var ad = new TextBox { Multiline = true, Height = 60 }; t.Controls.Add(ad, 3, 2);
        customerPage.Controls.Add(t);

        var casesPage = new TabPage("Customer Cases");
        var casesGrid = new DataGridView { Dock = DockStyle.Fill, AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode.Fill };
        casesGrid.Columns.Add("caseNumber", "Case Number");
        casesGrid.Columns.Add("caseType", "Case Type");
        casesGrid.Columns.Add("status", "Status");
        casesPage.Controls.Add(casesGrid);

        tabs.TabPages.Add(customerPage);
        tabs.TabPages.Add(casesPage);
        return tabs;
    }
}
