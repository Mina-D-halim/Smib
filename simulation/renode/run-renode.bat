@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-renode.ps1"
exit /b %ERRORLEVEL%
