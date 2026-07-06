@echo off
setlocal
cd /d "%~dp0"
dotnet run --project "src\SmibConfigTool\SmibConfigTool.csproj"
endlocal
