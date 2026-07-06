namespace SqlSchemaCompareTool;

public enum SchemaDifferenceKind
{
    Add,
    Change,
    Delete
}

public enum SqlObjectKind
{
    Schema,
    Table,
    KeyConstraint,
    CheckConstraint,
    ForeignKey,
    Index,
    View,
    Procedure,
    Function,
    Trigger,
    User,
    Role,
    RoleMember,
    Permission,
    Certificate
}

public sealed record SchemaObjectKey(SqlObjectKind Kind, string Schema, string Name)
{
    public string DisplayName => $"{Schema}.{Name}";
    public override string ToString() => $"{Kind}: {DisplayName}";
}

public sealed class SchemaColumn
{
    public string Name { get; init; } = string.Empty;
    public string TypeSql { get; init; } = string.Empty;
    public bool IsNullable { get; init; }
    public bool IsIdentity { get; init; }
    public string? DefaultSql { get; init; }

    public string ToColumnSql(bool includeDefault)
    {
        var identity = IsIdentity ? " IDENTITY(1,1)" : "";
        var nullable = IsNullable ? "NULL" : "NOT NULL";
        var defaultSql = includeDefault && !string.IsNullOrWhiteSpace(DefaultSql) ? $" DEFAULT {DefaultSql}" : "";
        return $"[{Name}] {TypeSql}{identity} {nullable}{defaultSql}";
    }

    public string ComparisonText => $"{TypeSql}|nullable={IsNullable}|identity={IsIdentity}|default={DefaultSql}";
}

public sealed class SchemaObject
{
    public SchemaObjectKey Key { get; init; } = new(SqlObjectKind.Table, "dbo", "");
    public string DefinitionSql { get; set; } = string.Empty;
    public List<SchemaColumn> Columns { get; init; } = [];
    public List<string> PrimaryKeyColumns { get; init; } = [];
}

public sealed class SchemaDifference
{
    public bool Include { get; set; } = true;
    public SchemaDifferenceKind DifferenceKind { get; init; }
    public SchemaObjectKey Key { get; init; } = new(SqlObjectKind.Table, "dbo", "");
    public SchemaObject? Source { get; init; }
    public SchemaObject? Target { get; init; }
    public string UpdateSql { get; set; } = string.Empty;
}
