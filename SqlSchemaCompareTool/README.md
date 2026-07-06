# SQL Server Schema Compare Tool

Desktop WinForms tool for comparing two SQL Server databases and applying selected schema updates from source to target.

## Current Features

- Connect to source and target SQL Server databases.
- Compare:
  - Tables and columns.
  - Schemas.
  - Primary key and unique constraints.
  - Check constraints.
  - Foreign keys.
  - Indexes.
  - Views.
  - Stored procedures.
  - Functions.
  - Triggers.
  - Database users and roles.
  - Role membership.
  - Database, schema, and object permissions.
  - Certificates.
- Show differences as Add, Change, and Delete.
- Preview source definition, target definition, and generated update SQL.
- Select which changes to include.
- Copy the generated update script.
- Apply selected script to the target database after confirmation.

## Run

```powershell
cd "C:\Users\User\OneDrive\Documents\New project\SqlSchemaCompareTool"
dotnet run
```

Or run the built executable:

```powershell
bin\Debug\net8.0-windows\SqlSchemaCompareTool.exe
```

## Notes

- Delete differences are unchecked by default.
- Some security objects depend on server-level logins already existing on the target server.
- Certificates are scripted from available metadata. Review certificate scripts carefully when private keys or backups are required.
- Always review the generated script before applying it to production.
