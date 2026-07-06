namespace LawSystem.Desktop.Forms;

public sealed class CitiesAreasForm : FormTemplateBase
{
    public CitiesAreasForm() : base("Cities & Areas") { }
    protected override Control BuildEditorPanel()
    {
        var tabs = new TabControl { Dock = DockStyle.Fill };
        var city = new TabPage("City");
        var area = new TabPage("Area");
        city.Controls.Add(new TextBox { Dock = DockStyle.Top, PlaceholderText = "City Name" });
        var p = new Panel { Dock = DockStyle.Top, Height = 70 };
        p.Controls.Add(new ComboBox { Dock = DockStyle.Top, DropDownStyle = ComboBoxStyle.DropDownList });
        p.Controls.Add(new TextBox { Dock = DockStyle.Top, PlaceholderText = "Area Name" });
        area.Controls.Add(p);
        tabs.TabPages.Add(city); tabs.TabPages.Add(area);
        return tabs;
    }
}
