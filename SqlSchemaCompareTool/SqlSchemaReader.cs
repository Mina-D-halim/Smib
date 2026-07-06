using Microsoft.Data.SqlClient;
using System.Text;

namespace SqlSchemaCompareTool;

public sealed class SqlSchemaReader
{
    public async Task<IReadOnlyDictionary<SchemaObjectKey, SchemaObject>> ReadSchemaAsync(string connectionString, CancellationToken cancellationToken)
    {
        var result = new Dictionary<SchemaObjectKey, SchemaObject>();
        await using var connection = new SqlConnection(connectionString);
        await connection.OpenAsync(cancellationToken);

        foreach (var schema in await ReadSchemasAsync(connection, cancellationToken))
        {
            result[schema.Key] = schema;
        }

        foreach (var table in await ReadTablesAsync(connection, cancellationToken))
        {
            result[table.Key] = table;
        }

        foreach (var constraint in await ReadKeyConstraintsAsync(connection, cancellationToken))
        {
            result[constraint.Key] = constraint;
        }

        foreach (var constraint in await ReadCheckConstraintsAsync(connection, cancellationToken))
        {
            result[constraint.Key] = constraint;
        }

        foreach (var foreignKey in await ReadForeignKeysAsync(connection, cancellationToken))
        {
            result[foreignKey.Key] = foreignKey;
        }

        foreach (var index in await ReadIndexesAsync(connection, cancellationToken))
        {
            result[index.Key] = index;
        }

        foreach (var module in await ReadModulesAsync(connection, cancellationToken))
        {
            result[module.Key] = module;
        }

        foreach (var securityObject in await ReadSecurityObjectsAsync(connection, cancellationToken))
        {
            result[securityObject.Key] = securityObject;
        }

        foreach (var certificate in await ReadCertificatesAsync(connection, cancellationToken))
        {
            result[certificate.Key] = certificate;
        }

        return result;
    }

    private static async Task<List<SchemaObject>> ReadSchemasAsync(SqlConnection connection, CancellationToken cancellationToken)
    {
        const string sql = """
            SELECT name
            FROM sys.schemas
            WHERE schema_id < 16384
              AND name NOT IN ('dbo', 'guest', 'INFORMATION_SCHEMA', 'sys')
            ORDER BY name;
            """;

        var result = new List<SchemaObject>();
        await using var command = new SqlCommand(sql, connection);
        await using var reader = await command.ExecuteReaderAsync(cancellationToken);
        while (await reader.ReadAsync(cancellationToken))
        {
            var name = reader.GetString(0);
            result.Add(new SchemaObject
            {
                Key = new SchemaObjectKey(SqlObjectKind.Schema, name, name),
                DefinitionSql = $"CREATE SCHEMA [{EscapeIdentifier(name)}];"
            });
        }

        return result;
    }

    private static async Task<List<SchemaObject>> ReadTablesAsync(SqlConnection connection, CancellationToken cancellationToken)
    {
        const string tableSql = """
            SELECT
                s.name AS SchemaName,
                t.name AS TableName,
                c.name AS ColumnName,
                ty.name AS TypeName,
                c.max_length,
                c.precision,
                c.scale,
                c.is_nullable,
                c.is_identity,
                dc.definition AS DefaultDefinition,
                ic.key_ordinal
            FROM sys.tables t
            JOIN sys.schemas s ON s.schema_id = t.schema_id
            JOIN sys.columns c ON c.object_id = t.object_id
            JOIN sys.types ty ON ty.user_type_id = c.user_type_id
            LEFT JOIN sys.default_constraints dc ON dc.parent_object_id = c.object_id AND dc.parent_column_id = c.column_id
            LEFT JOIN sys.indexes i ON i.object_id = t.object_id AND i.is_primary_key = 1
            LEFT JOIN sys.index_columns ic ON ic.object_id = c.object_id AND ic.index_id = i.index_id AND ic.column_id = c.column_id
            WHERE t.is_ms_shipped = 0
            ORDER BY s.name, t.name, c.column_id;
            """;

        var tables = new Dictionary<SchemaObjectKey, SchemaObject>();
        await using var command = new SqlCommand(tableSql, connection);
        await using var reader = await command.ExecuteReaderAsync(cancellationToken);

        while (await reader.ReadAsync(cancellationToken))
        {
            var schema = reader.GetString(0);
            var table = reader.GetString(1);
            var key = new SchemaObjectKey(SqlObjectKind.Table, schema, table);

            if (!tables.TryGetValue(key, out var schemaObject))
            {
                schemaObject = new SchemaObject { Key = key };
                tables.Add(key, schemaObject);
            }

            var column = new SchemaColumn
            {
                Name = reader.GetString(2),
                TypeSql = BuildTypeSql(reader.GetString(3), reader.GetInt16(4), reader.GetByte(5), reader.GetByte(6)),
                IsNullable = reader.GetBoolean(7),
                IsIdentity = reader.GetBoolean(8),
                DefaultSql = reader.IsDBNull(9) ? null : reader.GetString(9)
            };
            schemaObject.Columns.Add(column);

            if (!reader.IsDBNull(10))
            {
                schemaObject.PrimaryKeyColumns.Add(column.Name);
            }
        }

        foreach (var table in tables.Values)
        {
            table.PrimaryKeyColumns.Sort(StringComparer.OrdinalIgnoreCase);
            table.DefinitionSql = BuildCreateTableSql(table);
        }

        return tables.Values.ToList();
    }

    private static async Task<List<SchemaObject>> ReadModulesAsync(SqlConnection connection, CancellationToken cancellationToken)
    {
        const string moduleSql = """
            SELECT
                CASE o.type
                    WHEN 'P' THEN 'Procedure'
                    WHEN 'V' THEN 'View'
                    WHEN 'FN' THEN 'Function'
                    WHEN 'IF' THEN 'Function'
                    WHEN 'TF' THEN 'Function'
                    WHEN 'TR' THEN 'Trigger'
                END AS ObjectKind,
                s.name AS SchemaName,
                o.name AS ObjectName,
                OBJECT_DEFINITION(o.object_id) AS DefinitionSql
            FROM sys.objects o
            JOIN sys.schemas s ON s.schema_id = o.schema_id
            WHERE o.is_ms_shipped = 0
              AND o.type IN ('P', 'V', 'FN', 'IF', 'TF', 'TR')
            ORDER BY ObjectKind, s.name, o.name;
            """;

        var modules = new List<SchemaObject>();
        await using var command = new SqlCommand(moduleSql, connection);
        await using var reader = await command.ExecuteReaderAsync(cancellationToken);

        while (await reader.ReadAsync(cancellationToken))
        {
            var kind = Enum.Parse<SqlObjectKind>(reader.GetString(0));
            var key = new SchemaObjectKey(kind, reader.GetString(1), reader.GetString(2));
            modules.Add(new SchemaObject
            {
                Key = key,
                DefinitionSql = reader.IsDBNull(3) ? "" : reader.GetString(3)
            });
        }

        return modules;
    }

    private static async Task<List<SchemaObject>> ReadKeyConstraintsAsync(SqlConnection connection, CancellationToken cancellationToken)
    {
        const string sql = """
            SELECT
                s.name AS SchemaName,
                t.name AS TableName,
                kc.name AS ConstraintName,
                kc.type,
                i.type_desc,
                STRING_AGG(CONCAT('[', c.name, ']', CASE WHEN ic.is_descending_key = 1 THEN ' DESC' ELSE ' ASC' END), ', ')
                    WITHIN GROUP (ORDER BY ic.key_ordinal) AS ColumnsSql
            FROM sys.key_constraints kc
            JOIN sys.tables t ON t.object_id = kc.parent_object_id
            JOIN sys.schemas s ON s.schema_id = t.schema_id
            JOIN sys.indexes i ON i.object_id = kc.parent_object_id AND i.index_id = kc.unique_index_id
            JOIN sys.index_columns ic ON ic.object_id = i.object_id AND ic.index_id = i.index_id AND ic.key_ordinal > 0
            JOIN sys.columns c ON c.object_id = ic.object_id AND c.column_id = ic.column_id
            WHERE t.is_ms_shipped = 0
            GROUP BY s.name, t.name, kc.name, kc.type, i.type_desc
            ORDER BY s.name, t.name, kc.name;
            """;

        var result = new List<SchemaObject>();
        await using var command = new SqlCommand(sql, connection);
        await using var reader = await command.ExecuteReaderAsync(cancellationToken);
        while (await reader.ReadAsync(cancellationToken))
        {
            var schema = reader.GetString(0);
            var table = reader.GetString(1);
            var name = reader.GetString(2);
            var constraintType = reader.GetString(3) == "PK" ? "PRIMARY KEY" : "UNIQUE";
            var indexType = reader.GetString(4).Contains("CLUSTERED", StringComparison.OrdinalIgnoreCase) ? "CLUSTERED" : "NONCLUSTERED";
            var columns = reader.GetString(5);

            result.Add(new SchemaObject
            {
                Key = new SchemaObjectKey(SqlObjectKind.KeyConstraint, schema, $"{table}.{name}"),
                DefinitionSql = $"ALTER TABLE [{schema}].[{table}] ADD CONSTRAINT [{name}] {constraintType} {indexType} ({columns});"
            });
        }

        return result;
    }

    private static async Task<List<SchemaObject>> ReadCheckConstraintsAsync(SqlConnection connection, CancellationToken cancellationToken)
    {
        const string sql = """
            SELECT
                s.name AS SchemaName,
                t.name AS TableName,
                cc.name AS ConstraintName,
                cc.definition,
                cc.is_not_trusted,
                cc.is_disabled
            FROM sys.check_constraints cc
            JOIN sys.tables t ON t.object_id = cc.parent_object_id
            JOIN sys.schemas s ON s.schema_id = t.schema_id
            WHERE t.is_ms_shipped = 0
            ORDER BY s.name, t.name, cc.name;
            """;

        var result = new List<SchemaObject>();
        await using var command = new SqlCommand(sql, connection);
        await using var reader = await command.ExecuteReaderAsync(cancellationToken);
        while (await reader.ReadAsync(cancellationToken))
        {
            var schema = reader.GetString(0);
            var table = reader.GetString(1);
            var name = reader.GetString(2);
            var definition = reader.GetString(3);
            var trust = reader.GetBoolean(4) ? "WITH NOCHECK" : "WITH CHECK";
            var disabledSql = reader.GetBoolean(5) ? $"{Environment.NewLine}ALTER TABLE [{schema}].[{table}] NOCHECK CONSTRAINT [{name}];" : "";

            result.Add(new SchemaObject
            {
                Key = new SchemaObjectKey(SqlObjectKind.CheckConstraint, schema, $"{table}.{name}"),
                DefinitionSql = $"ALTER TABLE [{schema}].[{table}] {trust} ADD CONSTRAINT [{name}] CHECK {definition};{disabledSql}"
            });
        }

        return result;
    }

    private static async Task<List<SchemaObject>> ReadForeignKeysAsync(SqlConnection connection, CancellationToken cancellationToken)
    {
        const string sql = """
            SELECT
                ps.name AS ParentSchema,
                pt.name AS ParentTable,
                fk.name AS ForeignKeyName,
                rs.name AS ReferencedSchema,
                rt.name AS ReferencedTable,
                fk.delete_referential_action_desc,
                fk.update_referential_action_desc,
                fk.is_not_trusted,
                fk.is_disabled,
                STRING_AGG(CONCAT('[', pc.name, ']'), ', ') WITHIN GROUP (ORDER BY fkc.constraint_column_id) AS ParentColumns,
                STRING_AGG(CONCAT('[', rc.name, ']'), ', ') WITHIN GROUP (ORDER BY fkc.constraint_column_id) AS ReferencedColumns
            FROM sys.foreign_keys fk
            JOIN sys.tables pt ON pt.object_id = fk.parent_object_id
            JOIN sys.schemas ps ON ps.schema_id = pt.schema_id
            JOIN sys.tables rt ON rt.object_id = fk.referenced_object_id
            JOIN sys.schemas rs ON rs.schema_id = rt.schema_id
            JOIN sys.foreign_key_columns fkc ON fkc.constraint_object_id = fk.object_id
            JOIN sys.columns pc ON pc.object_id = fkc.parent_object_id AND pc.column_id = fkc.parent_column_id
            JOIN sys.columns rc ON rc.object_id = fkc.referenced_object_id AND rc.column_id = fkc.referenced_column_id
            WHERE pt.is_ms_shipped = 0
            GROUP BY ps.name, pt.name, fk.name, rs.name, rt.name, fk.delete_referential_action_desc,
                     fk.update_referential_action_desc, fk.is_not_trusted, fk.is_disabled
            ORDER BY ps.name, pt.name, fk.name;
            """;

        var result = new List<SchemaObject>();
        await using var command = new SqlCommand(sql, connection);
        await using var reader = await command.ExecuteReaderAsync(cancellationToken);
        while (await reader.ReadAsync(cancellationToken))
        {
            var parentSchema = reader.GetString(0);
            var parentTable = reader.GetString(1);
            var name = reader.GetString(2);
            var referencedSchema = reader.GetString(3);
            var referencedTable = reader.GetString(4);
            var deleteAction = ReferentialActionSql("DELETE", reader.GetString(5));
            var updateAction = ReferentialActionSql("UPDATE", reader.GetString(6));
            var trust = reader.GetBoolean(7) ? "WITH NOCHECK" : "WITH CHECK";
            var disabledSql = reader.GetBoolean(8) ? $"{Environment.NewLine}ALTER TABLE [{parentSchema}].[{parentTable}] NOCHECK CONSTRAINT [{name}];" : "";
            var parentColumns = reader.GetString(9);
            var referencedColumns = reader.GetString(10);

            result.Add(new SchemaObject
            {
                Key = new SchemaObjectKey(SqlObjectKind.ForeignKey, parentSchema, $"{parentTable}.{name}"),
                DefinitionSql = $"ALTER TABLE [{parentSchema}].[{parentTable}] {trust} ADD CONSTRAINT [{name}] FOREIGN KEY ({parentColumns}) REFERENCES [{referencedSchema}].[{referencedTable}] ({referencedColumns}){deleteAction}{updateAction};{disabledSql}"
            });
        }

        return result;
    }

    private static async Task<List<SchemaObject>> ReadIndexesAsync(SqlConnection connection, CancellationToken cancellationToken)
    {
        const string sql = """
            SELECT
                s.name AS SchemaName,
                t.name AS TableName,
                i.name AS IndexName,
                i.is_unique,
                i.type_desc,
                i.filter_definition,
                key_columns.ColumnsSql AS KeyColumns,
                included_columns.ColumnsSql AS IncludedColumns
            FROM sys.indexes i
            JOIN sys.tables t ON t.object_id = i.object_id
            JOIN sys.schemas s ON s.schema_id = t.schema_id
            OUTER APPLY (
                SELECT STRING_AGG(CONCAT('[', c.name, ']', CASE WHEN ic.is_descending_key = 1 THEN ' DESC' ELSE ' ASC' END), ', ')
                    WITHIN GROUP (ORDER BY ic.key_ordinal) AS ColumnsSql
                FROM sys.index_columns ic
                JOIN sys.columns c ON c.object_id = ic.object_id AND c.column_id = ic.column_id
                WHERE ic.object_id = i.object_id
                  AND ic.index_id = i.index_id
                  AND ic.is_included_column = 0
                  AND ic.key_ordinal > 0
            ) key_columns
            OUTER APPLY (
                SELECT STRING_AGG(CONCAT('[', c.name, ']'), ', ')
                    WITHIN GROUP (ORDER BY ic.index_column_id) AS ColumnsSql
                FROM sys.index_columns ic
                JOIN sys.columns c ON c.object_id = ic.object_id AND c.column_id = ic.column_id
                WHERE ic.object_id = i.object_id
                  AND ic.index_id = i.index_id
                  AND ic.is_included_column = 1
            ) included_columns
            WHERE t.is_ms_shipped = 0
              AND i.type > 0
              AND i.is_primary_key = 0
              AND i.is_unique_constraint = 0
              AND key_columns.ColumnsSql IS NOT NULL
            ORDER BY s.name, t.name, i.name;
            """;

        var result = new List<SchemaObject>();
        await using var command = new SqlCommand(sql, connection);
        await using var reader = await command.ExecuteReaderAsync(cancellationToken);
        while (await reader.ReadAsync(cancellationToken))
        {
            var schema = reader.GetString(0);
            var table = reader.GetString(1);
            var name = reader.GetString(2);
            var unique = reader.GetBoolean(3) ? "UNIQUE " : "";
            var type = reader.GetString(4).Replace("_", " ");
            var filter = reader.IsDBNull(5) ? "" : $" WHERE {reader.GetString(5)}";
            var keyColumns = reader.IsDBNull(6) ? "" : reader.GetString(6);
            var included = reader.IsDBNull(7) ? "" : $" INCLUDE ({reader.GetString(7)})";

            result.Add(new SchemaObject
            {
                Key = new SchemaObjectKey(SqlObjectKind.Index, schema, $"{table}.{name}"),
                DefinitionSql = $"CREATE {unique}{type} INDEX [{name}] ON [{schema}].[{table}] ({keyColumns}){included}{filter};"
            });
        }

        return result;
    }

    private static async Task<List<SchemaObject>> ReadSecurityObjectsAsync(SqlConnection connection, CancellationToken cancellationToken)
    {
        var result = new List<SchemaObject>();
        const string usersSql = """
            SELECT name, type_desc, default_schema_name
            FROM sys.database_principals
            WHERE type IN ('S', 'U', 'G')
              AND principal_id > 4
              AND name NOT LIKE '##%'
            ORDER BY name;
            """;

        await using (var command = new SqlCommand(usersSql, connection))
        await using (var reader = await command.ExecuteReaderAsync(cancellationToken))
        {
            while (await reader.ReadAsync(cancellationToken))
            {
                var name = reader.GetString(0);
                var defaultSchema = reader.IsDBNull(2) ? "" : $" WITH DEFAULT_SCHEMA=[{EscapeIdentifier(reader.GetString(2))}]";
                result.Add(new SchemaObject
                {
                    Key = new SchemaObjectKey(SqlObjectKind.User, "security", name),
                    DefinitionSql = $"CREATE USER [{EscapeIdentifier(name)}] FOR LOGIN [{EscapeIdentifier(name)}]{defaultSchema};"
                });
            }
        }

        const string rolesSql = """
            SELECT name
            FROM sys.database_principals
            WHERE type = 'R'
              AND is_fixed_role = 0
              AND principal_id > 0
            ORDER BY name;
            """;

        await using (var command = new SqlCommand(rolesSql, connection))
        await using (var reader = await command.ExecuteReaderAsync(cancellationToken))
        {
            while (await reader.ReadAsync(cancellationToken))
            {
                var name = reader.GetString(0);
                result.Add(new SchemaObject
                {
                    Key = new SchemaObjectKey(SqlObjectKind.Role, "security", name),
                    DefinitionSql = $"CREATE ROLE [{EscapeIdentifier(name)}];"
                });
            }
        }

        const string membersSql = """
            SELECT role_principal.name AS RoleName, member_principal.name AS MemberName
            FROM sys.database_role_members drm
            JOIN sys.database_principals role_principal ON role_principal.principal_id = drm.role_principal_id
            JOIN sys.database_principals member_principal ON member_principal.principal_id = drm.member_principal_id
            WHERE member_principal.principal_id > 4
            ORDER BY role_principal.name, member_principal.name;
            """;

        await using (var command = new SqlCommand(membersSql, connection))
        await using (var reader = await command.ExecuteReaderAsync(cancellationToken))
        {
            while (await reader.ReadAsync(cancellationToken))
            {
                var role = reader.GetString(0);
                var member = reader.GetString(1);
                result.Add(new SchemaObject
                {
                    Key = new SchemaObjectKey(SqlObjectKind.RoleMember, "security", $"{role}.{member}"),
                    DefinitionSql = $"ALTER ROLE [{EscapeIdentifier(role)}] ADD MEMBER [{EscapeIdentifier(member)}];"
                });
            }
        }

        const string permissionsSql = """
            SELECT
                perm.state_desc,
                perm.permission_name,
                principal.name AS PrincipalName,
                COALESCE(schema_name(obj.schema_id) + '.' + obj.name, schema_perm.name, 'DATABASE') AS SecurableName,
                perm.class_desc,
                COALESCE(schema_name(obj.schema_id), schema_perm.name, 'database') AS SchemaName
            FROM sys.database_permissions perm
            JOIN sys.database_principals principal ON principal.principal_id = perm.grantee_principal_id
            LEFT JOIN sys.objects obj ON obj.object_id = perm.major_id AND perm.class = 1
            LEFT JOIN sys.schemas schema_perm ON schema_perm.schema_id = perm.major_id AND perm.class = 3
            WHERE principal.principal_id > 0
              AND principal.name <> 'public'
              AND perm.permission_name <> 'CONNECT'
            ORDER BY principal.name, perm.class_desc, SecurableName, perm.permission_name;
            """;

        await using (var command = new SqlCommand(permissionsSql, connection))
        await using (var reader = await command.ExecuteReaderAsync(cancellationToken))
        {
            while (await reader.ReadAsync(cancellationToken))
            {
                var state = reader.GetString(0);
                var permission = reader.GetString(1);
                var principal = reader.GetString(2);
                var securable = reader.GetString(3);
                var classDesc = reader.GetString(4);
                var schema = reader.GetString(5);
                var grantVerb = state == "GRANT_WITH_GRANT_OPTION" ? "GRANT" : state.Replace("_", " ");
                var target = PermissionTargetSql(classDesc, securable);
                var grantOption = state == "GRANT_WITH_GRANT_OPTION" ? " WITH GRANT OPTION" : "";

                result.Add(new SchemaObject
                {
                    Key = new SchemaObjectKey(SqlObjectKind.Permission, schema, $"{principal}.{classDesc}.{securable}.{permission}.{state}"),
                    DefinitionSql = $"{grantVerb} {permission} {target} TO [{EscapeIdentifier(principal)}]{grantOption};"
                });
            }
        }

        return result;
    }

    private static async Task<List<SchemaObject>> ReadCertificatesAsync(SqlConnection connection, CancellationToken cancellationToken)
    {
        const string sql = """
            SELECT name, subject, expiry_date
            FROM sys.certificates
            WHERE name NOT LIKE '##%'
              AND pvt_key_encryption_type_desc <> 'NO_PRIVATE_KEY'
            ORDER BY name;
            """;

        var result = new List<SchemaObject>();
        await using var command = new SqlCommand(sql, connection);
        await using var reader = await command.ExecuteReaderAsync(cancellationToken);
        while (await reader.ReadAsync(cancellationToken))
        {
            var name = reader.GetString(0);
            var subject = reader.IsDBNull(1) ? name : reader.GetString(1);
            var expiry = reader.GetDateTime(2).ToString("yyyyMMdd");
            result.Add(new SchemaObject
            {
                Key = new SchemaObjectKey(SqlObjectKind.Certificate, "security", name),
                DefinitionSql = $"CREATE CERTIFICATE [{EscapeIdentifier(name)}] WITH SUBJECT = N'{subject.Replace("'", "''")}', EXPIRY_DATE = '{expiry}';"
            });
        }

        return result;
    }

    private static string BuildTypeSql(string typeName, short maxLength, byte precision, byte scale)
    {
        return typeName.ToLowerInvariant() switch
        {
            "varchar" or "char" or "varbinary" or "binary" => $"{typeName}({LengthText(maxLength)})",
            "nvarchar" or "nchar" => $"{typeName}({LengthText(maxLength / 2)})",
            "decimal" or "numeric" => $"{typeName}({precision},{scale})",
            "datetime2" or "time" or "datetimeoffset" => $"{typeName}({scale})",
            _ => typeName
        };
    }

    private static string LengthText(int length) => length < 0 ? "MAX" : length.ToString();

    private static string EscapeIdentifier(string name) => name.Replace("]", "]]");

    private static string ReferentialActionSql(string actionName, string action)
    {
        return action.Equals("NO_ACTION", StringComparison.OrdinalIgnoreCase) ? "" : $" ON {actionName} {action.Replace("_", " ")}";
    }

    private static string PermissionTargetSql(string classDesc, string securable)
    {
        return classDesc switch
        {
            "DATABASE" => "ON DATABASE::CURRENT",
            "SCHEMA" => $"ON SCHEMA::[{EscapeIdentifier(securable)}]",
            "OBJECT_OR_COLUMN" => $"ON OBJECT::{TwoPartNameSql(securable)}",
            _ => ""
        };
    }

    private static string TwoPartNameSql(string name)
    {
        var parts = name.Split('.', 2);
        return parts.Length == 2
            ? $"[{EscapeIdentifier(parts[0])}].[{EscapeIdentifier(parts[1])}]"
            : $"[{EscapeIdentifier(name)}]";
    }

    private static string BuildCreateTableSql(SchemaObject table)
    {
        var builder = new StringBuilder();
        builder.AppendLine($"CREATE TABLE [{table.Key.Schema}].[{table.Key.Name}] (");
        for (var index = 0; index < table.Columns.Count; index++)
        {
            var suffix = index == table.Columns.Count - 1 && table.PrimaryKeyColumns.Count == 0 ? "" : ",";
            builder.AppendLine($"    {table.Columns[index].ToColumnSql(includeDefault: true)}{suffix}");
        }

        builder.AppendLine(");");
        return builder.ToString();
    }
}
