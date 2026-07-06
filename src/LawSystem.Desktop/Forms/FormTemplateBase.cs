namespace LawSystem.Desktop.Forms;

public abstract class FormTemplateBase : Form
{
    protected readonly DataGridView Grid = new() { Dock = DockStyle.Fill, AutoGenerateColumns = true };
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
    protected readonly Button BtnNew = new() { Text = "New" };
    protected readonly Button BtnSave = new() { Text = "Save" };
    protected readonly Button BtnDelete = new() { Text = "Delete" };
    protected readonly Button BtnRefresh = new() { Text = "Refresh" };
=======
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
    protected readonly Button BtnNew = new() { Text = "جديد" };
    protected readonly Button BtnSave = new() { Text = "حفظ" };
    protected readonly Button BtnDelete = new() { Text = "حذف" };
    protected readonly Button BtnRefresh = new() { Text = "تحديث" };
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs

    protected FormTemplateBase(string title)
    {
        Text = title;
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
        Width = 1100;
        Height = 700;

        var actions = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 45, Padding = new Padding(8) };
        actions.Controls.AddRange([BtnNew, BtnSave, BtnDelete, BtnRefresh]);

        var split = new SplitContainer { Dock = DockStyle.Fill, Orientation = Orientation.Horizontal, SplitterDistance = 260 };
        split.Panel1.Controls.Add(BuildEditorPanel());
=======
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
        Width = 1200;
        Height = 760;

        // DPI + Arabic layout defaults to avoid broken rendering on different PCs
        AutoScaleMode = AutoScaleMode.Dpi;
        Font = new Font("Segoe UI", 10F, FontStyle.Regular, GraphicsUnit.Point);
        RightToLeft = RightToLeft.Yes;
        RightToLeftLayout = true;
        StartPosition = FormStartPosition.CenterScreen;
        WindowState = FormWindowState.Maximized;

        var actions = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 50, Padding = new Padding(8), RightToLeft = RightToLeft.Yes };
        actions.Controls.AddRange([BtnNew, BtnSave, BtnDelete, BtnRefresh]);

        var split = new SplitContainer { Dock = DockStyle.Fill, Orientation = Orientation.Horizontal, SplitterDistance = 300 };
        var editor = BuildEditorPanel();
        split.Panel1.Controls.Add(editor);
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
        split.Panel2.Controls.Add(Grid);

        Controls.Add(split);
        Controls.Add(actions);
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
    }

    protected abstract Control BuildEditorPanel();
=======
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs

        ApplyGridDefaultsRecursive(this);
    }

    protected abstract Control BuildEditorPanel();

    private static void ApplyGridDefaultsRecursive(Control root)
    {
        foreach (Control control in root.Controls)
        {
            if (control is DataGridView grid)
            {
                grid.RightToLeft = RightToLeft.Yes;
                grid.AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode.Fill;
                grid.AutoSizeRowsMode = DataGridViewAutoSizeRowsMode.AllCells;
                grid.ColumnHeadersHeightSizeMode = DataGridViewColumnHeadersHeightSizeMode.AutoSize;
                grid.RowHeadersVisible = false;
                grid.SelectionMode = DataGridViewSelectionMode.FullRowSelect;
                grid.MultiSelect = false;
                grid.AllowUserToAddRows = false;
                grid.AllowUserToResizeRows = false;
                grid.DefaultCellStyle.Alignment = DataGridViewContentAlignment.MiddleCenter;
                grid.ColumnHeadersDefaultCellStyle.Alignment = DataGridViewContentAlignment.MiddleCenter;
            }

            if (control.HasChildren)
                ApplyGridDefaultsRecursive(control);
        }
    }
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
<<<<<<< ours
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
=======
>>>>>>> theirs
}
