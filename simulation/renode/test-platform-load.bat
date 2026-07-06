@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-renode.ps1" -NoGui -QuitAfterLoad
exit /b %ERRORLEVEL%
