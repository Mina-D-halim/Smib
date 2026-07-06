namespace LawSystem.Desktop.Forms;

public class MainForm : Form
{
    public MainForm(string fullName)
    {
        Text = "LawSystem - Dashboard";
        Width = 1000;
        Height = 700;

        var menu = new MenuStrip();
        AddMenuItem(menu, "Users", () => new UsersForm().ShowDialog(this));
        AddMenuItem(menu, "Customers", () => new CustomersForm().ShowDialog(this));
        AddMenuItem(menu, "Cases", () => new CasesForm().ShowDialog(this));
        AddMenuItem(menu, "Employees", () => new EmployeesForm().ShowDialog(this));
        AddMenuItem(menu, "Cities/Areas", () => new CitiesAreasForm().ShowDialog(this));
        AddMenuItem(menu, "Courts", () => new CourtsForm().ShowDialog(this));
        AddMenuItem(menu, "Expenses", () => new ExpensesForm().ShowDialog(this));
        AddMenuItem(menu, "Case Procedures", () => new CaseProceduresForm().ShowDialog(this));

        var welcome = new Label
        {
            Dock = DockStyle.Fill,
            TextAlign = ContentAlignment.MiddleCenter,
            Font = new Font("Segoe UI", 13, FontStyle.Bold),
            Text = $"Welcome {fullName}\nدي شاشات فارغة كاملة - ابدأ تضيف الكود داخل كل فورم"
        };

        Controls.Add(welcome);
        Controls.Add(menu);
        MainMenuStrip = menu;
    }

    private static void AddMenuItem(MenuStrip menu, string title, Action action)
    {
        var item = new ToolStripMenuItem(title);
        item.Click += (_, _) => action();
        menu.Items.Add(item);
    }
}
