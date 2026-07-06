using Microsoft.Data.SqlClient;
using Microsoft.Extensions.Configuration;

namespace LawSystem.Desktop.Data;

public sealed class AppDb
{
    private readonly string _connectionString;

    public AppDb()
    {
        var configuration = new ConfigurationBuilder()
            .SetBasePath(AppContext.BaseDirectory)
            .AddJsonFile("appsettings.json", optional: false)
            .Build();

        _connectionString = configuration.GetConnectionString("LawSystem")
            ?? throw new InvalidOperationException("Connection string 'LawSystem' not found.");
    }

    public SqlConnection OpenConnection()
    {
        var connection = new SqlConnection(_connectionString);
        connection.Open();
        return connection;
    }
}
