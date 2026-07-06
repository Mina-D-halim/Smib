using Microsoft.Data.SqlClient;
using System.Text;
using System.Text.RegularExpressions;

namespace SqlSchemaCompareTool;

public static class SqlBatchRunner
{
    private static readonly Regex GoRegex = new(@"^\s*GO\s*(?:--.*)?$", RegexOptions.IgnoreCase | RegexOptions.Multiline | RegexOptions.Compiled);

    public static async Task ExecuteScriptAsync(string connectionString, string script, CancellationToken cancellationToken)
    {
        await using var connection = new SqlConnection(connectionString);
        await connection.OpenAsync(cancellationToken);

        foreach (var batch in SplitBatches(script))
        {
            if (string.IsNullOrWhiteSpace(batch))
            {
                continue;
            }

            await using var command = new SqlCommand(batch, connection)
            {
                CommandTimeout = 120
            };
            await command.ExecuteNonQueryAsync(cancellationToken);
        }
    }

    private static IEnumerable<string> SplitBatches(string script)
    {
        var start = 0;
        foreach (Match match in GoRegex.Matches(script))
        {
            yield return script[start..match.Index];
            start = match.Index + match.Length;
        }

        yield return script[start..];
    }

    public static string JoinBatches(IEnumerable<string> batches)
    {
        var builder = new StringBuilder();
        foreach (var batch in batches.Where(batch => !string.IsNullOrWhiteSpace(batch)))
        {
            builder.AppendLine(batch.Trim());
            builder.AppendLine("GO");
            builder.AppendLine();
        }

        return builder.ToString();
    }
}
