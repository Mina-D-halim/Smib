using Microsoft.Data.SqlClient;

namespace SqlSchemaCompareTool;

public sealed class DatabaseConnectionSettings
{
    public string Server { get; set; } = string.Empty;
    public string Database { get; set; } = string.Empty;
    public bool UseSqlAuthentication { get; set; } = true;
    public string UserName { get; set; } = "sa";
    public string Password { get; set; } = string.Empty;
    public bool TrustServerCertificate { get; set; } = true;
    public bool Encrypt { get; set; }

    public string DisplayName => string.IsNullOrWhiteSpace(Server) || string.IsNullOrWhiteSpace(Database)
        ? "Not selected"
        : $"{Server}.{Database}";

    public string BuildConnectionString()
    {
        var builder = new SqlConnectionStringBuilder
        {
            DataSource = Server.Trim(),
            InitialCatalog = Database.Trim(),
            TrustServerCertificate = TrustServerCertificate,
            Encrypt = Encrypt,
            ConnectTimeout = 15
        };

        if (UseSqlAuthentication)
        {
            builder.UserID = UserName.Trim();
            builder.Password = Password;
            builder.IntegratedSecurity = false;
        }
        else
        {
            builder.IntegratedSecurity = true;
        }

        return builder.ConnectionString;
    }
}
