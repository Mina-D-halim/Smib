# Architecture (WinForms)

## Suggested layers
- `UI`: Forms + controls.
- `Services`: business logic (authorization, case workflow, expenses).
- `Data`: SQL access (Dapper / EF Core).
- `Models`: entities and DTOs.

## Main screens
1. Login + Users & Permissions screen (dynamic permission matrix).
2. Customers screen.
3. Cases screen (linked to customer, court, case type).
4. Case documents screen (multiple scans/uploads per case).
5. Employees screen.
6. Areas/Cities screen.
7. Courts screen.
8. Expenses screen.
9. Case procedures & timeline screen (Phase 2).
