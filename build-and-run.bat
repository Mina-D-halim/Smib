@echo off
setlocal

echo [1/3] Restoring project...
dotnet restore src\LawSystem.Desktop\LawSystem.Desktop.csproj || goto :error

echo [2/3] Building project...
dotnet build src\LawSystem.Desktop\LawSystem.Desktop.csproj -c Debug || goto :error

echo [3/3] Running app...
dotnet run --project src\LawSystem.Desktop\LawSystem.Desktop.csproj -c Debug || goto :error

echo Done.
exit /b 0

:error
echo Failed. Check errors above.
exit /b 1
