@echo off
rem Starts the game against the Osiris server.
rem   Start-Osiris.bat                   -> 5.9.107.48:4816
rem   Start-Osiris.bat 127.0.0.1         -> local Docker servers
rem   Start-Osiris.bat 127.0.0.1 4816    -> any address and port
setlocal
set "SERVER=5.9.107.48"
set "PORT=4816"
if not "%~1"=="" set "SERVER=%~1"
if not "%~2"=="" set "PORT=%~2"

rem The game loads its files relative to its own folder.
cd /d "%~dp0"
if not exist "TClient.exe" (
    echo TClient.exe was not found in %~dp0
    echo Build it first: .\Client\build.ps1 -Deploy
    pause
    exit /b 1
)

rem "start" lets Windows ask for the administrator rights the game requests.
start "" "%~dp0TClient.exe" %SERVER% %PORT%
