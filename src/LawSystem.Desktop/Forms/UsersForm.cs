namespace LawSystem.Desktop.Forms;

public sealed class UsersForm : FormTemplateBase
{
    public UsersForm() : base("Users & Permissions") { }

    protected override Control BuildEditorPanel()
    {
        var root = new SplitContainer { Dock = DockStyle.Fill, SplitterDistance = 420 };

        var userCard = new GroupBox { Text = "User Info", Dock = DockStyle.Fill, Padding = new Padding(10) };
        var userLayout = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 2 };
        userLayout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 35));
        userLayout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 65));
        userLayout.Controls.Add(new Label { Text = "Username", Anchor = AnchorStyles.Left, AutoSize = true }, 0, 0);
        userLayout.Controls.Add(new TextBox(), 1, 0);
        userLayout.Controls.Add(new Label { Text = "Full Name", Anchor = AnchorStyles.Left, AutoSize = true }, 0, 1);
        userLayout.Controls.Add(new TextBox(), 1, 1);
        userLayout.Controls.Add(new Label { Text = "Password", Anchor = AnchorStyles.Left, AutoSize = true }, 0, 2);
        userLayout.Controls.Add(new TextBox { UseSystemPasswordChar = true }, 1, 2);
        userLayout.Controls.Add(new Label { Text = "Authority/Role", Anchor = AnchorStyles.Left, AutoSize = true }, 0, 3);
        userLayout.Controls.Add(new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList }, 1, 3);
        userLayout.Controls.Add(new CheckBox { Text = "Active", Checked = true, AutoSize = true }, 1, 4);
        userCard.Controls.Add(userLayout);

        var permissionCard = new GroupBox { Text = "Dynamic Permissions Matrix", Dock = DockStyle.Fill, Padding = new Padding(10) };
        var permissionGrid = new DataGridView { Dock = DockStyle.Fill, AllowUserToAddRows = false, AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode.Fill };
        permissionGrid.Columns.Add("module", "Module");
        permissionGrid.Columns.Add("key", "Permission Key");
        permissionGrid.Columns.Add(new DataGridViewCheckBoxColumn { Name = "allow", HeaderText = "Allow" });
        permissionCard.Controls.Add(permissionGrid);

        root.Panel1.Controls.Add(userCard);
        root.Panel2.Controls.Add(permissionCard);
        return root;
    }
}
