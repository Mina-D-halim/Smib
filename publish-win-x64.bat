@echo off
setlocal

echo Publishing self-contained Windows x64 package...
dotnet publish src\LawSystem.Desktop\LawSystem.Desktop.csproj -c Release -r win-x64 --self-contained true -p:PublishSingleFile=true -o .\dist\LawSystem-win-x64

if errorlevel 1 (
  echo Publish failed.
  exit /b 1
)

echo Package created in dist\LawSystem-win-x64
exit /b 0
