using System.Text;
using System.Text.RegularExpressions;

namespace SqlSchemaCompareTool;

public sealed class SchemaComparer
{
    public List<SchemaDifference> Compare(
        IReadOnlyDictionary<SchemaObjectKey, SchemaObject> source,
        IReadOnlyDictionary<SchemaObjectKey, SchemaObject> target)
    {
        var differences = new List<SchemaDifference>();

        foreach (var sourceItem in source.OrderBy(item => item.Key.Kind).ThenBy(item => item.Key.Schema).ThenBy(item => item.Key.Name))
        {
            if (!target.TryGetValue(sourceItem.Key, out var targetObject))
            {
                differences.Add(new SchemaDifference
                {
                    DifferenceKind = SchemaDifferenceKind.Add,
                    Key = sourceItem.Key,
                    Source = sourceItem.Value,
                    UpdateSql = BuildAddSql(sourceItem.Value)
                });
                continue;
            }

            var updateSql = BuildChangeSql(sourceItem.Value, targetObject);
            if (!string.IsNullOrWhiteSpace(updateSql))
            {
                differences.Add(new SchemaDifference
                {
                    DifferenceKind = SchemaDifferenceKind.Change,
                    Key = sourceItem.Key,
                    Source = sourceItem.Value,
                    Target = targetObject,
                    UpdateSql = updateSql
                });
            }
        }

        foreach (var targetItem in target.OrderBy(item => item.Key.Kind).ThenBy(item => item.Key.Schema).ThenBy(item => item.Key.Name))
        {
            if (source.ContainsKey(targetItem.Key))
            {
                continue;
            }

            differences.Add(new SchemaDifference
            {
                Include = false,
                DifferenceKind = SchemaDifferenceKind.Delete,
                Key = targetItem.Key,
                Target = targetItem.Value,
                UpdateSql = BuildDeleteSql(targetItem.Value)
            });
        }

        return differences;
    }

    private static string BuildAddSql(SchemaObject source)
    {
        if (source.Key.Kind is SqlObjectKind.View or SqlObjectKind.Procedure or SqlObjectKind.Function or SqlObjectKind.Trigger)
        {
            return EnsureSchemaSql(source.Key.Schema) + NormalizeCreateModuleForApply(source.DefinitionSql, source.Key.Kind);
        }

        return source.Key.Kind == SqlObjectKind.Schema
            ? source.DefinitionSql
            : EnsureSchemaSql(source.Key.Schema) + source.DefinitionSql;
    }

    private static string BuildChangeSql(SchemaObject source, SchemaObject target)
    {
        if (source.Key.Kind != SqlObjectKind.Table)
        {
            if (NormalizeSql(source.DefinitionSql) == NormalizeSql(target.DefinitionSql))
            {
                return string.Empty;
            }

            if (source.Key.Kind is SqlObjectKind.View or SqlObjectKind.Procedure or SqlObjectKind.Function or SqlObjectKind.Trigger)
            {
                return NormalizeCreateModuleForApply(source.DefinitionSql, source.Key.Kind);
            }

            return SqlBatchRunner.JoinBatches([BuildDeleteSql(target), BuildAddSql(source)]);
        }

        var batches = new List<string>();
        var targetColumns = target.Columns.ToDictionary(column => column.Name, StringComparer.OrdinalIgnoreCase);

        foreach (var sourceColumn in source.Columns)
        {
            if (!targetColumns.TryGetValue(sourceColumn.Name, out var targetColumn))
            {
                batches.Add($"ALTER TABLE [{source.Key.Schema}].[{source.Key.Name}] ADD {sourceColumn.ToColumnSql(includeDefault: true)};");
                continue;
            }

            if (!string.Equals(sourceColumn.ComparisonText, targetColumn.ComparisonText, StringComparison.OrdinalIgnoreCase))
            {
                if (sourceColumn.IsIdentity || targetColumn.IsIdentity)
                {
                    batches.Add($"""
                        -- Column [{sourceColumn.Name}] differs but identity columns cannot be altered directly.
                        -- Source: {sourceColumn.ComparisonText}
                        -- Target: {targetColumn.ComparisonText}
                        """);
                }
                else
                {
                    batches.Add($"ALTER TABLE [{source.Key.Schema}].[{source.Key.Name}] ALTER COLUMN {sourceColumn.ToColumnSql(includeDefault: false)};");
                }
            }
        }

        return SqlBatchRunner.JoinBatches(batches);
    }

    private static string BuildDeleteSql(SchemaObject target)
    {
        return target.Key.Kind switch
        {
            SqlObjectKind.Schema => $"DROP SCHEMA [{target.Key.Schema}];",
            SqlObjectKind.Table => $"DROP TABLE [{target.Key.Schema}].[{target.Key.Name}];",
            SqlObjectKind.KeyConstraint => DropTableConstraintSql(target),
            SqlObjectKind.CheckConstraint => DropTableConstraintSql(target),
            SqlObjectKind.ForeignKey => DropTableConstraintSql(target),
            SqlObjectKind.Index => DropIndexSql(target),
            SqlObjectKind.View => $"DROP VIEW [{target.Key.Schema}].[{target.Key.Name}];",
            SqlObjectKind.Procedure => $"DROP PROCEDURE [{target.Key.Schema}].[{target.Key.Name}];",
            SqlObjectKind.Function => $"DROP FUNCTION [{target.Key.Schema}].[{target.Key.Name}];",
            SqlObjectKind.Trigger => $"DROP TRIGGER [{target.Key.Schema}].[{target.Key.Name}];",
            SqlObjectKind.User => $"DROP USER [{target.Key.Name}];",
            SqlObjectKind.Role => $"DROP ROLE [{target.Key.Name}];",
            SqlObjectKind.RoleMember => DropRoleMemberSql(target),
            SqlObjectKind.Permission => RevokePermissionSql(target),
            SqlObjectKind.Certificate => $"DROP CERTIFICATE [{target.Key.Name}];",
            _ => string.Empty
        };
    }

    private static string DropTableConstraintSql(SchemaObject target)
    {
        var parts = target.Key.Name.Split('.', 2);
        return parts.Length != 2
            ? $"-- Could not identify constraint parent for {target.Key.DisplayName}"
            : $"ALTER TABLE [{target.Key.Schema}].[{parts[0]}] DROP CONSTRAINT [{parts[1]}];";
    }

    private static string DropIndexSql(SchemaObject target)
    {
        var parts = target.Key.Name.Split('.', 2);
        return parts.Length != 2
            ? $"-- Could not identify index parent for {target.Key.DisplayName}"
            : $"DROP INDEX [{parts[1]}] ON [{target.Key.Schema}].[{parts[0]}];";
    }

    private static string DropRoleMemberSql(SchemaObject target)
    {
        var parts = target.Key.Name.Split('.', 2);
        return parts.Length != 2
            ? $"-- Could not identify role membership for {target.Key.DisplayName}"
            : $"ALTER ROLE [{parts[0]}] DROP MEMBER [{parts[1]}];";
    }

    private static string RevokePermissionSql(SchemaObject target)
    {
        var parts = target.Key.Name.Split('.');
        if (parts.Length < 5)
        {
            return $"-- Could not identify permission for {target.Key.DisplayName}";
        }

        return $"-- Review before running: {target.DefinitionSql}{Environment.NewLine}-- Use REVOKE or DENY manually if needed.";
    }

    private static string EnsureSchemaSql(string schema)
    {
        if (schema.Equals("dbo", StringComparison.OrdinalIgnoreCase))
        {
            return string.Empty;
        }

        return $"""
            IF SCHEMA_ID(N'{schema.Replace("'", "''")}') IS NULL
                EXEC(N'CREATE SCHEMA [{schema.Replace("]", "]]")}]');
            GO

            """;
    }

    private static string NormalizeCreateModuleForApply(string definition, SqlObjectKind kind)
    {
        if (string.IsNullOrWhiteSpace(definition))
        {
            return "-- Definition is encrypted or unavailable.";
        }

        var normalized = Regex.Replace(
            definition.Trim(),
            @"\b(?:CREATE|ALTER)\s+(PROCEDURE|PROC|VIEW|FUNCTION|TRIGGER)\b",
            match => match.Groups[1].Value.Equals("PROC", StringComparison.OrdinalIgnoreCase)
                ? "CREATE OR ALTER PROC"
                : $"CREATE OR ALTER {match.Groups[1].Value}",
            RegexOptions.IgnoreCase,
            TimeSpan.FromSeconds(1));

        return kind == SqlObjectKind.Trigger
            ? $"DROP TRIGGER IF EXISTS [{ExtractSchemaName(definition)}].[{ExtractObjectName(definition)}];\r\nGO\r\n{definition}"
            : normalized;
    }

    private static string NormalizeSql(string sql)
    {
        return Regex.Replace(sql ?? string.Empty, @"\s+", " ").Trim().ToUpperInvariant();
    }

    private static string ExtractSchemaName(string definition)
    {
        var match = Regex.Match(definition, @"\b(?:CREATE|ALTER)\s+TRIGGER\s+\[?(?<schema>\w+)\]?\.\[?(?<name>\w+)\]?", RegexOptions.IgnoreCase);
        return match.Success ? match.Groups["schema"].Value : "dbo";
    }

    private static string ExtractObjectName(string definition)
    {
        var match = Regex.Match(definition, @"\b(?:CREATE|ALTER)\s+TRIGGER\s+\[?(?<schema>\w+)\]?\.\[?(?<name>\w+)\]?", RegexOptions.IgnoreCase);
        return match.Success ? match.Groups["name"].Value : "UnknownTrigger";
    }
}
