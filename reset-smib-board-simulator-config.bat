@echo off
setlocal
set "CONFIG=%APPDATA%\SmibBoardSimulator\network-config.json"
if exist "%CONFIG%" (
    del "%CONFIG%"
    echo Deleted simulator config:
    echo %CONFIG%
) else (
    echo No simulator config found:
    echo %CONFIG%
)
endlocal
