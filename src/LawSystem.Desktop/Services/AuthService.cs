using System.Security.Cryptography;
using LawSystem.Desktop.Data;
using LawSystem.Desktop.Models;
using Microsoft.Data.SqlClient;

namespace LawSystem.Desktop.Services;

public sealed class AuthService
{
    private readonly AppDb _db = new();

    public AppUser? Login(string userName, string password)
    {
        using var conn = _db.OpenConnection();
        using var cmd = new SqlCommand(@"
            SELECT UserId, UserName, FullName, IsActive, PasswordHash, PasswordSalt
            FROM dbo.[User]
            WHERE UserName = @UserName;", conn);

        cmd.Parameters.AddWithValue("@UserName", userName);

        using var reader = cmd.ExecuteReader();
        if (!reader.Read()) return null;

        var isActive = reader.GetBoolean(reader.GetOrdinal("IsActive"));
        if (!isActive) return null;

        var hash = (byte[])reader["PasswordHash"];
        var salt = (byte[])reader["PasswordSalt"];
        if (!VerifyPassword(password, hash, salt)) return null;

        return new AppUser
        {
            UserId = (int)reader["UserId"],
            UserName = (string)reader["UserName"],
            FullName = (string)reader["FullName"],
            IsActive = true
        };
    }

    private static bool VerifyPassword(string password, byte[] expectedHash, byte[] salt)
    {
        using var derive = new Rfc2898DeriveBytes(password, salt, 100_000, HashAlgorithmName.SHA256);
        var computedHash = derive.GetBytes(expectedHash.Length);
        return CryptographicOperations.FixedTimeEquals(computedHash, expectedHash);
    }
}
