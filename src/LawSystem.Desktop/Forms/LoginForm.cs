using LawSystem.Desktop.Services;

namespace LawSystem.Desktop.Forms;

public class LoginForm : Form
{
    private readonly TextBox _txtUserName = new() { PlaceholderText = "Username", Dock = DockStyle.Top };
    private readonly TextBox _txtPassword = new() { PlaceholderText = "Password", UseSystemPasswordChar = true, Dock = DockStyle.Top };
    private readonly Button _btnLogin = new() { Text = "Login", Dock = DockStyle.Top, Height = 36 };
    private readonly Label _lblResult = new() { Dock = DockStyle.Top, Height = 25 };

    public LoginForm()
    {
        Text = "LawSystem - Login";
        Width = 360;
        Height = 230;

        _btnLogin.Click += BtnLogin_Click;

        var panel = new Panel { Dock = DockStyle.Fill, Padding = new Padding(20) };
        panel.Controls.Add(_lblResult);
        panel.Controls.Add(_btnLogin);
        panel.Controls.Add(_txtPassword);
        panel.Controls.Add(_txtUserName);

        Controls.Add(panel);
    }

    private void BtnLogin_Click(object? sender, EventArgs e)
    {
        try
        {
            var service = new AuthService();
            var user = service.Login(_txtUserName.Text.Trim(), _txtPassword.Text);

            if (user is null)
            {
                _lblResult.Text = "Invalid username/password";
                return;
            }

            Hide();
            var main = new MainForm(user.FullName);
            main.FormClosed += (_, _) => Close();
            main.Show();
        }
        catch (Exception ex)
        {
            MessageBox.Show($"Login error: {ex.Message}", "Error", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }
}
